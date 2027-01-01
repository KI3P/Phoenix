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

/**
 * @file LPFBoard.cpp
 * @brief Low Pass Filter (LPF) board control and SWR measurement
 *
 * This module manages the external LPF/BPF board hardware that provides:
 * - Band-switched low-pass filters for harmonic suppression (160m-6m)
 * - Band-pass filters for receive and transmit paths
 * - Antenna selection (4 antenna ports)
 * - Transverter control (XVTR bypass/selection)
 * - 100W PA bypass/selection
 * - SWR (Standing Wave Ratio) measurement using directional coupler
 *
 * Hardware Interface:
 * -------------------
 * - MCP23017 I2C GPIO expander for digital control (16 pins)
 * - AD7991 4-channel ADC for forward/reflected power measurement
 * - All control signals routed through BANDS connector
 * - I2C bus: Wire2 (secondary I2C bus on Teensy 4.1)
 *
 * Register Layout:
 * ----------------
 * The hardware state is maintained in the global hardwareRegister variable:
 * - Bits 0-3: Band selection (4-bit BCD encoding for LPF selection)
 * - Bits 4-5: Antenna selection (0-3 for four antenna ports)
 * - Bit 6: XVTR_SEL (transverter enable)
 * - Bit 7: 100W_PA_SEL (100W PA bypass)
 * - Bit 8: TX BPF enable (transmit bandpass filter)
 * - Bit 9: RX BPF enable (receive bandpass filter)
 *
 * @see AD7991.h for ADC interface details
 * @see SDT.h for hardware register bit definitions
 */

#include "SDT.h"
#include "LPFBoard_AD7991.h"
#ifdef USE_ANALOG_SWR
#include "SWRDiode.h"
#endif

// LPF_Register bit map:
// Bit   Pin    Description     Receive            Transmit
// 0     GPB0   Band I2C0       b                  b
// 1     GPB1   Band I2C1       b                  b
// 2     GPB2   Band I2C2       b                  b
// 3     GPB3   Band I2C3       b                  b
// 4     GPB4   Antenna I2C0    a                  a
// 5     GPB5   Antenna I2C1    a                  a
// 6     GPB6   XVTR_SEL        0                  1
// 7     GPB7   100W_PA_SEL     0                  0
// 8     GPA0   TX BPF          0                  1
// 9     GPA1   RX BPF          1                  0
// 10-15 GPA2-GPA7   Not used   0                  0

#define LPF_REGISTER_STARTUP_STATE 0x020F // receive mode, antenna 0, filter bypass

static Adafruit_MCP23X17 mcpLPF;
static bool LPFinitialized = false;
static errno_t LPFerrno = EFAIL;
static uint8_t mcpA_old = 0x00;
static uint8_t mcpB_old = 0x00;
static AD7991 swrADC;

#define LPF_GPA_STATE (uint8_t)((hardwareRegister >> 8) & 0x00000003)   // Bits 8 & 9
#define LPF_GPB_STATE (uint8_t)(hardwareRegister & 0x000000FF)          // Lowest byte

#define SET_LPF_GPA(val) (hardwareRegister = (hardwareRegister & ~(0x3ULL << 8)) | (((uint64_t)val & 0x00000003) << 8));buffer_add()
#define SET_LPF_GPB(val) (hardwareRegister = (hardwareRegister & ~0xFFULL) | ((uint64_t)val  & 0x000000FF));buffer_add()
#define SET_LPF_BAND(val) (hardwareRegister = (hardwareRegister & ~0xFULL) | ((uint64_t)val & 0x0000000F));buffer_add()
#define SET_ANTENNA(val) (hardwareRegister = (hardwareRegister & ~(0x3ULL << 4)) | (((uint64_t)val & 0x00000003) << 4));buffer_add()

///////////////////////////////////////////////////////////////////////////////
// Unit Testing Helper Functions
///////////////////////////////////////////////////////////////////////////////

/**
 * Get the current LPF hardware register state (for unit testing).
 *
 * Returns the lower 10 bits of the hardwareRegister that control the LPF board.
 *
 * @return Lower 10 bits of hardware register (bits 0-9)
 */
uint16_t GetLPFRegisterState(void) {
    return (uint16_t)(hardwareRegister & 0x000003FF);
}

/**
 * Set the LPF hardware register state (for unit testing).
 *
 * Directly modifies the lower 10 bits of hardwareRegister without updating
 * physical hardware. Used in unit tests to set up known states.
 *
 * @param value The 10-bit value to set (only lower 10 bits used)
 */
void SetLPFRegisterState(uint16_t value) {
    hardwareRegister = (hardwareRegister & ~0x3FFULL) | (value & 0x03FF);
}

