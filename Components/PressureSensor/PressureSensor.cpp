 // ======================================================================
 // \title  PressureSensor.cpp
 // \author michos
 // \brief  cpp file for PressureSensor component implementation class
 // ======================================================================
#include "Components/PressureSensor/PressureSensor.hpp"
#include "FpConfig.hpp"

namespace Components {

  PressureSensor::PressureSensor(const char* const compName) :
    PressureSensorComponentBase(compName)
  {
    this->update();
  }

  PressureSensor::~PressureSensor()
  {
  }

  Drv::I2cStatus PressureSensor::readRegister(
      U8 reg,
      U8& value
  )
  {
    U8 registerAddress = reg;

    Fw::Buffer writeBuffer(
        &registerAddress,
        sizeof(registerAddress)
    );

    Fw::Buffer readBuffer(
        &value,
        sizeof(value)
    );

    return this->busWriteRead_out(
        0,
        this->m_i2cAddress,
        writeBuffer,
        readBuffer
    );
  }

  Drv::I2cStatus PressureSensor::writeRegister(
      U8 reg,
      U8 value
  )
  {
    U8 data[2] = {reg, value};

    Fw::Buffer writeBuffer(
        data,
        sizeof(data)
    );

    return this->busWrite_out(
        0,
        this->m_i2cAddress,
        writeBuffer
    );
  }

  Drv::I2cStatus PressureSensor::configure(
      U32 i2cAddress
  )
  {
    this->m_i2cAddress = i2cAddress;
    this->m_usesSimulation = true;

    if (!this->isConnected_busWrite_OutputPort(0) ||
        !this->isConnected_busWriteRead_OutputPort(0)) {
        this->log_WARNING_HI_SimulationEnabled();
        return Drv::I2cStatus::I2C_OTHER_ERR;
    }

    U8 sensorId = 0;
    Drv::I2cStatus status =
        this->readRegister(WHO_AM_I, sensorId);

    if (status != Drv::I2cStatus::I2C_OK ||
        sensorId != WHO_AM_I_VALUE) {
        this->log_WARNING_HI_SimulationEnabled();

        if (status != Drv::I2cStatus::I2C_OK) {
            return status;
        }
        return Drv::I2cStatus::I2C_OTHER_ERR;
    }

    status = this->writeRegister(CTRL_REG1, 0x00);
    if (status != Drv::I2cStatus::I2C_OK) {
        this->log_WARNING_HI_SimulationEnabled();
        return status;
    }

    status = this->writeRegister(
        CTRL_REG2,
        CTRL2_NO_INCREMENT
    );
    if (status != Drv::I2cStatus::I2C_OK) {
        this->log_WARNING_HI_SimulationEnabled();
        return status;
    }

    status = this->writeRegister(
        CTRL_REG1,
        CTRL1_ODR_10HZ_BDU
    );
    if (status != Drv::I2cStatus::I2C_OK) {
        this->log_WARNING_HI_SimulationEnabled();
        return status;
    }

    this->m_usesSimulation = false;
    this->log_ACTIVITY_HI_SensorDetected();

    return Drv::I2cStatus::I2C_OK;
  }

  Drv::I2cStatus PressureSensor::readMeasurement(
      F32& pressureHpa,
      bool& hasFreshSample
  )
  {
    hasFreshSample = false;

    U8 statusRegister = 0;
    Drv::I2cStatus status =
        this->readRegister(STATUS_REG, statusRegister);

    if (status != Drv::I2cStatus::I2C_OK) {
        return status;
    }

    if ((statusRegister & STATUS_P_DA) == 0) {
        return Drv::I2cStatus::I2C_OK;
    }

    U8 xl = 0;
    U8 l = 0;
    U8 h = 0;

    status = this->readRegister(PRESS_OUT_XL, xl);
    if (status != Drv::I2cStatus::I2C_OK) {
        return status;
    }

    status = this->readRegister(PRESS_OUT_L, l);
    if (status != Drv::I2cStatus::I2C_OK) {
        return status;
    }

    status = this->readRegister(PRESS_OUT_H, h);
    if (status != Drv::I2cStatus::I2C_OK) {
        return status;
    }

    const U32 raw24 =
        static_cast<U32>(xl) |
        (static_cast<U32>(l) << 8) |
        (static_cast<U32>(h) << 16);

    I32 rawPressure = static_cast<I32>(raw24);
    if ((raw24 & 0x00800000u) != 0u) {
        rawPressure -= 0x01000000;
    }

    pressureHpa =
        static_cast<F32>(rawPressure) / PRESSURE_LSB_PER_HPA;

    hasFreshSample = true;
    return Drv::I2cStatus::I2C_OK;
  }

  void PressureSensor::run_handler(
      NATIVE_INT_TYPE portNum,
      NATIVE_UINT_TYPE context
  )
  {
    if (this->m_usesSimulation) {
        this->update();
    }
    else {
        F32 pressureHpa = 0.0f;
        bool hasFreshSample = false;

        const Drv::I2cStatus status =
            this->readMeasurement(pressureHpa, hasFreshSample);

        if (!hasFreshSample) {
            return;
        }

        this->bar_data[0] = pressureHpa;
    }

    this->tlmWrite_pressure(this->bar_data);

    if (this->isConnected_BarDataOut_OutputPort(0)) {
        this->BarDataOut_out(0, this->bar_data);
    }
  }

  void PressureSensor::update()
  {
    const F32 phase =
        static_cast<F32>(this->m_simulationStep % 40);

    if (phase < 20.0f) {
        this->bar_data[0] =
            1010.0f + (phase * 0.2f);
    }
    else {
        this->bar_data[0] =
            1014.0f - ((phase - 20.0f) * 0.2f);
    }

    this->m_simulationStep++;
  }

} 