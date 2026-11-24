#ifndef SWRTESTMODE_H
#define SWRTESTMODE_H

/**
 * Tests that drive the SWR bridge through an AD7991 plant
 * (Adafruit_I2CDevice::setMockADCProvider). With USE_ANALOG_SWR defined the
 * firmware reads the bridge with analogRead() instead, so those tests cannot
 * run as written: AD7991_ONLY() turns them into gtest DISABLED_ tests, which
 * ctest still lists, rather than hiding them.
 *
 *     TEST_F(ATUTuneTest, AD7991_ONLY(ReadProgramReadsBypassThenTheOperatorSetting)) { ... }
 *
 * Include after SDT.h, which includes Config.h.
 */
#ifdef USE_ANALOG_SWR
#define AD7991_ONLY(name) DISABLED_##name
#else
#define AD7991_ONLY(name) name
#endif

#endif // SWRTESTMODE_H