/**
 * Get the cached MCP23017 Port A register value (for unit testing).
 *
 * Returns the last value written to MCP23017 GPIO Port A. Used to verify
 * register updates in unit tests without hardware access.
 *
 * @return Last written Port A value (8 bits)
 */
uint8_t GetLPFMCPAOld(void) {
    return mcpA_old;
}

/**
 * Get the cached MCP23017 Port B register value (for unit testing).
 *
 * Returns the last value written to MCP23017 GPIO Port B. Used to verify
 * register updates in unit tests without hardware access.
 *
 * @return Last written Port B value (8 bits)
 */
uint8_t GetLPFMCPBOld(void) {
    return mcpB_old;
}

/**
 * Set the cached MCP23017 Port A register value (for unit testing).
 *
 * Directly sets mcpA_old without hardware interaction. Used in unit tests
 * to simulate previous register states.
 *
 * @param value The 8-bit value to cache
 */
void SetLPFMCPAOld(uint8_t value) {
    mcpA_old = value;
}

/**
 * Set the cached MCP23017 Port B register value (for unit testing).
 *
 * Directly sets mcpB_old without hardware interaction. Used in unit tests
 * to simulate previous register states.
 *
 * @param value The 8-bit value to cache
 */
void SetLPFMCPBOld(uint8_t value) {
    mcpB_old = value;
}

///////////////////////////////////////////////////////////////////////////////
// Band and Hardware Control Functions
///////////////////////////////////////////////////////////////////////////////

/**
 * Convert a band enumeration to BCD encoding for LPF board hardware.
 *
 * The LPF board uses 4-bit BCD encoding to select the appropriate low-pass
 * filter for each amateur radio band. This function maps internal band
 * identifiers to hardware BCD values.
 *
 * Supported bands: 160m, 80m, 60m, 40m, 30m, 20m, 17m, 15m, 12m, 10m, 6m
 *
 * @param band Band enumeration value (BAND_160M, BAND_80M, etc.)
 * @return 4-bit BCD value for hardware, or BAND_NF_BCD if band not found
 */
uint8_t BandToBCD(int32_t band){
    switch (band){
        case BAND_160M:
            return BAND_160M_BCD;
        case BAND_80M:
            return BAND_80M_BCD;
        case BAND_60M:
            return BAND_60M_BCD;
        case BAND_40M:
            return BAND_40M_BCD;
        case BAND_30M:
            return BAND_30M_BCD;
        case BAND_20M:
            return BAND_20M_BCD;
        case BAND_17M:
            return BAND_17M_BCD;
        case BAND_15M:
            return BAND_15M_BCD;
        case BAND_12M:
            return BAND_12M_BCD;
        case BAND_10M:
            return BAND_10M_BCD;
        case BAND_6M:
            return BAND_6M_BCD;
        default:
            return BAND_NF_BCD;
    }
}

/**
 * Initialize the MCP23017 GPIO expander on the LPF board.
 *
 * Performs hardware initialization sequence:
 * 1. Sets up initial hardware register state for receive mode
 * 2. Attempts I2C communication with MCP23017 at LPF_MCP23017_ADDR
 * 3. Configures all 16 GPIO pins as outputs
 * 4. Writes initial state to GPIO ports A and B
 * 5. Updates BIT (Built-In Test) results for hardware presence
 *
 * This function uses lazy initialization - subsequent calls return cached
 * errno value without re-initializing hardware.
 *
 * Initial state: Receive mode, antenna 0, band filters active, no PA/XVTR
 *
 * @return ESUCCESS if initialization succeeded, ENOI2C if MCP23017 not found
 */
errno_t InitLPFBoardMCP(void){
    if (LPFinitialized) return LPFerrno;

    /******************************************************************
     * Set up the LPF which is connected via the BANDS connector *
     ******************************************************************/
    // Prepare the hardware register values for receive mode
    SET_LPF_BAND(BandToBCD(ED.currentBand[ED.activeVFO]));
    SET_ANTENNA(ED.antennaSelection[ED.currentBand[ED.activeVFO]]);
    CLEAR_BIT(hardwareRegister,PA100WBIT);
    CLEAR_BIT(hardwareRegister,RXTXBIT);
    CLEAR_BIT(hardwareRegister,XVTRBIT);
    CLEAR_BIT(hardwareRegister,TXBPFBIT);
    SET_BIT(hardwareRegister,RXBPFBIT);

    if (mcpLPF.begin_I2C(LPF_MCP23017_ADDR,&Wire2)){
        Debug("Initializing LPF board");
        mcpLPF.enableAddrPins();
        // Set all pins to be outputs
        for (int i=0;i<16;i++){
            mcpLPF.pinMode(i, OUTPUT);
        }
        mcpA_old = LPF_GPA_STATE;
        mcpB_old = LPF_GPB_STATE;
        mcpLPF.writeGPIOA(LPF_GPA_STATE); 
        mcpLPF.writeGPIOB(LPF_GPB_STATE);
        Debug("Startup LPF GPA state: "+String(LPF_GPA_STATE,BIN));
        Debug("Startup LPF GPB state: "+String(LPF_GPB_STATE,BIN));
        bit_results.V12_LPF_I2C_present = true;
        LPFerrno = ESUCCESS;
    } else {
        Debug("LPF MCP23017 not found at 0x"+String(LPF_MCP23017_ADDR,HEX));
        bit_results.V12_LPF_I2C_present = false;
        LPFerrno = ENOI2C;
    }
    LPFinitialized = true;
    return LPFerrno;
}

