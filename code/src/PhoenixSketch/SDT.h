/* 
Copyright (C) 2026 T41 EP Software Contributors
See Contributors.txt for list of known authors.

This file is part of Phoenix.

Phoenix is free software: you can redistribute it and/or modify it under the 
terms of the GNU General Public License as published by the Free Software 
Foundation, either version 3 of the License, or (at your option) any later version.

Phoenix is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; 
without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR 
PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with Phoenix. 
If not, see <https://www.gnu.org/licenses/>.
*/
#ifndef SDT_H
#define SDT_H

#include <stdint.h>  
#include <Arduino.h>
#include "Config.h"

#define RIGNAME "T41-EP SDT"
#define VERSION "Phx V1.7.0"

#include "BuildInfo.h"

// Teensyduino has no "Dual Serial + Audio" USB type, so a build with a USB audio
// interface (usb=serialmidiaudio, which digital mode requires) has only one serial
// port. CAT then shares the primary Serial, and Debug() must go quiet or its
// output would corrupt the CAT stream. Without USB audio, nothing changes: CAT
// keeps its own SerialUSB1 and Debug() keeps Serial to itself.
#ifdef AUDIO_INTERFACE
#define CATSerial Serial
#define Debug(x)
#else
#define CATSerial SerialUSB1
#define Debug(x) Serial.println(x)
#endif

#include <Adafruit_MCP23X17.h>         // Installed via Arduino library manager
#ifdef ATU_PRESENT
#include <Adafruit_MCP23X08.h>         // Part of the same Adafruit MCP23017 library
#endif
#include <OpenAudio_ArduinoLibrary.h>  // https://github.com/chipaudette/OpenAudio_ArduinoLibrary
#include <utility/imxrt_hw.h>
#include <arm_math.h>
#include <arm_const_structs.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <TimeLib.h>

#ifndef __STDC_LIB_EXT1__
typedef int errno_t;
#endif

#define CLEAR_VAR(x) memset(x, 0, sizeof(x))

#define BEGIN_TEENSY_SHUTDOWN   0
#define SHUTDOWN_COMPLETE       1
#define EQUALIZER_CELL_COUNT    14

// Teensy pins used for particular functions
#define RXTX        22 // Transmit/Receive (H=TX,L=RX)
#define CW_ON_OFF   33 // CW on / off (H=ON,L=OFF) (V12 hardware)
#define XMIT_MODE   34 // Transmit mode (H=SSB,L=CW) (V12 hardware)
#define KEY1        36 // Tip for Straight key
#define KEY2        35 // Ring
#define PTT         37
#define FOR         26
#define REV         27
#define CAL         38  // RX board calibration control (H=CAL,L=normal)

// The 64 bit register that records the state of the radio hardware
extern uint64_t hardwareRegister;

// The bit map for hardwareRegister
#define LPFBAND0BIT  0
#define LPFBAND1BIT  1
#define LPFBAND2BIT  2
#define LPFBAND3BIT  3
#define ANT0BIT      4
#define ANT1BIT      5
#define XVTRBIT      6
#define PA100WBIT    7
#define TXBPFBIT     8
#define RXBPFBIT     9
#define RXTXBIT      10
#define CWBIT        11
#define MODEBIT      12
#define CALBIT       13
#define CWVFOBIT     14
#define RXVFOBIT     15
#define TXATTLSB     16
#define TXATTMSB     21
#define RXATTLSB     22
#define RXATTMSB     27
#define BPFBAND0BIT  28
#define BPFBAND1BIT  29
#define BPFBAND2BIT  30
#define BPFBAND3BIT  31
#define TXVFOBIT     32
// ATU board (see ATUBoard.cpp). Bits 33-51.
#define ATULLSB         33  // L1 (K1)  ... MCP23017 GPA0
#define ATULMSB         40  // L8 (K8)  ... MCP23017 GPA7
#define ATUCLSB         41  // C1 (K9)  ... MCP23017 GPB0
#define ATUCMSB         48  // C8 (K16) ... MCP23017 GPB7
#define ATUCAPINPUTBIT  49  // K17, schematic "LC-CL":   MCP23008 GP0
#define ATUBALANCEDBIT  50  // K18, schematic "BAL OUT": MCP23008 GP1
#define ATUNETWORKBIT   51  // K19+K20, schematic "BYPASS": MCP23008 GP2

#define BAND_NF_BCD   0b1111
#define BAND_6M_BCD   0b1010
#define BAND_10M_BCD  0b1001
#define BAND_12M_BCD  0b1000
#define BAND_15M_BCD  0b0111
#define BAND_17M_BCD  0b0110
#define BAND_20M_BCD  0b0101
#define BAND_30M_BCD  0b0100
#define BAND_40M_BCD  0b0011
#define BAND_60M_BCD  0b0000
#define BAND_80M_BCD  0b0010
#define BAND_160M_BCD 0b0001

// Macros used to manipulate the hardware register
#define GET_BIT(byte, bit) (((byte) >> (bit)) & 1ULL)
#define SET_BIT(byte, bit) ((byte) |= (1ULL << (bit)));buffer_add()
#define CLEAR_BIT(byte, bit) ((byte) &= ~(1ULL << (bit)));buffer_add()
#define TOGGLE_BIT(byte, bit) ((byte) ^= (1ULL << (bit)));buffer_add()
#define GET_LPF_BAND (uint8_t)(hardwareRegister & 0x0000000F)

// Every time the value of hardwareRegister is updated, store this in a rolling buffer
#define REGISTER_BUFFER_SIZE 100

