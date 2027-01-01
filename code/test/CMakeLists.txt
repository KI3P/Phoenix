cmake_minimum_required(VERSION 3.14)
project(Phoenix C CXX)

# GoogleTest requires at least C++14
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/release-1.12.1.zip
  #DOWNLOAD_EXTRACT_TIMESTAMP true
)

# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set(CMAKE_BUILD_TYPE Debug)

# Option to enable SDL display simulator
option(USE_SDL_DISPLAY "Enable SDL2-based graphical display simulator" OFF)

# Find SDL2 if display simulator is enabled
if(USE_SDL_DISPLAY)
    find_package(SDL2 REQUIRED)
    message(STATUS "SDL2 found: ${SDL2_INCLUDE_DIRS}")
endif()

enable_testing()

# Try to get rid of this if you can
add_compile_options(-Wno-write-strings)

include_directories(../src/PhoenixSketch)
include_directories(../test)

add_executable(all_RFboard_tests RFBoard_test.cpp ../src/PhoenixSketch/RFBoard.cpp ../src/PhoenixSketch/DSP.cpp ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/UISm.cpp
  ../src/PhoenixSketch/RFBoard.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp Adafruit_I2CDevice_mock.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp )
target_link_libraries(all_RFboard_tests GTest::gtest_main)

add_executable(all_ModeSm_tests ModeSm_test.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp ../src/PhoenixSketch/BPFBoard.cpp
    ../src/PhoenixSketch/MainBoard_AudioIO.cpp  ../src/PhoenixSketch/Globals.cpp ../src/PhoenixSketch/DSP_FIR.cpp arm_functions.c ../src/PhoenixSketch/Storage.cpp
     ../src/PhoenixSketch/DSP.cpp ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/UISm.cpp
  ../src/PhoenixSketch/RFBoard.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_ModeSm_tests GTest::gtest_main)

add_executable(all_UISm_tests UISm_test.cpp ../src/PhoenixSketch/UISm.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/RFBoard.cpp ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp ../src/PhoenixSketch/BPFBoard.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/UISm.cpp
  ../src/PhoenixSketch/RFBoard.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/DSP.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_UISm_tests GTest::gtest_main)

add_executable(all_Loop_tests Loop_test.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp
  ../src/PhoenixSketch/UISm.cpp ../src/PhoenixSketch/RFBoard.cpp ../src/PhoenixSketch/DSP.cpp   ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_Loop_tests GTest::gtest_main)

add_executable(all_SigProc_tests SignalProcessing_test.cpp  ../src/PhoenixSketch/DSP.cpp  ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/UISm.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp
  ../src/PhoenixSketch/RFBoard.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_SigProc_tests GTest::gtest_main)

add_executable(all_FilterDesign_tests FilterDesign_test.cpp reference_filters.cpp  ../src/PhoenixSketch/DSP.cpp  ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/UISm.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp
  ../src/PhoenixSketch/RFBoard.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_FilterDesign_tests GTest::gtest_main)

add_executable(all_NoiseReduction_tests NoiseReduction_test.cpp  ../src/PhoenixSketch/DSP.cpp  ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/UISm.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp
  ../src/PhoenixSketch/RFBoard.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_NoiseReduction_tests GTest::gtest_main)

add_executable(all_TransmitChain_tests TransmitChain_test.cpp  ../src/PhoenixSketch/DSP.cpp  ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/UISm.cpp
  ../src/PhoenixSketch/RFBoard.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_TransmitChain_tests GTest::gtest_main)

add_executable(all_FrontPanel_tests FrontPanel_test.cpp  ../src/PhoenixSketch/DSP.cpp  ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/UISm.cpp
  ../src/PhoenixSketch/RFBoard.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_FrontPanel_tests GTest::gtest_main)

add_executable(all_CAT_tests CAT_test.cpp ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/DSP.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/UISm.cpp
  ../src/PhoenixSketch/RFBoard.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_CAT_tests GTest::gtest_main)

add_executable(all_LPFBoard_tests LPFBoard_test.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/DSP.cpp ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp ../src/PhoenixSketch/BPFBoard.cpp RA8875_mock.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/UISm.cpp
  ../src/PhoenixSketch/RFBoard.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_LPFBoard_tests GTest::gtest_main)