/**
 * Read the current state of both MCP23017 GPIO ports.
 *
 * Performs an I2C read of GPIOA and GPIOB registers from the MCP23017.
 * Returns the actual hardware state, not the cached software state.
 *
 * @return 16-bit value with Port A in lower byte, Port B in upper byte
 */
uint16_t GetLPFMCPRegisters(void){
    return mcpLPF.readGPIOAB();
}

/**
 * Update MCP23017 hardware registers if they differ from cached values.
 *
 * Implements write-on-change optimization to minimize I2C bus traffic.
 * Compares desired register states (from hardwareRegister) with cached
 * previous states (mcpA_old, mcpB_old) and only writes if changed.
 *
 * Called after any hardware register modification to push changes to physical hardware.
 */
void UpdateMCPRegisters(void){
    if (mcpA_old != LPF_GPA_STATE){
        mcpLPF.writeGPIOA(LPF_GPA_STATE); 
        mcpA_old = LPF_GPA_STATE;
    }
    if (mcpB_old != LPF_GPB_STATE){
        mcpLPF.writeGPIOB(LPF_GPB_STATE); 
        mcpB_old = LPF_GPB_STATE;
    }
}

///////////////////////////////////////////////////////////////////////////////
// Bandpass Filter Control
///////////////////////////////////////////////////////////////////////////////

/**
 * Enable the transmit bandpass filter.
 *
 * Sets the TXBPFBIT in hardwareRegister and updates the MCP23017 hardware.
 * The TX BPF provides additional filtering during transmission.
 */
void TXSelectBPF(void){
    SET_BIT(hardwareRegister, TXBPFBIT);
    // And now actually change the hardware...
    UpdateMCPRegisters();
}

/**
 * Bypass the transmit bandpass filter.
 *
 * Clears the TXBPFBIT in hardwareRegister and updates the MCP23017 hardware.
 * Used when wider frequency coverage is needed or for troubleshooting.
 */
void TXBypassBPF(void){
    CLEAR_BIT(hardwareRegister, TXBPFBIT);
    // And now actually change the hardware...
    UpdateMCPRegisters();
}

/**
 * Enable the receive bandpass filter.
 *
 * Sets the RXBPFBIT in hardwareRegister and updates the MCP23017 hardware.
 * The RX BPF improves selectivity and reduces out-of-band interference.
 */
void RXSelectBPF(void){
    SET_BIT(hardwareRegister, RXBPFBIT);
    // And now actually change the hardware...
    UpdateMCPRegisters();
}

/**
 * Bypass the receive bandpass filter.
 *
 * Clears the RXBPFBIT in hardwareRegister and updates the MCP23017 hardware.
 * Used when wider frequency coverage is needed or for troubleshooting.
 */
void RXBypassBPF(void){
    CLEAR_BIT(hardwareRegister, RXBPFBIT);
    // And now actually change the hardware...
    UpdateMCPRegisters();
}

/**
 * Initialize bandpass filter control hardware.
 *
 * Wrapper function that calls InitLPFBoardMCP() to initialize the MCP23017
 * GPIO expander used for BPF control.
 *
 * @return ESUCCESS if initialization succeeded, ENOI2C if hardware not found
 */
errno_t InitBPFPathControl(void){
    return InitLPFBoardMCP();
}

///////////////////////////////////////////////////////////////////////////////
// Transverter Control
///////////////////////////////////////////////////////////////////////////////

/**
 * Enable the transverter (XVTR) signal path.
 *
 * Clears the XVTRBIT in hardwareRegister (active low logic) and updates
 * hardware. When selected, RF is routed to/from the transverter port for
 * operation on bands like 2m, 70cm, or microwave frequencies.
 */
void SelectXVTR(void){
    // XVTR is active low
    CLEAR_BIT(hardwareRegister, XVTRBIT);
    // And now actually change the hardware...
    UpdateMCPRegisters();
}