// Band configuration
#define BAND_160M                               0
#define BAND_80M                                1
#define BAND_60M                                2
#define BAND_40M                                3
#define BAND_30M                                4
#define BAND_20M                                5
#define BAND_17M                                6
#define BAND_15M                                7
#define BAND_12M                                8
#define BAND_10M                                9
#define BAND_6M                                 10
#define BAND_4M                                 11
#define BAND_GENERAL                            12
#define FIRST_BAND                              BAND_160M
#define LAST_BAND                               BAND_GENERAL
#define NUMBER_OF_BANDS                         13
#define MAX_FAVORITES                           13

// Zoom
#define SPECTRUM_ZOOM_MIN  0
#define SPECTRUM_ZOOM_1    0
#define SPECTRUM_ZOOM_2    1
#define SPECTRUM_ZOOM_4    2
#define SPECTRUM_ZOOM_8    3
#define SPECTRUM_ZOOM_16   4
#define SPECTRUM_ZOOM_MAX  4
#define SPECTRUM_RES       512
#define FFT_LENGTH         SPECTRUM_RES

#define SAMPLE_RATE_MIN  6
#define SAMPLE_RATE_8K   0
#define SAMPLE_RATE_11K  1
#define SAMPLE_RATE_16K  2
#define SAMPLE_RATE_22K  3
#define SAMPLE_RATE_32K  4
#define SAMPLE_RATE_44K  5
#define SAMPLE_RATE_48K  6
#define SAMPLE_RATE_50K  7
#define SAMPLE_RATE_88K  8
#define SAMPLE_RATE_96K  9
#define SAMPLE_RATE_100K 10
#define SAMPLE_RATE_101K 11
#define SAMPLE_RATE_176K 12
#define SAMPLE_RATE_192K 13
#define SAMPLE_RATE_234K 14
#define SAMPLE_RATE_256K 15
#define SAMPLE_RATE_281K 16
#define SAMPLE_RATE_353K 17
#define SAMPLE_RATE_MAX  15

// These constants are used to calibrate the S-meter and receive PSD to dBm
#define RECEIVE_POWER_OFFSET    -93.15
#define RECEIVE_SMETER_PSD_DELTA -8.35
float32_t PSDToDBM(float32_t psdval);
float32_t AudioToDBM(float32_t audioVal);

#define USB_BUFFER_SIZE                             128
#define N_BLOCKS                                16 // receive: IQ input
#define N_BLOCKS_EX                             16 // transmit: mic input
#define READ_BUFFER_SIZE                        (USB_BUFFER_SIZE * N_BLOCKS)

#ifndef PI
#define PI 3.1415926535897932384626433832795f
#endif
#ifndef HALF_PI
#define HALF_PI 1.5707963267948966192313216916398f
#endif
#ifndef TWO_PI
#define TWO_PI 6.283185307179586476925286766559f
#endif
#define FOUR_PI (2.0f * TWO_PI)
#define SIX_PI (3.0f * TWO_PI)
#define FIR_FILTER_WINDOW 1 /** Change the type of filter window used */

#define VFO_A 0
#define VFO_B 1

enum KeyTypeId {
    KeyTypeId_Straight = 0,
    KeyTypeId_Keyer =    1,
    KeyTypeId_Invalid =  8
};

enum FilterType {
    Lowpass =  0,
    Highpass = 1,
    Bandpass = 2,
    Hilbert =  4,
    Notch =    5
};

/** One second-order analog bandpass section of a stagger-tuned cascade.
 *
 * The section is (wn/Q)s / (s^2 + (wn/Q)s + wn^2). wnRatio is wn expressed as a
 * fraction of the cascade's centre frequency, so the same prototype describes
 * the filter shape at any centre frequency and any sample rate.
 * See CalcBandpassCascadeCoeffs().
 */
struct BandpassProtoSection {
    float32_t wnRatio;  /** Section resonance as a fraction of the centre frequency */
    float32_t Q;        /** Section quality factor */
};

enum TXRXType {
    TX = 1,
    RX = 0
};

enum AGCMode {
    AGCOff = 0,
    AGCLong = 1,
    AGCSlow = 2,
    AGCMed = 3,
    AGCFast = 5,
    AGCInvalid = 8
};

enum ModulationType {
    USB = 0,
    LSB = 1,
    AM = 2,
    SAM = 3,
    IQ = 4,
    DCF77 = 29  // set the clock with the time signal station DCF77
};

enum NoiseReductionType {
    NROff = 0,
    NRKim = 1,
    NRSpectral = 2,
    NRLMS = 3,
    NRInvalid = 8
};

enum VolumeFunction {
    AudioVolume = 0,
    AGCGain = 1,
    MicGain = 2,
    SidetoneVolume = 3,
    InvalidVolumeFunction = 100
};

enum MorseStates { state0,
              state1,
              state2,
              state3,
              state4,
              state5,
              state6 };

#define SSB_20W_CAL_POWER_POINT_W  3.0f
#define SSB_100W_CAL_POWER_POINT_W 15.0f
#define CW_20W_CAL_POWER_POINT_W  10.0f
#define CW_100W_CAL_POWER_POINT_W 75.0f
#define SWR_CAL_OPEN_ONLY 0x10 // ED.SWR_CalLevel flag: reflected line from the open alone
#define SWR_CAL_SHORT_ONLY 0x20 // ED.SWR_CalLevel flag: reflected line from the short alone
#define ATU_NUM_ANTENNAS 4          // ED.antennaSelection is 0 to 3
#define ATU_MEMORY_VALID 0x80000000u // ED.ATU_State flag: an entry is stored


