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

#ifndef LPFBOARD_H
#define LPFBOARD_H
#include "SDT.h"

/**
 * @brief Initialize the LPF board hardware and all subsystems
 * @return ESUCCESS on success, ENOI2C if I2C communication fails
 * @note Initializes BPF path control, XVTR, PA, antenna selection, and SWR measurement
 */
errno_t InitializeLPFBoard(void);

/**
 * @brief Route TX signal through band-pass filters
 * @note Enables BPF in transmit path for harmonic suppression
 */
void TXSelectBPF(void);

/**
 * @brief Bypass band-pass filters in TX path
 * @note Used for direct transmission without BPF filtering
 */
void TXBypassBPF(void);

/**
 * @brief Route RX signal through band-pass filters
 * @note Enables BPF in receive path for selectivity
 */
void RXSelectBPF(void);

/**
 * @brief Bypass band-pass filters in RX path
 * @note Used for wideband reception without BPF filtering
 */
void RXBypassBPF(void);

/**
 * @brief Initialize the BPF path control hardware
 * @return ESUCCESS on success, error code on failure
 */
errno_t InitBPFPathControl(void);

/**
 * @brief Enable transverter (XVTR) mode
 * @note Routes signals through external transverter for VHF/UHF operation
 */
void SelectXVTR(void);

/**
 * @brief Bypass transverter and use direct HF path
 * @note Returns to normal HF operation without transverter
 */
void BypassXVTR(void);

/**
 * @brief Initialize the transverter control hardware
 * @return ESUCCESS on success, error code on failure
 */
errno_t InitXVTRControl(void);

/**
 * @brief Enable the 100W power amplifier
 * @note Routes TX signal through external 100W PA
 */
void Select100WPA(void);

/**
 * @brief Bypass the 100W power amplifier
 * @note Uses internal low-power transmit path
 */
void Bypass100WPA(void);

/**
 * @brief Initialize the 100W PA control hardware
 * @return ESUCCESS on success, error code on failure
 */
errno_t Init100WPAControl(void);

/**
 * @brief Select low-pass filter for specified amateur radio band
 * @param band Band number (0-10): 60M, 160M, 80M, 40M, 30M, 20M, 17M, 15M, 12M, 10M, 6M
 * @note Automatically switches appropriate LPF for harmonic suppression
 */
void SelectLPFBand(int32_t band);

/**
 * @brief Select antenna output connector
 * @param antenna Antenna number (0-3) for multi-antenna switching
 * @note Configures antenna relay matrix for selected output
 */
void SelectAntenna(uint8_t antenna);

/**
 * @brief Initialize the antenna selection control hardware
 * @return ESUCCESS on success, error code on failure
 */
errno_t InitAntennaControl(void);

/**
 * @brief Retrieve SWR and power values from the SWR bridge.
 * @note Values are stored in internal variables and retrieved using ReadSWR function (etc.)
 */
void PerformSWRBridgeReading(void);

/**
 * @brief Read Standing Wave Ratio (SWR) from directional coupler
 * @return SWR value as a ratio (e.g., 1.5 for 1.5:1 SWR)
 * @note Calculated from forward and reflected power measurements
 */
float32_t ReadSWR(void);

/**
 * @brief Read forward power from directional coupler
 * @return Forward power in watts
 * @note Measured via AD7991 ADC from directional coupler
 */
float32_t ReadForwardPower(void);

/**
 * @brief Read reflected power from directional coupler
 * @return Reflected power in watts
 * @note Measured via AD7991 ADC from directional coupler
 */
float32_t ReadReflectedPower(void);

// Timestamp (ms) of the most recent SWR update (used by display to detect TX activity)
uint32_t ReadSWRLastUpdateMs(void);

/**
 * @brief Statistics of the raw SWR bridge readings collected since the last clear
 * @note Raw means before the 0.1/0.9 running average, so a mean over a steady
 *       carrier is free of the average's lag. Used by the CAT BR command.
 */
typedef struct {
    uint32_t n;            // number of readings
    uint32_t rejected;     // readings left out: outside 0 to 4096 mV, a failed I2C read
    float32_t fwdMean_mV;  // forward detector, mean
    float32_t fwdSD_mV;    // forward detector, standard deviation
    float32_t refMean_mV;  // reflected detector, mean
    float32_t refSD_mV;    // reflected detector, standard deviation
} SWRBridgeStats;

/**
 * @brief Discard the raw bridge readings collected so far
 */