/**
 * Bypass the transverter and route RF to main antenna ports.
 *
 * Sets the XVTRBIT in hardwareRegister (active low logic) and updates
 * hardware. This is the normal operating mode for HF operation.
 */
void BypassXVTR(void){
    SET_BIT(hardwareRegister, XVTRBIT);
    // And now actually change the hardware...
    UpdateMCPRegisters();
}

/**
 * Initialize transverter control hardware.
 *
 * Wrapper function that calls InitLPFBoardMCP() to initialize the MCP23017
 * GPIO expander used for XVTR control.
 *
 * @return ESUCCESS if initialization succeeded, ENOI2C if hardware not found
 */
errno_t InitXVTRControl(void){
    return InitLPFBoardMCP();
}

///////////////////////////////////////////////////////////////////////////////
// 100W Power Amplifier Control
///////////////////////////////////////////////////////////////////////////////

/**
 * Enable the 100W power amplifier in the signal path.
 *
 * Sets the PA100WBIT in hardwareRegister and updates hardware. When selected,
 * transmit signals are routed through the 100W PA for higher output power.
 */
void Select100WPA(void){
    SET_BIT(hardwareRegister, PA100WBIT);
    UpdateMCPRegisters();
}

/**
 * Bypass the 100W power amplifier.
 *
 * Clears the PA100WBIT in hardwareRegister and updates hardware. Used for
 * QRP (low power) operation or when using an external amplifier.
 */
void Bypass100WPA(void){
    CLEAR_BIT(hardwareRegister, PA100WBIT);
    UpdateMCPRegisters();
}

/**
 * Initialize 100W power amplifier control hardware.
 *
 * Wrapper function that calls InitLPFBoardMCP() to initialize the MCP23017
 * GPIO expander used for PA control.
 *
 * @return ESUCCESS if initialization succeeded, ENOI2C if hardware not found
 */
errno_t Init100WPAControl(void){
    return InitLPFBoardMCP();
}

///////////////////////////////////////////////////////////////////////////////
// Low Pass Filter Band Selection
///////////////////////////////////////////////////////////////////////////////

/**
 * Select the appropriate low-pass filter for the specified band.
 *
 * Chooses the LPF that provides harmonic suppression for the given amateur
 * radio band. Special handling for out-of-band frequencies:
 * - Below 160m: Selects 160m LPF (lowest band)
 * - Between bands: Selects LPF for next higher band (FCC compliance)
 * - Above 6m: Disables LPF (forces no filter selection)
 *
 * This ensures transmit harmonics are always filtered appropriately, even
 * when operating outside ham bands (e.g., general coverage receiver mode).
 *
 * @param band Band identifier (BAND_160M, BAND_80M, etc.) or -1 for auto-selection
 */
void SelectLPFBand(int32_t band){
    if (band == -1){
        // We are in the case where the selected frequency is outside a ham band
        // We want to maintain FCC compliance on harmonic strength. So select the 
        // LPF for the nearest band that is higher than our current frequency.
        if (ED.centerFreq_Hz[ED.activeVFO] < bands[FIRST_BAND].fBandLow_Hz){
            band = FIRST_BAND;
        } else {
            for(uint8_t i = FIRST_BAND; i <= LAST_BAND-1; i++){
                if((ED.centerFreq_Hz[ED.activeVFO] > bands[i].fBandHigh_Hz) && 
                   (ED.centerFreq_Hz[ED.activeVFO] < bands[i+1].fBandLow_Hz)){
                    band = i;
                    break;
                }
            }
        }
        if (band == -1){
            // This is the case where the frequency is higher than the highest band
            band = LAST_BAND + 10; // force it to pick no filter. You're on your own now
        }
    }

    SET_LPF_BAND(BandToBCD(band));
    // And now actually change the hardware...
    UpdateMCPRegisters();
}

/**
 * Initialize all LPF board subsystems.
 *
 * Performs complete initialization of the LPF board including:
 * - SWR measurement ADC (AD7991)
 * - GPIO expander (MCP23017) for filter/antenna control
 *
 * @return Sum of errno values (ESUCCESS=0 if all initialized successfully)
 */
errno_t InitializeLPFBoard(void){
    errno_t val = InitSWRControl();
    val += InitLPFBoardMCP();
    return val;
}

///////////////////////////////////////////////////////////////////////////////
// Antenna Selection
///////////////////////////////////////////////////////////////////////////////

/**
 * Select one of the four antenna ports.
 *
 * Routes RF signals to/from the specified antenna connector. The LPF board
 * provides 4 antenna ports (0-3) with relay switching.
 *
 * @param antennaNum Antenna port number (0-3). Invalid values are ignored with debug message.
 */