add_executable(all_BPFBoard_tests BPFBoard_test.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/DSP.cpp ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/UISm.cpp
  ../src/PhoenixSketch/RFBoard.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_BPFBoard_tests GTest::gtest_main)

add_executable(all_RFhardwareSM_tests RFHardwareSM_test.cpp ../src/PhoenixSketch/RFBoard.cpp ../src/PhoenixSketch/DSP.cpp ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/UISm.cpp
  ../src/PhoenixSketch/RFBoard.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_RFhardwareSM_tests GTest::gtest_main)

add_executable(all_Micros_tests micros_test.cpp Arduino_mock.cpp)
target_link_libraries(all_Micros_tests GTest::gtest_main)

add_executable(all_Radio_tests Radio_test.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp
  ../src/PhoenixSketch/UISm.cpp ../src/PhoenixSketch/RFBoard.cpp ../src/PhoenixSketch/DSP.cpp   ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_Radio_tests GTest::gtest_main)

# ATU tests: the ATU code only compiles with ATU_PRESENT, which Config.h leaves
# off by default, so this target defines it. Every other target builds with
# Config.h as it stands.
add_executable(all_ATU_tests ATUBoard_test.cpp ATUModel_test.cpp ATUTune_test.cpp atu_plant/ATUModel.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp
  ../src/PhoenixSketch/UISm.cpp ../src/PhoenixSketch/RFBoard.cpp ../src/PhoenixSketch/DSP.cpp   ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp  OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_ATU_tests GTest::gtest_main)
target_compile_definitions(all_ATU_tests PRIVATE ATU_PRESENT=)  # empty, as Config.h defines it

add_executable(all_Display_tests Display_test.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp
  ../src/PhoenixSketch/UISm.cpp ../src/PhoenixSketch/RFBoard.cpp ../src/PhoenixSketch/DSP.cpp ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_Display_tests GTest::gtest_main)

add_executable(all_Calibration_tests Calibration_test.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp
  ../src/PhoenixSketch/UISm.cpp ../src/PhoenixSketch/RFBoard.cpp ../src/PhoenixSketch/DSP.cpp ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_Calibration_tests GTest::gtest_main)

add_executable(all_PowerCalibration_tests PowerCalibration_test.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp
  ../src/PhoenixSketch/UISm.cpp ../src/PhoenixSketch/RFBoard.cpp ../src/PhoenixSketch/DSP.cpp ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_PowerCalibration_tests GTest::gtest_main)

add_executable(all_PowerAutoCalE2E_tests PowerAutoCalibration_E2E_test.cpp ../src/PhoenixSketch/MainBoard_Display.cpp ../src/PhoenixSketch/MainBoard_DisplayHome.cpp ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp ../src/PhoenixSketch/PowerCalSm.cpp ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp ../src/PhoenixSketch/Loop.cpp ../src/PhoenixSketch/Tune.cpp ../src/PhoenixSketch/Mode.cpp ../src/PhoenixSketch/ModeSm.cpp ../src/PhoenixSketch/HardwareSm.cpp ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp
  ../src/PhoenixSketch/UISm.cpp ../src/PhoenixSketch/RFBoard.cpp ../src/PhoenixSketch/DSP.cpp ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp ../src/PhoenixSketch/BPFBoard.cpp ../src/PhoenixSketch/Storage.cpp
  ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp DSP_FFT_stub_test.cpp ../src/PhoenixSketch/Globals.cpp arm_functions.c ../src/PhoenixSketch/DSP_FIR.cpp ../src/PhoenixSketch/DSP_Noise.cpp ../src/PhoenixSketch/DSP_CWProcessing.cpp
  ../src/PhoenixSketch/MainBoard_AudioIO.cpp ../src/PhoenixSketch/LPFBoard.cpp ../src/PhoenixSketch/SWRDiode.cpp ../src/PhoenixSketch/LPFBoard_AD7991.cpp ../src/PhoenixSketch/FrontPanel.cpp ../src/PhoenixSketch/FrontPanel_Rotary.cpp ../src/PhoenixSketch/ParamSave.cpp si5351_mock.cpp Arduino_mock.cpp Adafruit_I2CDevice_mock.cpp OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp RA8875_mock.cpp LittleFS_mock.cpp ArduinoJson.cpp)
target_link_libraries(all_PowerAutoCalE2E_tests GTest::gtest_main)