void ClearSWRBridgeStats(void);

/**
 * @brief Add one pair of raw bridge readings to the statistics
 * @param fwd_mV Forward detector reading in mV
 * @param ref_mV Reflected detector reading in mV
 * @note PerformSWRBridgeReading() calls this for every reading it takes. A pair
 *       with either value outside 0 to 4096 mV, which is how a failed I2C read
 *       shows up, is ignored.
 */
void AccumulateSWRBridgeStats(float32_t fwd_mV, float32_t ref_mV);

/**
 * @brief Read both detectors once, now, and add the readings to the statistics
 * @note For readings while receiving, when PerformSWRBridgeReading() does not run.
 *       Does not touch the running average or the power and SWR values.
 */
void SampleSWRBridge(void);

/**
 * @brief Get the statistics of the raw bridge readings collected since the last clear
 * @param stats Filled in; the means and deviations are 0 when n is 0
 */
void GetSWRBridgeStats(SWRBridgeStats *stats);

#ifdef USE_ANALOG_SWR
/**
 * @brief Read both diode-detector pins once while receiving, to learn their
 *        voltage with no RF (the ADC's offset)
 * @note DSP.cpp calls this every 100 ms in the receive states. A reading above
 *       100 mV on either pin carries RF and is left out. The zero is a running
 *       average; it does not touch the bridge statistics.
 */
void SampleSWRBridgeZero(void);

/**
 * @brief The detector pins' voltage with no RF, in mV
 * @return false until SampleSWRBridgeZero() has accepted a reading
 */
bool GetSWRBridgeZero(float32_t *fwd_mV, float32_t *ref_mV);

/**
 * @brief Number of readings since the last ClearSWRBridgeStats() in which either
 *        pin was at the ADC's full scale (3.3 V), so the voltage may be higher
 */
uint32_t GetSWRBridgeClipped(void);

/**
 * @brief Line powers for one pair of detector pin readings
 * @param fwd_mV, ref_mV Pin voltages in mV
 * @param pf_W, pr_W Forward and reflected power on the line, in W
 * @note The diode model (SWRDiode.h) with the parameters in ED, the current
 *       band's couplings, and the receive-time zero (0 mV before there is one)
 */
void DiodeLinePowers(float32_t fwd_mV, float32_t ref_mV, float32_t *pf_W, float32_t *pr_W);
#endif

/**
 * @brief Initialize the SWR measurement hardware (AD7991 ADC)
 * @return ESUCCESS on success, ENOI2C if I2C communication fails
 */
errno_t InitSWRControl(void);

/**
 * @brief Convert band number to BCD format for filter switching
 * @param band Band number (0-10)
 * @return 4-bit BCD value for band selection
 * @note BCD format required by LPF relay driver circuitry
 */
uint8_t BandToBCD(int32_t band);

/**
 * @brief Update MCP23017 GPIO registers with current state
 * @note Writes cached register values to hardware via I2C
 */
void UpdateMCPRegisters(void);

// For unit testing - access to internal register state

/**
 * @brief Get the current LPF register state from hardwareRegister
 * @return 16-bit register state value
 * @note This function is intended for unit testing only
 */
uint16_t GetLPFRegisterState(void);

/**
 * @brief Set the LPF register state in hardwareRegister
 * @param value 16-bit register state to set
 * @note This function is intended for unit testing only
 */
void SetLPFRegisterState(uint16_t value);

/**
 * @brief Get the current MCP23017 GPIO register values
 * @return 16-bit value combining GPIOA and GPIOB
 * @note This function is intended for unit testing only
 */
uint16_t GetLPFMCPRegisters(void);

/**
 * @brief Get the cached GPIOA register value
 * @return 8-bit GPIOA cache value
 * @note This function is intended for unit testing only
 */
uint8_t GetLPFMCPAOld(void);

/**
 * @brief Get the cached GPIOB register value
 * @return 8-bit GPIOB cache value
 * @note This function is intended for unit testing only
 */
uint8_t GetLPFMCPBOld(void);

/**
 * @brief Set the cached GPIOA register value
 * @param value 8-bit value to store in GPIOA cache
 * @note This function is intended for unit testing only
 */
void SetLPFMCPAOld(uint8_t value);

/**
 * @brief Set the cached GPIOB register value
 * @param value 8-bit value to store in GPIOB cache
 * @note This function is intended for unit testing only
 */
void SetLPFMCPBOld(uint8_t value);

#endif // LPFBOARD_H