void SelectAntenna(uint8_t antennaNum){
    if ((antennaNum >= 0) & (antennaNum <=3)){
        SET_ANTENNA(antennaNum);
    } else {
        Debug(String("V12 LPF Control: Invalid antenna selection! ") + String(antennaNum));
    }
    // And now actually change the hardware...
    UpdateMCPRegisters();
}

/**
 * Initialize antenna selection control hardware.
 *
 * Wrapper function that calls InitLPFBoardMCP() to initialize the MCP23017
 * GPIO expander used for antenna relay control.
 *
 * @return ESUCCESS if initialization succeeded, ENOI2C if hardware not found
 */
errno_t InitAntennaControl(void){
    return InitLPFBoardMCP();
}

///////////////////////////////////////////////////////////////////////////////
// SWR (Standing Wave Ratio) Measurement
///////////////////////////////////////////////////////////////////////////////

// ---------- SWR shared results (used by both modes) ----------
static float32_t Pf_W;
static float32_t Pr_W;
static float32_t swr;
static uint32_t swr_last_update_ms = 0;

#ifdef USE_ANALOG_SWR
// ---------- Analog SWR (diode detectors on Teensy pins 26/27) ----------
// The Teensy 4.1 ADC reads 0 to 3.3 V. Twelve bits give 0.8 mV a count, and the
// hardware averages 16 conversions per analogRead(), tens of microseconds for
// both pins: well inside the 10 ms between readings, and short against the
// ~220 us time constant of the detectors' hold capacitors.
static const int SWR_FWD_PIN = 26;   // A12 forward
static const int SWR_REV_PIN = 27;   // A13 reverse
static const int ADC_BITS = 12;
static const int ADC_AVERAGING = 16;
static const float32_t ADC_COUNTS = 4096.0f;   // 12-bit counts
static const float32_t ADC_FULL_SCALE_MV = 3300.0f;
static const int ADC_CLIP_COUNTS = 4095;       // a reading this high may be clipped

// Running averages of the raw counts, for ReadADCFwdRaw() / ReadADCRefRaw()
static float32_t adcF_sRaw = 0.0f;
static float32_t adcR_sRaw = 0.0f;

// Pin voltage with no RF, learned while receiving (SampleSWRBridgeZero)
#define SWR_ZERO_MAX_MV 100.0f     // a "zero" above this is RF, not offset
#define SWR_ZERO_EMA_ALPHA 0.05f
static float32_t zeroF_mV = 0.0f;
static float32_t zeroR_mV = 0.0f;
static bool zeroValid = false;

static uint32_t bridgeClipped = 0;   // readings at the ADC's full scale, since the last clear

static float32_t CountsToMV(int counts){
    return (float32_t)counts * ADC_FULL_SCALE_MV / ADC_COUNTS;
}

/** A detector channel's parameters from ED: 0 forward, 1 reflected */
static struct SWRDiodeChannel DiodeChannel(int c){
    struct SWRDiodeChannel ch = {ED.SWRDiode_k[c], ED.SWRDiode_IsRL_V[c], ED.SWRDiode_nVt_V[c]};
    return ch;
}

void DiodeLinePowers(float32_t fwd_mV, float32_t ref_mV, float32_t *pf_W, float32_t *pr_W){
    // Before the first receive-time zero, measure from 0 mV
    float32_t zF = zeroValid ? zeroF_mV : 0.0f;
    float32_t zR = zeroValid ? zeroR_mV : 0.0f;
    int32_t band = ED.currentBand[ED.activeVFO];
    struct SWRDiodeChannel chF = DiodeChannel(0), chR = DiodeChannel(1);
    *pf_W = SWRDiodePower_W(SWRDiodeVpFromPin(fwd_mV, zF, &chF), ED.SWRDiode_Coupling_dB[band][0]);
    *pr_W = SWRDiodePower_W(SWRDiodeVpFromPin(ref_mV, zR, &chR), ED.SWRDiode_Coupling_dB[band][1]);
}

/** Read both detector pins once, in counts; true if either is at full scale */
static bool ReadBridgePins(int *cF, int *cR){
    *cF = analogRead(SWR_FWD_PIN);
    *cR = analogRead(SWR_REV_PIN);
    return (*cF >= ADC_CLIP_COUNTS || *cR >= ADC_CLIP_COUNTS);
}
#endif

#ifndef USE_ANALOG_SWR
// ---------- Digital (AD7991) SWR variables ----------
static float32_t adcF_sRawOld;
static float32_t adcR_sRawOld;
static float32_t adcF_sRaw;
static float32_t adcR_sRaw;
static float32_t Pf_dBm;
static float32_t Pr_dBm;
#endif

#define VREF_MV 4096     // the reference voltage on your board
#define PAD_ATTENUATION_DB 26 // attenuation of the pad
#define COUPLER_ATTENUATION_DB 20 // attenuation of the binocular toroid coupler