/** Radio configuration parameters that are kept in persistent storage */
extern struct config_t {
    AGCMode agc = AGCOff;           /** AGC mode */
    int32_t audioVolume = 30;       /** Output audio amplitude */
    float32_t rfGainAllBands_dB = 0;/** Gain applied to the received IQ samples in DSP chain */
    int64_t stepFineTune = FAST_TUNE_INCREMENT; /** Increment value for fine tune */
    NoiseReductionType nrOptionSelect = NROff; /** Noise reduction mode */
    uint8_t ANR_notchOn = 0;        /** Automatic notch filter on/off */
    int32_t spectrumScale = 1;      /** dB/pixel selection for spectrum display */
    int16_t spectrumNoiseFloor[NUMBER_OF_BANDS] = {50,50,50,50,50,50,50,50,50,50,50,50,50 }; /** Shift spectrum up/down on display */
    int8_t spectrumFloorAuto = 1;   /** Automatically adjust the spectrum floor */
    bool spectrumGrid = false;      /** Draw the grid on the spectrum display */
    uint32_t spectrum_zoom = 1;     /** Zoom level for spectrum */
    uint8_t sampleRate = SAMPLE_RATE_192K; /** Audio sample rate selector (index into SR[]) */
    int32_t CWFilterIndex = 5;      /** Selects the receive CW audio filter */
    int32_t CWToneIndex = 3;        /** Selects the transmitted CW tone frequency */
    int32_t decoderFlag = 0;        /** CW decoder on/off */
    KeyTypeId keyType = KEYER_TYPE; /** CW key type: straight or keyer */
    int32_t currentWPM = DEFAULT_KEYER_WPM; /** CW words per minute for keyer + decoder */
    float32_t sidetoneVolume = 20.0;/** CW transmit sidetone volume */
    int32_t freqIncrement = DEFAULTFREQINCREMENT; /** Increment value for center tune */
    int32_t freqCorrectionFactor = 0; /** Correction value for Si5351 VFO */
    uint8_t activeVFO = 0;          /** Which VFO is currently active (0 or 1) */
    ModulationType modulation[2] = {LSB, LSB}; /** Modulation type for each VFO */
    int32_t currentBand[2] = {STARTUP_BAND, STARTUP_BAND}; /** Band for each VFO */
    int64_t centerFreq_Hz[2] = {CURRENT_FREQ_A,CURRENT_FREQ_B}; /** VFO center frequency for each VFO */
    int64_t fineTuneFreq_Hz[2] = {0, 0}; /** Fine tune frequency for each VFO */
    int32_t equalizerRec[EQUALIZER_CELL_COUNT] = { 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100 }; /** Receive audio equalizer amplitudes */
    int32_t equalizerXmt[EQUALIZER_CELL_COUNT] = { 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100 }; /** Transmit audio equalizer amplitudes */
    int32_t currentMicGain = 20;   /** Gain of the mic used for SSB */
    int32_t digitalDriveLevel = 50; /** Drive level (0-100) applied to USB transmit audio in digital mode */
    /** Controlled Envelope SSB on the SSB transmit chain (DSP_CESSB.h). Off by
     *  default until it has been validated on the bench and on air. */
    bool cessbEnabled = false;
    /** CESSB processor level: gain ahead of the clipper, 0 to CESSB_DRIVE_MAX_DB dB.
     *  The microphone gain sets the voice level; this sets how much of it is
     *  pushed past the ceiling. */
    int32_t cessbDrive_dB = 0;
    /** Level (0-100) applied to USB receive audio in digital mode.
     *
     * The receive audio arriving at the USB tap is unregulated: with AGC off the
     * AGC stage applies a fixed gain of 20, so the level is whatever the antenna
     * and the DSP chain produce, and a strong signal reaches full scale and clips.
     * The default of 25 is -12 dB, leaving headroom while staying far above the
     * chain's noise floor (measured ~66 dB below a strong carrier).
     */
    int32_t digitalRxLevel = 25;
    float32_t dbm_calibration[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** Calibrates the S-meter scale on the display */
    float32_t powerOutCW[NUMBER_OF_BANDS] = {DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,
                                            DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,
                                            DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,
                                            DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,
                                            0}; /** Set output power in Watts in CW mode */
    float32_t powerOutSSB[NUMBER_OF_BANDS] = {DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,
                                            DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,
                                            DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,
                                            DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,DEFAULT_POWER_LEVEL,
                                            0}; /** Set output power in Watts in SSB mode */
    float32_t IQAmpCorrectionFactor[NUMBER_OF_BANDS] =   {1,1,1,1,1,1,1,1,1,1,1,1,1}; /** Receive IQ calibration amplitude correction */
    float32_t IQPhaseCorrectionFactor[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** Receive IQ calibration phase correction */
    float32_t IQXAmpCorrectionFactor[NUMBER_OF_BANDS] =   {1,1,1,1,1,1,1,1,1,1,1,1,1}; /** Transmit IQ calibration amplitude correction */
    float32_t IQXPhaseCorrectionFactor[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** Transmit IQ calibration phase correction */
    int16_t DCOffsetI[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** Transmit carrier nulling correction, I */
    int16_t DCOffsetQ[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** Transmit carrier nulling correction, Q */
    float32_t XAttenCW[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** RF board transmit attenuation in CW mode */
    // XAtten is only used in CW mode
    //float32_t XAttenSSB[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** RF board transmit attenuation in SSB mode */
    float32_t RAtten[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** RF board receive attenuation */
    int64_t lastFrequencies[NUMBER_OF_BANDS][3] = {{1850000,0,1},{3700000,0,1},{5351500,0,0},
                    {7150000,0,1},{10125000,0,0},{14200000,0,0},{18100000,0,0},
                    {21200000,0,0},{24920000,0,0},{28350000,0,0},{50100000,0,0},{70300000,0,0},
                    {10000000,0,1}}; /** center tune, fine tune, modulation */
    int32_t antennaSelection[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** Antenna selection per band */
    bool keyerFlip = KEYER_FLIP; /**false = right paddle = DAH, true = DIT */
    bool PA100Wactive = false;
    // Uncalibrated defaults for 160-6 m, PA curve and bridge: radio 2's level 2 automatic
    // calibration of 2026-11-02 (code/docs/PowerCalibration/AutoCalibration.md, "Uncalibrated
    // defaults"); the forward offsets are the level 1 defaults for 10 turns. The SSB gain
    // correction stays 0: the calibration keys its SSB tone at the stored correction, so a
    // default far from a radio's need would overdrive the PA or fail the 10 dB change check
    float32_t PowerCal_20W_Psat_mW[NUMBER_OF_BANDS] = {12324,17503,17378,17396,11848,10324,6556,8508,3595,4897,1749,14680,0}; /** The saturation power output level when 20W PA is used */
    float32_t PowerCal_20W_kindex[NUMBER_OF_BANDS] = {50.20,34.71,37.84,24.71,18.09,23.40,24.68,20.24,28.06,39.21,7.43,16.2,0}; /** k index parameterizes the knee location in the Pout vs attenuation */
    float32_t PowerCal_100W_Psat_mW[NUMBER_OF_BANDS] = {86000,86000,86000,86000,86000,86000,86000,86000,86000,86000,86000,86000,0};  /** The saturation power output level when 100W PA is used */
    float32_t PowerCal_100W_kindex[NUMBER_OF_BANDS] = {10,10,10,10,10,10,10,10,10,10,10,10}; /** k index parameterizes the knee location in the Pout vs attenuation */
    float32_t PowerCal_20W_shape[NUMBER_OF_BANDS] = {0.594,0.552,0.590,0.523,0.548,0.582,0.561,0.577,0.711,0.708,0.539,1,1}; /** Knee shape exponent s of the 20W PA curve; 1 is the plain tanh */
    float32_t PowerCal_100W_shape[NUMBER_OF_BANDS] = {1,1,1,1,1,1,1,1,1,1,1,1,1}; /** Knee shape exponent s of the 100W PA curve; 1 is the plain tanh */
    float32_t PowerCal_20W_to_100W_threshold_W = 20.0; /** Powers strictly above this threshold switch in the 100W amplifier */
    float32_t PowerCal_20W_DSP_Gain_correction_dB[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** DSP gain applied to the TX SSB chain to fix band-to-band gain differences */
    float32_t PowerCal_100W_DSP_Gain_correction_dB[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** DSP gain applied to the TX SSB chain to fix band-to-band gain differences */

    float32_t SWR_F_SlopeAdj[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** SWR calibration */
    // Uncalibrated bridge: s_f = 0 and o_f the level 1 default for 10 turns
    // (SWRCalLevel1ForwardOffset()); the reflected line keeps radio 2's place against its
    // forward line (10 m from the open alone, 6 m from the short alone)
    float32_t SWR_R_SlopeAdj[NUMBER_OF_BANDS] = {-0.22,0.01,-0.10,-0.18,-0.12,-0.05,-0.15,-0.11,-0.17,-0.18,-0.19,0,0}; /** SWR calibration */
    float32_t SWR_R_Offset[NUMBER_OF_BANDS] = {-4.68,-3.89,-4.04,-4.16,-4.55,-4.85,-5.02,-4.81,-4.86,-5.26,-3.70,0,0}; /** SWR calibration */
    float32_t SWR_F_Offset[NUMBER_OF_BANDS] = {-4.03,-3.85,-3.75,-3.68,-4.22,-4.73,-4.62,-4.55,-4.48,-4.42,-4.42,0,0}; /** SWR calibration */
    uint8_t SWR_CalLevel[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** SWR calibration level: 0 uncalibrated, else 1 to 3; SWR_CAL_OPEN_ONLY or SWR_CAL_SHORT_ONLY set if the reflected line is from one standard alone */
    uint32_t SWR_CalDate[NUMBER_OF_BANDS] = {0,0,0,0,0,0,0,0,0,0,0,0,0}; /** Time of the SWR calibration (seconds since 1970) */
    uint8_t SWR_CouplerTurns = 10; /** L44 turns per core; selects the level 1 forward offsets */
    // ATU memory, per band and antenna (used only with ATU_PRESENT)
    uint32_t ATU_State[NUMBER_OF_BANDS][ATU_NUM_ANTENNAS] = {}; /** Packed ATU relays (GetATURegisterState()); ATU_MEMORY_VALID set if stored */
    int32_t ATU_Freq_kHz[NUMBER_OF_BANDS][ATU_NUM_ANTENNAS] = {}; /** Frequency the ATU setting was stored at */
    float32_t ATU_SWR[NUMBER_OF_BANDS][ATU_NUM_ANTENNAS] = {}; /** SWR measured when stored; 0 if not measured */
    float32_t ATU_TunePower_W = 2.0f; /** Carrier power the ATU tunes with */
    bool ATU_Enabled[ATU_NUM_ANTENNAS] = {true,true,true,true}; /** ATU in use on this antenna (else always bypassed) */
    bool ATU_BalunOut[ATU_NUM_ANTENNAS] = {}; /** This antenna is on the ATU's balun output (K18), not the coax */
#ifdef USE_ANALOG_SWR
    // Diode-detector SWR bridge (SWRDiode.h). Index [0] forward, [1] reflected.
    // The detector numbers belong to the parts, the same on every band; the
    // coupling is per band. Defaults: the 20 m bench fit of 2026-11-24, a 20 dB
    // coupler, and the 25.7 / 90.8 Ohm reflection standards.
    float32_t SWRDiode_k[2] = {0.809f, 0.809f}; /** Pin volts per hold-capacitor volt (pot RV19 / RV27) */
    float32_t SWRDiode_IsRL_V[2] = {3.16e-3f, 3.16e-3f}; /** Diode saturation current times load resistance, V */
    float32_t SWRDiode_nVt_V[2] = {0.027f, 0.027f}; /** Diode ideality factor times thermal voltage, V */
    float32_t SWRDiode_Coupling_dB[NUMBER_OF_BANDS][2] = {{20,20},{20,20},{20,20},{20,20},{20,20},{20,20},
        {20,20},{20,20},{20,20},{20,20},{20,20},{20,20},{20,20}}; /** Coupler loss, line to termination, per band */
    uint8_t SWRDiode_CalFlags[NUMBER_OF_BANDS] = {}; /** SWRDIODE_CAL_* bits: what has been calibrated on this band */
    uint32_t SWRDiode_CalDate[NUMBER_OF_BANDS] = {}; /** Time of the band's last calibration (seconds since 1970) */
    float32_t SWRDiode_StdOhms[2] = {25.7f, 90.8f}; /** Measured resistance of the low and high reflection standards */
#endif
} ED;

// Define a structure to hold the results of built-in-test routine
struct BIT {
    bool RF_I2C_present;
    bool RF_Si5351_present;
    bool BPF_I2C_present;
    bool V12_LPF_I2C_present;
    bool V12_LPF_AD7991_present;
    bool FRONT_PANEL_I2C_present;
    uint8_t AD7991_I2C_ADDR;
    bool ATU_MCP23017_present;
    bool ATU_MCP23008_present;
};

enum BandType {
    BROADCAST_BAND,
    HAM_BAND,
    MISC_BAND
};

/** Contains the parameters that define a band */
struct band {
    int64_t freqVFO1_Hz;    /** Frequency of VFO1 in Hz (hardware mixer) */
    int64_t fBandLow_Hz;    /** Lower band edge */
    int64_t fBandHigh_Hz;   /** Upper band edge */
    const char *name;       /** Name of band */
    /** The band's DEFAULT modulation - not the current one.
     *
     * The current modulation is ED.modulation[activeVFO]; that is what Demodulate()
     * switches on and what the user selects. This field is the fixed reference the
     * default is measured against, and the sign of FHiCut_Hz/FLoCut_Hz below is
     * expressed in its convention (negative below the carrier for an LSB default).
     * InitFilterMask() mirrors the stored cutoffs whenever the current modulation
     * differs from this, which is how the other sideband is produced.
     *
     * Nothing may write this at run time. Doing so silently flips the sideband:
     * making it agree with a newly selected modulation removes the mirroring and
     * hands back the band-default passband instead of the requested one.
     */
    ModulationType mode;
    int32_t FHiCut_Hz;      /** Audio bandpass filter edge, in the mode-default convention */
    int32_t FLoCut_Hz;      /** Audio bandpass filter edge, in the mode-default convention */
    float32_t RFgain_dB;    /** Gain applied in the DSP receive chain */
    BandType band_type;     /** type of band */
    int32_t AGC_thresh;     /** AGC threshold value used by DSP receive code */
};

/** Contains the block of audio time samples being processed */
struct DataBlock {
    uint32_t N;             /** Number of samples */
    uint32_t sampleRate_Hz; /** Sample rate */
    float32_t *I;           /** Buffer of I samples */
    float32_t *Q;           /** Buffer of Q samples */
}; 

/** Contains the sample rate details */
typedef struct SR_Descriptor {
    const uint8_t SR_n;
    const uint32_t rate;
    const char *const text;
} SR_Desc;

/** Contains the structs and parameters for a decimation filter*/
struct DecimationFilter{
    float32_t M;                /** Decimation factor */
    float32_t n_samplerate_Hz;  /** Samplerate before decimation, Hz */
    float32_t n_att_dB;         /** Attenuation of the stopband, dB */
    float32_t n_desired_BW_Hz;  /** Desired max BW of the filters, Hz */
    float32_t *FIR_dec_I_state = nullptr; /** Pointer to the state vector for I decimator FIR filter*/
    float32_t *FIR_dec_Q_state = nullptr; /** Pointer to the state vector for Q decimator FIR filter */
    float32_t *FIR_dec_coeffs = nullptr;  /** Pointer to the decimator FIR filter coefficients */
    float32_t n_fpass;          /** FIR filter passband edge */
    float32_t n_fstop;          /** FIR filter stopband edge */
    uint16_t n_dec_taps;        /** Number of taps in FIR filter*/
    arm_fir_decimate_instance_f32 FIR_dec_I; /** Decimating FIR filter instance for I */
    arm_fir_decimate_instance_f32 FIR_dec_Q; /** Decimating FIR filter instance for Q */
};

// These coefficients are defined in DSP_FIR.cpp and used by the filters
extern float32_t (*EQ_Coeffs[14])[20];
extern float32_t CW_Filter_Coeffs2[64];
extern float32_t CW_AudioFilterCoeffs1[30];
extern float32_t CW_AudioFilterCoeffs2[30];
extern float32_t CW_AudioFilterCoeffs3[30];
extern float32_t CW_AudioFilterCoeffs4[30];
extern float32_t CW_AudioFilterCoeffs5[30];

/** Contains the filter structs and parameters */
struct ReceiveFilterConfig {
    // Receive decimation filters
    struct DecimationFilter DecimateRxStage1;
    struct DecimationFilter DecimateRxStage2;
    const uint32_t DF1 = 4;  /** decimation factor stage 1 */
    const uint32_t DF2 = 2;  /** decimation factor stage 2 */
    uint32_t DF;             /** combined decimation factor */
    const float32_t n_att_dB = 90.0;  
    const float32_t n_desired_BW_Hz = 9000.0;
    
    // Zoom FFT filters
    arm_biquad_casd_df1_inst_f32 biquadZoomI;
    arm_biquad_casd_df1_inst_f32 biquadZoomQ;
    uint8_t zoom_M;
    uint32_t zoom_sample_ptr = 0;  /** Tracks current position in FFT ring buffers for this filter config */
    const uint32_t IIR_biquad_Zoom_FFT_N_stages = 4;

    // Convolution FIR filter
    const uint32_t m_NumTaps = (FFT_LENGTH / 2) + 1; // taps for the convolution FIR filter

    // Audio lowpass filter
    arm_biquad_casd_df1_inst_f32 biquadAudioLowPass;
    const uint32_t N_stages_biquad_lowpass1 = 1;
    float32_t biquad_lowpass1_coeffs[5] = { 0, 0, 0, 0, 0 };

    // AM demodulation DC blocker. A one pole highpass, y[n] = x[n] - x[n-1] +
    // pole*y[n-1], that strips the carrier's DC term out of the envelope. The
    // pole is derived from the audio sample rate in InitializeFilters() so the
    // corner stays put when the rate changes.
    const float32_t amDCBlockCorner_Hz = 38.0;  /** Corner of the AM DC blocker */
    float32_t amDCBlockPole = 0.99;             /** Pole position, set from the audio rate */
    float32_t amDCBlockState = 0.0;             /** Filter history, one sample */

    // Audio equalization filters
    const uint32_t eqNumStages = 4;
    arm_biquad_cascade_df2T_instance_f32 S_Rec[EQUALIZER_CELL_COUNT];
    arm_biquad_cascade_df2T_instance_f32 S_Xmt[EQUALIZER_CELL_COUNT];
    float32_t *eqFiltBuffer;
    float32_t *eqSumBuffer;

    // CW decode filter
    arm_fir_instance_f32 FIR_CW_Decode;
    float32_t FIR_CW_Decode_state[64 + 256 - 1];

    // CW audio bandpass filters
    float32_t CW_AudioFilter1_state[12] = {0};
    float32_t CW_AudioFilter2_state[12] = {0};
    float32_t CW_AudioFilter3_state[12] = {0};
    float32_t CW_AudioFilter4_state[12] = {0};
    float32_t CW_AudioFilter5_state[12] = {0};
    arm_biquad_cascade_df2T_instance_f32 S1_CW_AudioFilter1 = { 6, CW_AudioFilter1_state, CW_AudioFilterCoeffs1 };
    arm_biquad_cascade_df2T_instance_f32 S1_CW_AudioFilter2 = { 6, CW_AudioFilter2_state, CW_AudioFilterCoeffs2 };
    arm_biquad_cascade_df2T_instance_f32 S1_CW_AudioFilter3 = { 6, CW_AudioFilter3_state, CW_AudioFilterCoeffs3 };
    arm_biquad_cascade_df2T_instance_f32 S1_CW_AudioFilter4 = { 6, CW_AudioFilter4_state, CW_AudioFilterCoeffs4 };
    arm_biquad_cascade_df2T_instance_f32 S1_CW_AudioFilter5 = { 6, CW_AudioFilter5_state, CW_AudioFilterCoeffs5 };

    // Interpolation filters
    arm_fir_interpolate_instance_f32 FIR_int1;
    arm_fir_interpolate_instance_f32 FIR_int2;
    float32_t FIR_int1_coeffs[48];
    float32_t *FIR_int1_state;
    float32_t FIR_int2_coeffs[32];
    float32_t *FIR_int2_state;

    // Steps that are peformed when a ReceiveFilterConfig object is created
    ReceiveFilterConfig() {
        // Receive decimation filters
        DF = DF1 * DF2;        // decimation factor
        
        // Zoom FFT filters
        biquadZoomI.numStages = IIR_biquad_Zoom_FFT_N_stages;
        biquadZoomQ.numStages = IIR_biquad_Zoom_FFT_N_stages;
        biquadZoomI.pState = (float32_t *)calloc(IIR_biquad_Zoom_FFT_N_stages * 4, sizeof(float32_t));
        biquadZoomQ.pState = (float32_t *)calloc(IIR_biquad_Zoom_FFT_N_stages * 4, sizeof(float32_t));
        
        // Audio lowpass filters
        biquadAudioLowPass.numStages = N_stages_biquad_lowpass1;
        biquadAudioLowPass.pState = (float32_t *)calloc(N_stages_biquad_lowpass1 * 4, sizeof(float32_t));
        biquadAudioLowPass.pCoeffs = biquad_lowpass1_coeffs;

        // Audio equalization filters
        eqFiltBuffer = (float32_t *)calloc(READ_BUFFER_SIZE/DF, sizeof(float32_t));
        eqSumBuffer = (float32_t *)calloc(READ_BUFFER_SIZE/DF, sizeof(float32_t));
        for (size_t i = 0; i<EQUALIZER_CELL_COUNT; i++){
            S_Rec[i].numStages = eqNumStages;
            S_Rec[i].pState = (float32_t *)calloc(eqNumStages * 2, sizeof(float32_t));
            S_Rec[i].pCoeffs = NULL;  // Will be set in InitializeFilters()

            S_Xmt[i].numStages = eqNumStages;
            S_Xmt[i].pState = (float32_t *)calloc(eqNumStages * 2, sizeof(float32_t));
            S_Xmt[i].pCoeffs = NULL;  // Will be set in InitializeFilters()
        }

        // CW decode filter
        arm_fir_init_f32(&FIR_CW_Decode, 64, CW_Filter_Coeffs2, FIR_CW_Decode_state, 256);

        // Interpolation filters
        // First stage undoes the decimation factor DF2 (2).
        // Block size is READ_BUFFER_SIZE / (DF1*DF2) = 2048 / 8 = 256
        // Number of taps is 48
        // So state array size is: Num Taps + Block Size - 1
        uint16_t INT1_STATE_SIZE = 48 +  READ_BUFFER_SIZE / (DF1*DF2)  - 1;
        FIR_int1_state = (float32_t *)calloc(INT1_STATE_SIZE, sizeof(float32_t));
        arm_fir_interpolate_init_f32(&FIR_int1, DF2, 48, FIR_int1_coeffs, FIR_int1_state, READ_BUFFER_SIZE/DF);

        // Second stage undoes DF1 (4)
        // operates on a block size of READ_BUFFER_SIZE / (DF1*DF2) * DF2 = 2048/4 = 512
        // Number of taps is 32
        // So state array size is:
        uint16_t INT2_STATE_SIZE = 32 + READ_BUFFER_SIZE / DF1 - 1;
        FIR_int2_state = (float32_t *)calloc(INT2_STATE_SIZE, sizeof(float32_t));
        arm_fir_interpolate_init_f32(&FIR_int2, DF1, 32, FIR_int2_coeffs, FIR_int2_state, READ_BUFFER_SIZE/DF1);
    }
    // Steps that are performed when ReceiveFilterConfig object is destroyed. This only happens
    // when radio is turned off, so isn't really necessary.
    ~ReceiveFilterConfig() {
        free(biquadZoomI.pState);
        free(biquadZoomQ.pState);
        free(biquadAudioLowPass.pState);
        free(eqFiltBuffer);
        free(eqSumBuffer);
        for (size_t i = 0; i<EQUALIZER_CELL_COUNT; i++){
            free(S_Rec[i].pState);
            free(S_Xmt[i].pState);
        }
        free(FIR_int1_state);
        free(FIR_int2_state);
    }
};

// Definitions of these arrays are in DSP_FIR.cpp
extern float32_t coeffs192K_10K_LPF_FIR[48]; // transmit decimate-by-4 and interpolate-by-4
extern float32_t coeffs48K_8K_LPF_FIR[48];   // transmit decimate-by-2 and interpolate-by-2
extern float32_t coeffs12K_8K_LPF_FIR[48];   // transmit decimate-by-2, again
extern float32_t FIR_Hilbert_coeffs_45[100];
extern float32_t FIR_Hilbert_coeffs_neg_45[100];
extern float32_t FIR_int3_12ksps_48tap_2k7[48]; // transmit interpolate-by-2, again

struct TransmitFilterConfig {
    // Decimation filters
    // Decimate by 4
    arm_fir_decimate_instance_f32 FIR_dec1_EX_I;
    arm_fir_decimate_instance_f32 FIR_dec1_EX_Q;
    float32_t FIR_dec1_EX_I_state[2095];
    float32_t FIR_dec1_EX_Q_state[2095];

    // Decimate by 2
    arm_fir_decimate_instance_f32 FIR_dec2_EX_I;
    arm_fir_decimate_instance_f32 FIR_dec2_EX_Q;
    float32_t FIR_dec2_EX_I_state[559]; // was 535 before being fixed
    float32_t FIR_dec2_EX_Q_state[559];

    // Decimate by 2, again
    arm_fir_decimate_instance_f32 FIR_dec3_EX_I;
    arm_fir_decimate_instance_f32 FIR_dec3_EX_Q;
    float32_t FIR_dec3_EX_I_state[303];// State vector size should be numtaps+blocksize-1 = 48+256-1 = 303
    float32_t FIR_dec3_EX_Q_state[303];

    // Hilbert transform
    arm_fir_instance_f32 FIR_Hilbert_L;
    arm_fir_instance_f32 FIR_Hilbert_R;
    float32_t FIR_Hilbert_state_L[100 + 256 - 1];
    float32_t FIR_Hilbert_state_R[100 + 256 - 1];

    // Interpolate by 2 again
    arm_fir_interpolate_instance_f32 FIR_int3_EX_I;
    arm_fir_interpolate_instance_f32 FIR_int3_EX_Q;
    float32_t FIR_int3_EX_I_state[175]; // was 151 before being fixed
    float32_t FIR_int3_EX_Q_state[175]; // 48+128-1 = 175

    // Interpolate by 2
    arm_fir_interpolate_instance_f32 FIR_int1_EX_I;
    arm_fir_interpolate_instance_f32 FIR_int1_EX_Q;
    float32_t FIR_int1_EX_I_state[303]; // 256 + 48 - 1 = 303
    float32_t FIR_int1_EX_Q_state[303]; // 256 + 48 - 1 = 303

    // Interpolate by 4
    arm_fir_interpolate_instance_f32 FIR_int2_EX_I;
    arm_fir_interpolate_instance_f32 FIR_int2_EX_Q;
    float32_t FIR_int2_EX_I_state[559]; // 512+48-1 = 559
    float32_t FIR_int2_EX_Q_state[559]; // 512+48-1 = 559

    // Steps that are peformed when a ReceiveFilterConfig object is created
    TransmitFilterConfig() {}
    ~TransmitFilterConfig() {}
};


/** Keep all the AGC configuration parameters in a struct. Consider moving this to DSP.cpp
 * as it is used nowhere else.
 */
struct AGCConfig {
    // Start variables taken from wdsp
    const float32_t tau_attack            = 0.001; // tau_attack
    float32_t tau_decay                   = 0.250;
    const float32_t n_tau                 = 4; 
    const float32_t fixed_gain            = 20.0;
    const float32_t max_input             = 1.0;
    const float32_t out_targ              = 1.0; // target value of audio after AGC
    const float32_t var_gain              = 1.5;
    const float32_t tau_fast_backaverage  = 0.250;      // tau_fast_backaverage
    float32_t fast_backaverage            = 0.0;
    float32_t hang_backaverage            = 0.0;
    const float32_t tau_fast_decay        = 0.005;      // tau_fast_decay
    const float32_t pop_ratio             = 5.0;        // pop_ratio
    const float32_t hang_enable           = 1; 
    const float32_t tau_hang_backmult     = 0.500;      // tau_hang_backmult
    float32_t hangtime                    = 0.250;      // hangtime
    float32_t hang_thresh                 = 0.250;      // hang_thresh
    const float32_t tau_hang_decay        = 0.100;      // tau_hang_decay
    float32_t max_gain                    = 10000.0;
    float32_t ring_max = 0.0;
    const uint8_t pmode = 1;
    uint8_t state = 0;
    uint8_t agc_action = 0;
    uint8_t decay_type = 0;
    float32_t volts = 0.0;
    float32_t save_volts = 0.0;
    // #define MAX_SAMPLE_RATE (24000.0) 
    // #define MAX_N_TAU (8)
    // #define MAX_TAU_ATTACK (0.01)
    uint32_t ring_buffsize = (uint32_t)(24000.0 * 8 * 0.01 + 1);
    float32_t hang_level;
    float32_t hang_backmult;
    float32_t onemhang_backmult;
    float32_t hang_decay_mult;
    uint32_t attack_buffsize;
    uint32_t in_index;
    uint32_t out_index;
    float32_t attack_mult;
    float32_t decay_mult;
    float32_t fast_decay_mult;
    float32_t fast_backmult;
    float32_t onemfast_backmult;
    float32_t out_target;
    float32_t inv_out_target;
    float32_t inv_max_input;
    float32_t min_volts;
    float32_t slope_constant;
    int32_t hang_counter;

    float32_t *ring;
    float32_t *abs_ring;

    AGCConfig(){
        ring = (float32_t *)malloc(sizeof(float32_t) * ring_buffsize * 2);
        abs_ring = (float32_t *)malloc(sizeof(float32_t) * ring_buffsize);
    }

    ~AGCConfig(){
        free(ring);
        free(abs_ring);
    }
};

#define ESUCCESS             0
#define ENOI2C              -1
#define EGPIOWRITEFAIL      -2
#define EFAIL               -10

// State machines
#include "Mode.h"
#include "ModeSm.h"
#include "UISm.h"
#include "HardwareSm.h"
#include "PowerCalSm.h"
#include "ReceiveIQCalSm.h"
#include "TransmitIQCalSm.h"
#include "TransmitCarrierCalSm.h"
// Others
#include "ParamSave.h"
#include "Loop.h"
#include "Tune.h"
#include "SWRCalibration.h"
#include "PowerMeter.h"
#include "MainBoard_Display.h"
#include "DSP_FFT.h"
#include "DSP_Noise.h"
#include "DSP_CWProcessing.h"
#include "DSP.h"
#include "DSP_CESSB.h"
#include "MainBoard_AudioIO.h"
#include "USBAudio.h"
#include "FrontPanel.h"
#include "FrontPanel_Rotary.h"
#include "RFBoard.h"
#include "LPFBoard.h"
#include "BPFBoard.h"
#include "ATUBoard.h"
#include "ATUTune.h"
#include "CAT.h"
#include "Storage.h"

// Globally-visible variables. Can we get rid of these entirely?
extern struct BIT bit_results;
extern struct band bands[];
extern const struct SR_Descriptor SR[];
extern ReceiveFilterConfig RXfilters;
extern ReceiveFilterConfig RXTXfilters;
extern ReceiveFilterConfig TXIQfilters;
extern TransmitFilterConfig TXfilters;
extern AGCConfig agc;
extern UISm uiSM;
extern ModeSm modeSM;
extern PowerCalSm powerSM;
extern ReceiveIQCalSm rxiqSM;
extern TransmitIQCalSm txiqSM;
extern TransmitCarrierCalSm txcarrSM;
extern bool psdupdated;
extern float32_t psdnew[]; /** Holds the current PSD data for the power spectrum display */
extern float32_t audioYPixel[];
extern AudioRecordQueue Q_in_L;
extern AudioRecordQueue Q_in_R;
extern AudioPlayQueue Q_out_L;
extern AudioPlayQueue Q_out_R;

extern AudioRecordQueue Q_in_L_Ex;
extern AudioRecordQueue Q_in_R_Ex;
extern AudioPlayQueue Q_out_L_Ex;
extern AudioPlayQueue Q_out_R_Ex;


extern const float32_t CWToneOffsetsHz[];
extern uint8_t& SampleRate;  // reference to ED.sampleRate (persisted); keeps SR[SampleRate] usage working

extern VolumeFunction volumeFunction;

extern int64_t elapsed_micros_idx_t;
extern int64_t elapsed_micros_sum;
extern float32_t elapsed_micros_mean;
extern elapsedMicros usec;

/** Structure of a hardware register buffer entry */
typedef struct {
    uint32_t timestamp;
    uint64_t register_value;
} BufferEntry;

/** Rolling buffer to store hardware register changes */
typedef struct {
    BufferEntry entries[REGISTER_BUFFER_SIZE];
    size_t head;        // Index where next entry will be written
    size_t count;       // Number of valid entries (up to USB_BUFFER_SIZE)
} RollingBuffer;
extern RollingBuffer buffer;

// Functions to use the hardware register buffer
void buffer_add(void);
void buffer_flush(void);
void buffer_pretty_print(void);
void buffer_pretty_buffer_array(void);
void pretty_print_line(BufferEntry entry);
void buffer_pretty_print_last_entry(void);

// Reading the Teensy temperature
void initTempMon(uint16_t freq, uint32_t lowAlarmTemp, uint32_t highAlarmTemp, uint32_t panicAlarmTemp);
float32_t TGetTemp(void);

// Used to write a value to some unused pins on the Teensy for debug purposes
void Flag(uint8_t val);

void MyDelay(unsigned long millisWait);
void UpdateDitLength(void);

#endif // SDT_H
