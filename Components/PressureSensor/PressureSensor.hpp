 // ======================================================================
 // \title  PressureSensor.hpp
 // \author michos
 // \brief  hpp file for PressureSensor component implementation class
 // ======================================================================

#ifndef Components_PressureSensor_HPP
#define Components_PressureSensor_HPP

#include "Components/PressureSensor/PressureSensorComponentAc.hpp"
#include "Drv/I2cDriverPorts/I2cStatusEnumAc.hpp"

namespace Components {

  class PressureSensor :
    public PressureSensorComponentBase
  {

    public:

      // ----------------------------------------------------------------------
      // Component construction and destruction
      // ----------------------------------------------------------------------

      PressureSensor(
          const char* const compName
      );

      ~PressureSensor();

      Drv::I2cStatus configure(U32 i2cAddress);

    PRIVATE:

      // ----------------------------------------------------------------------
      // LPS22HB Register Definitions
      // ----------------------------------------------------------------------

      static constexpr U8 WHO_AM_I = 0x0F;
      static constexpr U8 WHO_AM_I_VALUE = 0xB1;

      static constexpr U8 CTRL_REG1 = 0x10;
      static constexpr U8 CTRL_REG2 = 0x11;
      static constexpr U8 STATUS_REG = 0x27;

      static constexpr U8 PRESS_OUT_XL = 0x28;
      static constexpr U8 PRESS_OUT_L = 0x29;
      static constexpr U8 PRESS_OUT_H = 0x2A;

      static constexpr U8 STATUS_P_DA = 0x01;

      // 10 Hz measurement rate, BDU enabled
      static constexpr U8 CTRL1_ODR_10HZ_BDU = 0x22;
      static constexpr U8 CTRL2_NO_INCREMENT = 0x00;

      static constexpr F32 PRESSURE_LSB_PER_HPA = 4096.0f;

      // ----------------------------------------------------------------------
      // I2C Communication
      // ----------------------------------------------------------------------

      Drv::I2cStatus readRegister(
          U8 reg,
          U8& value
      );

      Drv::I2cStatus writeRegister(
          U8 reg,
          U8 value
      );

      Drv::I2cStatus readMeasurement(
          F32& pressureHpa,
          bool& hasFreshSample
      );

      U32 m_i2cAddress = 0;
      bool m_usesSimulation = true;
  
      void run_handler(
          NATIVE_INT_TYPE portNum,
          NATIVE_UINT_TYPE context
      );


      Components::BarVector bar_data;

      U32 m_simulationStep = 0;

      void update();

  };

}

#endif