#define SWR_POWER_EMA_ALPHA 0.1f   // weight of each new reading in the running averages

/** SWR from average forward and reflected powers; 1.0 with no forward power */
static float32_t SWRFromPowers(float32_t fwd_W, float32_t ref_W){
    if (fwd_W <= 0.001f) return 1.0f;
    float32_t A = sqrtf((ref_W > 0.0f ? ref_W : 0.0f) / fwd_W);   // |Gamma|
    if (A >= 0.999f) A = 0.999f;        // avoid divide-by-zero / infinity
    return (1.0f + A) / (1.0f - A);
}

/**
 * Read and calculate SWR, forward power, and reflected power.
 *
 * Measurement Process:
 * 1. Read forward and reflected voltage from AD7991 ADC (channels 0 and 1)
 * 2. Convert each reading to mV, then to power in dBm with the band's calibrated
 *    slope and offset (compensating the directional coupler and pad), then to W
 * 3. Average the powers *in watts* (0.1 new, 0.9 old)
 * 4. Calculate SWR from the averaged powers
 * 5. Pass the reading to the transmit power meter (PowerMeter.h)
 *
 * Why watts. The AD8307 detectors follow the RF envelope and the ADC samples them
 * at random points of it. A mean of the readings in watts is the average power
 * for any envelope; a mean in mV (which is dB) is the mean of the log of the
 * envelope, which reads 3 dB low on two tones and 5-20 dB low on speech
 * (code/tools/power_meter_eval). On a steady carrier the two agree. The ratio of
 * the two averages is |Gamma|^2 whatever the envelope, so the SWR holds on speech.
 *
 * Calibration parameters (per-band):
 * - ED.SWR_F_SlopeAdj[band]: Forward channel slope adjustment
 * - ED.SWR_F_Offset[band]: Forward channel offset
 * - ED.SWR_R_SlopeAdj[band]: Reflected channel slope adjustment
 * - ED.SWR_R_Offset[band]: Reflected channel offset
 *
 * With USE_ANALOG_SWR the detectors are BAS70 diodes read on Teensy pins 26/27,
 * and step 2 is the diode model instead (SWRDiode.h, DiodeLinePowers()): pin mV
 * less the receive-time zero, to the peak RF voltage at each termination, to
 * line power through the band's coupling (ED.SWRDiode_*).
 *
 * Results are stored in module-level variables accessed via ReadSWR(),
 * ReadForwardPower(), and ReadReflectedPower().
 *
 * @note Call this function periodically during transmit to update measurements
 */

void PerformSWRBridgeReading(void) {

#ifdef USE_ANALOG_SWR
    // ===== ANALOG SWR (Teensy pins 26/27) =====
    int cF, cR;
    if (ReadBridgePins(&cF, &cR)) bridgeClipped++;
    AccumulateSWRBridgeStats(CountsToMV(cF), CountsToMV(cR));
    adcF_sRaw = 0.1f * (float32_t)cF + 0.9f * adcF_sRaw;
    adcR_sRaw = 0.1f * (float32_t)cR + 0.9f * adcR_sRaw;

    // Pin voltage -> peak RF voltage at each termination (the diode model,
    // SWRDiode.h) -> power on the line through the band's coupling. Each
    // reading is turned into watts before averaging: the mean of the voltage
    // is not the mean power on a modulated signal.
    float32_t pf, pr;
    DiodeLinePowers(CountsToMV(cF), CountsToMV(cR), &pf, &pr);
    Pf_W = SWR_POWER_EMA_ALPHA * pf + (1.0f - SWR_POWER_EMA_ALPHA) * Pf_W;
    Pr_W = SWR_POWER_EMA_ALPHA * pr + (1.0f - SWR_POWER_EMA_ALPHA) * Pr_W;
    PowerMeterAddBridgeSample(pf, pr, millis());

    swr = SWRFromPowers(Pf_W, Pr_W);
    swr_last_update_ms = millis();

#else

    // ===== DIGITAL SWR (AD7991) =====
    // Step 1. Measure the forward and reverse detector voltages
    float32_t rawF = (float32_t)swrADC.readADCsingle(0);
    float32_t rawR = (float32_t)swrADC.readADCsingle(1);
    float32_t rawF_mV = rawF * VREF_MV / 4096.;
    float32_t rawR_mV = rawR * VREF_MV / 4096.;
    AccumulateSWRBridgeStats(rawF_mV, rawR_mV);
    swr_last_update_ms = millis();
    // A failed I2C read comes back as 65535 or 65534. In dB it was a small upset
    // to the average; in watts it would swamp it, so leave it out.
    if (rawF_mV < 0 || rawF_mV > VREF_MV || rawR_mV < 0 || rawR_mV > VREF_MV)
        return;

    // Running average of the raw counts, for ReadADCFwdRaw() / ReadADCRefRaw() only
    adcF_sRaw = 0.1 * rawF + 0.9 * adcF_sRawOld;
    adcR_sRaw = 0.1 * rawR + 0.9 * adcR_sRawOld;
    adcF_sRawOld = adcF_sRaw;
    adcR_sRawOld = adcR_sRaw;

    // Step 2. Convert this reading to power in dBm, then to Watts
    int32_t band = ED.currentBand[ED.activeVFO];
    Pf_dBm = rawF_mV/(25 + ED.SWR_F_SlopeAdj[band]) - 84 + ED.SWR_F_Offset[band] + PAD_ATTENUATION_DB + COUPLER_ATTENUATION_DB;
    Pr_dBm = rawR_mV/(25 + ED.SWR_R_SlopeAdj[band]) - 84 + ED.SWR_R_Offset[band] + PAD_ATTENUATION_DB + COUPLER_ATTENUATION_DB;
    float32_t pf = powf(10.0f, Pf_dBm/10.0f)/1000.0f;
    float32_t pr = powf(10.0f, Pr_dBm/10.0f)/1000.0f;

    // Step 3. Average in watts
    Pf_W = SWR_POWER_EMA_ALPHA * pf + (1.0f - SWR_POWER_EMA_ALPHA) * Pf_W;
    Pr_W = SWR_POWER_EMA_ALPHA * pr + (1.0f - SWR_POWER_EMA_ALPHA) * Pr_W;
    PowerMeterAddBridgeSample(pf, pr, millis());

    // Step 4. The standing wave ratio
    swr = SWRFromPowers(Pf_W, Pr_W);
#endif
}