add_executable(all_ParamSave_tests ParamSave_test.cpp ../src/PhoenixSketch/ParamSave.cpp)
target_link_libraries(all_ParamSave_tests GTest::gtest_main)

add_executable(all_SWRCalibration_tests SWRCalibration_test.cpp ../src/PhoenixSketch/SWRCalibration.cpp)
target_link_libraries(all_SWRCalibration_tests GTest::gtest_main)

add_executable(all_SWRDiode_tests SWRDiode_test.cpp ../src/PhoenixSketch/SWRDiode.cpp)
target_link_libraries(all_SWRDiode_tests GTest::gtest_main)

add_executable(all_PowerMeter_tests PowerMeter_test.cpp ../src/PhoenixSketch/PowerMeter.cpp)
target_link_libraries(all_PowerMeter_tests GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(all_ParamSave_tests)
gtest_discover_tests(all_SWRCalibration_tests)
gtest_discover_tests(all_SWRDiode_tests)
gtest_discover_tests(all_PowerMeter_tests)
gtest_discover_tests(all_RFboard_tests)
gtest_discover_tests(all_ModeSm_tests)
gtest_discover_tests(all_UISm_tests)
gtest_discover_tests(all_Loop_tests)
gtest_discover_tests(all_SigProc_tests)
gtest_discover_tests(all_FilterDesign_tests)
gtest_discover_tests(all_NoiseReduction_tests)
gtest_discover_tests(all_TransmitChain_tests)
gtest_discover_tests(all_FrontPanel_tests)
gtest_discover_tests(all_CAT_tests)
gtest_discover_tests(all_LPFBoard_tests)
gtest_discover_tests(all_BPFBoard_tests)
gtest_discover_tests(all_Micros_tests)
gtest_discover_tests(all_RFhardwareSM_tests)
gtest_discover_tests(all_Radio_tests)
gtest_discover_tests(all_ATU_tests)
gtest_discover_tests(all_Display_tests)
gtest_discover_tests(all_Calibration_tests)
gtest_discover_tests(all_PowerCalibration_tests)
gtest_discover_tests(all_PowerAutoCalE2E_tests PROPERTIES TIMEOUT 300)

# SDL2 Display Simulator executable (optional)
# Build with: cmake -DUSE_SDL_DISPLAY=ON ..
if(USE_SDL_DISPLAY)
    # The firmware and the SDL display, shared by the simulator and the
    # calibration screenshot tool
    set(SIMULATOR_SOURCES
        ../src/PhoenixSketch/MainBoard_Display.cpp
        ../src/PhoenixSketch/MainBoard_DisplayHome.cpp
        ../src/PhoenixSketch/MainBoard_DisplayMenus.cpp
        ../src/PhoenixSketch/MainBoard_DisplayDFE.cpp
        ../src/PhoenixSketch/MainBoard_DisplayEqualizer.cpp
        ../src/PhoenixSketch/MainBoard_DisplayCalibration_Frequency.cpp
        ../src/PhoenixSketch/MainBoard_DisplayCalibration_RXIQ.cpp
        ../src/PhoenixSketch/ReceiveIQCalSm.cpp ../src/PhoenixSketch/TransmitIQCalSm.cpp ../src/PhoenixSketch/TransmitCarrierCalSm.cpp
        ../src/PhoenixSketch/MainBoard_DisplayCalibration_Power.cpp
        ../src/PhoenixSketch/MainBoard_DisplayCalibration_PowerAuto.cpp
        ../src/PhoenixSketch/MainBoard_DisplayCalibration_TXIQ.cpp
        ../src/PhoenixSketch/PowerCalSm.cpp
        ../src/PhoenixSketch/Loop.cpp
        ../src/PhoenixSketch/Tune.cpp
        ../src/PhoenixSketch/Mode.cpp
        ../src/PhoenixSketch/ModeSm.cpp
        ../src/PhoenixSketch/UISm.cpp
        ../src/PhoenixSketch/HardwareSm.cpp
        ../src/PhoenixSketch/HardwareSm_PowerCalibration.cpp
        ../src/PhoenixSketch/HardwareSm_PowerAutoCalibration.cpp
        ../src/PhoenixSketch/SWRCalibration.cpp ../src/PhoenixSketch/PowerMeter.cpp
        ../src/PhoenixSketch/HardwareSm_ReceiveIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitIQCalibration.cpp ../src/PhoenixSketch/HardwareSm_TransmitCarrierCalibration.cpp
        ../src/PhoenixSketch/RFBoard.cpp
        ../src/PhoenixSketch/DSP.cpp
        ../src/PhoenixSketch/DSP_FFT.cpp ../src/PhoenixSketch/DSP_CESSB.cpp
        ../src/PhoenixSketch/DSP_FIR.cpp
        ../src/PhoenixSketch/DSP_Noise.cpp
        ../src/PhoenixSketch/DSP_CWProcessing.cpp
        ../src/PhoenixSketch/CAT.cpp ../src/PhoenixSketch/ATUBoard.cpp ../src/PhoenixSketch/ATUTune.cpp ../src/PhoenixSketch/ATUTuneAlgo.cpp
        ../src/PhoenixSketch/BPFBoard.cpp
        ../src/PhoenixSketch/LPFBoard.cpp
        ../src/PhoenixSketch/SWRDiode.cpp
        ../src/PhoenixSketch/LPFBoard_AD7991.cpp
        ../src/PhoenixSketch/Storage.cpp
        ../src/PhoenixSketch/Globals.cpp
        ../src/PhoenixSketch/MainBoard_AudioIO.cpp
        ../src/PhoenixSketch/FrontPanel.cpp
        ../src/PhoenixSketch/FrontPanel_Rotary.cpp
        ../src/PhoenixSketch/ParamSave.cpp
        DSP_FFT_stub_test.cpp
        arm_functions.c
        si5351_mock.cpp
        Arduino_mock.cpp
        Adafruit_I2CDevice_mock.cpp
        OpenAudio_ArduinoLibrary_mock.cpp ../src/PhoenixSketch/USBAudio.cpp
        LittleFS_mock.cpp
        ArduinoJson.cpp
        RA8875_SDL.cpp
    )

    add_executable(radio_simulator RadioSimulator_main.cpp ${SIMULATOR_SOURCES})

    target_compile_definitions(radio_simulator PRIVATE USE_SDL_DISPLAY TIMING_ANALYSIS)
    target_include_directories(radio_simulator PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(radio_simulator ${SDL2_LIBRARIES})

    message(STATUS "Radio simulator enabled - build with 'make radio_simulator'")

    # Screenshots of the automatic power calibration for
    # code/docs/PowerCalibration/AutoCalibration.md:
    #   SDL_VIDEODRIVER=offscreen ./autocal_screenshots <1|2> <output directory>
    add_executable(autocal_screenshots AutoCalScreenshots_main.cpp ${SIMULATOR_SOURCES})
    target_compile_definitions(autocal_screenshots PRIVATE USE_SDL_DISPLAY TIMING_ANALYSIS)
    target_include_directories(autocal_screenshots PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(autocal_screenshots ${SDL2_LIBRARIES})

    # Screenshots of the calibration screens for
    # code/docs/CalibrationGuide/Calibration_Guide.html:
    #   SDL_VIDEODRIVER=offscreen ./calguide_screenshots <single|dual> <output directory>
    add_executable(calguide_screenshots CalGuideScreenshots_main.cpp ${SIMULATOR_SOURCES})
    target_compile_definitions(calguide_screenshots PRIVATE USE_SDL_DISPLAY TIMING_ANALYSIS)
    target_include_directories(calguide_screenshots PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(calguide_screenshots ${SDL2_LIBRARIES})

    # A walk through every calibration in the simulator, checking each one:
    #   SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy ./cal_walkthrough <dual|single> <output directory>
    # cal_walkthrough_dct is the DIRECT_COUPLED_TX build, for the carrier null.
    add_executable(cal_walkthrough CalWalkthrough_main.cpp ${SIMULATOR_SOURCES})
    target_compile_definitions(cal_walkthrough PRIVATE USE_SDL_DISPLAY TIMING_ANALYSIS)
    target_include_directories(cal_walkthrough PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(cal_walkthrough ${SDL2_LIBRARIES})
    add_executable(cal_walkthrough_dct CalWalkthrough_main.cpp ${SIMULATOR_SOURCES})
    target_compile_definitions(cal_walkthrough_dct PRIVATE USE_SDL_DISPLAY TIMING_ANALYSIS DIRECT_COUPLED_TX)
    target_include_directories(cal_walkthrough_dct PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(cal_walkthrough_dct ${SDL2_LIBRARIES})

endif()