#ifndef USE_ANALOG_SWR
float32_t ReadADCFwdRaw(void){
    return adcF_sRaw;
}
float32_t ReadADCRefRaw(void){
    return adcR_sRaw;
}
#else
// Analog mode: running averages of the 12-bit pin counts
float32_t ReadADCFwdRaw(void){
    return adcF_sRaw;
}
float32_t ReadADCRefRaw(void){
    return adcR_sRaw;
}
#endif

// ---------- Raw bridge statistics, for the CAT BR command ----------
// Sums are kept in double: a long key-down collects thousands of readings of
// about 2000 mV, and the variance is a small difference of large sums.
static uint32_t bridgeN = 0;
static uint32_t bridgeRejected = 0;
static double bridgeSum[2] = {0, 0};
static double bridgeSumSq[2] = {0, 0};

void ClearSWRBridgeStats(void){
    bridgeN = 0;
    bridgeRejected = 0;
    bridgeSum[0] = bridgeSum[1] = 0;
    bridgeSumSq[0] = bridgeSumSq[1] = 0;
#ifdef USE_ANALOG_SWR
    bridgeClipped = 0;
#endif
}

void AccumulateSWRBridgeStats(float32_t fwd_mV, float32_t ref_mV){
    // readADCsingle() reports a failed I2C read as 65535 or 65534, far above
    // the 4096 mV full scale. Leave those out rather than average them in.
    if (fwd_mV < 0 || fwd_mV > VREF_MV || ref_mV < 0 || ref_mV > VREF_MV){
        bridgeRejected++;
        return;
    }
    bridgeN++;
    bridgeSum[0] += fwd_mV;
    bridgeSum[1] += ref_mV;
    bridgeSumSq[0] += (double)fwd_mV * fwd_mV;
    bridgeSumSq[1] += (double)ref_mV * ref_mV;
}

void SampleSWRBridge(void){
#ifndef USE_ANALOG_SWR
    float32_t fwd = (float32_t)swrADC.readADCsingle(0);
    float32_t ref = (float32_t)swrADC.readADCsingle(1);
    AccumulateSWRBridgeStats(fwd * VREF_MV / 4096., ref * VREF_MV / 4096.);
#else
    int cF, cR;
    if (ReadBridgePins(&cF, &cR)) bridgeClipped++;
    AccumulateSWRBridgeStats(CountsToMV(cF), CountsToMV(cR));
#endif
}

#ifdef USE_ANALOG_SWR
void SampleSWRBridgeZero(void){
    int cF, cR;
    ReadBridgePins(&cF, &cR);
    float32_t f = CountsToMV(cF);
    float32_t r = CountsToMV(cR);
    // Leave out a reading with RF on it: a strong signal on the antenna, or
    // the hold capacitors still discharging just after transmit
    if (f > SWR_ZERO_MAX_MV || r > SWR_ZERO_MAX_MV) return;
    if (!zeroValid){
        zeroF_mV = f;
        zeroR_mV = r;
        zeroValid = true;
        return;
    }
    zeroF_mV = SWR_ZERO_EMA_ALPHA * f + (1.0f - SWR_ZERO_EMA_ALPHA) * zeroF_mV;
    zeroR_mV = SWR_ZERO_EMA_ALPHA * r + (1.0f - SWR_ZERO_EMA_ALPHA) * zeroR_mV;
}

bool GetSWRBridgeZero(float32_t *fwd_mV, float32_t *ref_mV){
    *fwd_mV = zeroF_mV;
    *ref_mV = zeroR_mV;
    return zeroValid;
}

uint32_t GetSWRBridgeClipped(void){
    return bridgeClipped;
}
#endif

void GetSWRBridgeStats(SWRBridgeStats *stats){
    float32_t mean[2] = {0, 0}, sd[2] = {0, 0};
    if (bridgeN > 0){
        for (int c = 0; c < 2; c++){
            double m = bridgeSum[c] / bridgeN;
            double var = bridgeSumSq[c] / bridgeN - m * m;
            mean[c] = (float32_t)m;
            sd[c] = (var > 0) ? (float32_t)sqrt(var) : 0.0f;
        }
    }
    stats->n = bridgeN;
    stats->rejected = bridgeRejected;
    stats->fwdMean_mV = mean[0];
    stats->fwdSD_mV = sd[0];
    stats->refMean_mV = mean[1];
    stats->refSD_mV = sd[1];
}


/**
 * Get the most recently calculated SWR value.
 *
 * Returns the SWR computed by the last call to read_SWR(). Values typically
 * range from 1.0 (perfect match) to 10+ (severe mismatch).
 *
 * @return SWR (Standing Wave Ratio) as a unitless ratio
 */
float32_t ReadSWR(void){
    return swr;
}

/**
 * Get the most recently calculated forward power.
 *
 * Returns the forward power computed by the last call to read_SWR().
 * This is the power being transmitted toward the antenna.
 *
 * @return Forward power in watts
 */
float32_t ReadForwardPower(void){
    return Pf_W;
}

/**
 * Get the most recently calculated reflected power.
 *
 * Returns the reflected power computed by the last call to read_SWR().
 * This is the power being reflected back from the antenna due to impedance mismatch.
 *
 * @return Reflected power in watts
 */
float32_t ReadReflectedPower(void){
    return Pr_W;
}

uint32_t ReadSWRLastUpdateMs(void){
    return swr_last_update_ms;
}


/**
 * Initialize the SWR measurement hardware (AD7991 ADC).
 *
 * Attempts to initialize the AD7991 4-channel ADC used for forward and
 * reflected power measurement. Tries two possible I2C addresses:
 * 1. Primary address: AD7991_I2C_ADDR1
 * 2. Alternative address: AD7991_I2C_ADDR2
 *
 * Updates BIT (Built-In Test) results with hardware presence status and
 * the I2C address where the ADC was found (if successful).
 *
 * @return ESUCCESS if ADC initialized at either address, ENOI2C if not found
 */
errno_t InitSWRControl(void){  

#ifdef USE_ANALOG_SWR
    // Analog mode: no AD7991 required
    pinMode(SWR_FWD_PIN, INPUT);
    pinMode(SWR_REV_PIN, INPUT);

    // 12 bits to match ADC_COUNTS, with hardware averaging
    analogReadResolution(ADC_BITS);
    analogReadAveraging(ADC_AVERAGING);

    bit_results.V12_LPF_AD7991_present = false;

    Pf_W = 0.0f;
    Pr_W = 0.0f;
    swr  = 1.0f;
    adcF_sRaw = 0.0f;
    adcR_sRaw = 0.0f;
    zeroF_mV = 0.0f;
    zeroR_mV = 0.0f;
    zeroValid = false;
  
    return ESUCCESS;

#else
    // Digital mode: developer AD7991 init unchanged
    bit_results.V12_LPF_AD7991_present = false;
    if (swrADC.begin(AD7991_I2C_ADDR1,&Wire2)){
        bit_results.V12_LPF_AD7991_present = true;
        bit_results.AD7991_I2C_ADDR = AD7991_I2C_ADDR1;
        return ESUCCESS;
    }
    Debug("AD7991 not found at 0x"+String(AD7991_I2C_ADDR1,HEX));

    if (swrADC.begin(AD7991_I2C_ADDR2,&Wire2)){
        bit_results.V12_LPF_AD7991_present = true;
        bit_results.AD7991_I2C_ADDR = AD7991_I2C_ADDR2;
        Debug("AD7991 found at alternative 0x"+String(AD7991_I2C_ADDR2,HEX));
        return ESUCCESS;
    }
    Debug("AD7991 not found at 0x"+String(AD7991_I2C_ADDR2,HEX));
    return ENOI2C;
#endif
}


