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
 * @file MainBoard_DisplayMenus.cpp
 * @brief Menu system for Phoenix SDR radio configuration
 *
 * This module implements the complete hierarchical menu system including:
 * - Variable increment/decrement with type-safe bounds checking
 * - Menu structure definitions (primary and secondary menus)
 * - Menu navigation functions
 * - Menu rendering functions
 * - Parameter value adjustment handlers
 *
 * Menu Architecture:
 * - Primary menu: Top-level categories (RF Options, CW Options, etc.)
 * - Secondary menu: Options within each category
 * - UPDATE state: Value adjustment for selected parameter
 *
 * @see MainBoard_Display.h for menu structure definitions
 * @see MainBoard_Display.cpp for display infrastructure
 */

#include "SDT.h"
#include "MainBoard_Display.h"
#include <RA8875.h>

// External references to objects defined in MainBoard_Display.cpp
extern RA8875 tft;
extern bool redrawParameter;

///////////////////////////////////////////////////////////////////////////////
// VARIABLE MANIPULATION FUNCTIONS
///////////////////////////////////////////////////////////////////////////////

/**
 * Increment a variable with type-safe bounds checking.
 */
void IncrementVariable(const VariableParameter *bv) {
    if (bv->variable == NULL) {
        return;
    }

    switch (bv->type) {
        case TYPE_I8: {
            int8_t value = *(int8_t *)bv->variable;
            value = value + bv->limits.i8.step;
            if (value > bv->limits.i8.max){
                value = bv->limits.i8.max;
            }
            *(int8_t *)bv->variable = value;
            return;
        }
        case TYPE_I16: {
            int16_t value = *(int16_t *)bv->variable;
            value = value + bv->limits.i16.step;
            if (value > bv->limits.i16.max){
                value = bv->limits.i16.max;
            }
            *(int16_t *)bv->variable = value;
            return;
        }
        case TYPE_I32: {
            int32_t value = *(int32_t *)bv->variable;
            value = value + bv->limits.i32.step;
            if (value > bv->limits.i32.max){
                value = bv->limits.i32.max;
            }
            *(int32_t *)bv->variable = value;
            return;
        }
        case TYPE_I64: {
            int64_t value = *(int64_t *)bv->variable;
            value = value + bv->limits.i64.step;
            if (value > bv->limits.i64.max){
                value = bv->limits.i64.max;
            }
            *(int64_t *)bv->variable = value;
            return;
        }
        case TYPE_F32: {
            float32_t value = *(float32_t *)bv->variable;
            value = value + bv->limits.f32.step;
            if (value > bv->limits.f32.max){
                value = bv->limits.f32.max;
            }
            *(float32_t *)bv->variable = value;
            return;
        }
        case TYPE_KeyTypeId: {
            int8_t value = *(int8_t *)bv->variable;
            value = value + bv->limits.keyType.step;
            if (value > (int8_t)bv->limits.keyType.max){
                value = (int8_t)bv->limits.keyType.max;
            }
            *(KeyTypeId *)bv->variable = (KeyTypeId)value;
            return;
        }
        case TYPE_BOOL: {
            bool value = *(bool *)bv->variable;
            *(bool *)bv->variable = !value;
            return;
        }
        default:
            return;
    }
}

/**
 * Decrement a variable with type-safe bounds checking.
 */
void DecrementVariable(const VariableParameter *bv) {
    if (bv->variable == NULL) {
        return;
    }
    switch (bv->type) {
        case TYPE_I8: {
            int8_t value = *(int8_t *)bv->variable;
            value = value - bv->limits.i8.step;
            if (value < bv->limits.i8.min){
                value = bv->limits.i8.min;
            }
            *(int8_t *)bv->variable = value;
            return;
        }
        case TYPE_I16: {
            int16_t value = *(int16_t *)bv->variable;
            value = value - bv->limits.i16.step;
            if (value < bv->limits.i16.min){
                value = bv->limits.i16.min;
            }
            *(int16_t *)bv->variable = value;
            return;
        }
        case TYPE_I32: {
            int32_t value = *(int32_t *)bv->variable;
            value = value - bv->limits.i32.step;
            if (value < bv->limits.i32.min){
                value = bv->limits.i32.min;
            }
            *(int32_t *)bv->variable = value;
            return;
        }
        case TYPE_I64: {
            int64_t value = *(int64_t *)bv->variable;
            value = value - bv->limits.i64.step;
            if (value < bv->limits.i64.min){
                value = bv->limits.i64.min;
            }
            *(int64_t *)bv->variable = value;
            return;
        }
        case TYPE_F32: {
            float32_t value = *(float32_t *)bv->variable;
            value = value - bv->limits.f32.step;
            if (value < bv->limits.f32.min){
                value = bv->limits.f32.min;
            }
            *(float32_t *)bv->variable = value;
            return;
        }
        case TYPE_KeyTypeId: {
            int8_t value = *(int8_t *)bv->variable;
            value = value - bv->limits.keyType.step;
            if (value < (int8_t)bv->limits.keyType.min){
                value = (int8_t)bv->limits.keyType.min;
            }
            *(KeyTypeId *)bv->variable = (KeyTypeId)value;
            return;
        }
        case TYPE_BOOL: {
            bool value = *(bool *)bv->variable;
            *(bool *)bv->variable = !value;
            return;
        }
        default:
            return;
    }
}

/**
 * Get variable value as a String for display
 */
String GetVariableValueAsString(const VariableParameter *vp) {
    if (vp == NULL || vp->variable == NULL) {
        return String("NULL");
    }

    switch(vp->type) {
        case TYPE_I8:
            return String(*(int8_t*)vp->variable);
        case TYPE_I16:
            return String(*(int16_t*)vp->variable);
        case TYPE_I32:
            return String(*(int32_t*)vp->variable);
        case TYPE_I64:
            return String((long)*(int64_t*)vp->variable);
        case TYPE_F32:
            return String(*(float32_t*)vp->variable);
        case TYPE_KeyTypeId:
            return String(*(int8_t*)vp->variable);
        case TYPE_BOOL:
            return String(*(bool*)vp->variable ? "true" : "false");
        default:
            return String("UNKNOWN_TYPE");
    }
}

///////////////////////////////////////////////////////////////////////////////
// MENU STRUCTURE DEFINITIONS
///////////////////////////////////////////////////////////////////////////////

// RF Set Menu variable parameters
VariableParameter ssbPower = {
    .variable = NULL,
    .type = TYPE_F32,
    .limits = {.f32 = {.min = 0.0f, .max=20.0f, .step=0.5f}}
};

VariableParameter cwPower = {
    .variable = NULL,
    .type = TYPE_F32,
    .limits = {.f32 = {.min = 0.0f, .max=20.0f, .step=0.5f}}
};

VariableParameter gain = {
    .variable = &ED.rfGainAllBands_dB,
    .type = TYPE_F32,
    .limits = {.f32 = {.min = -5.0f, .max=20.0f, .step=0.5f}}
};

VariableParameter rxAtten = {
    .variable = NULL,
    .type = TYPE_F32,
    .limits = {.f32 = {.min = 0.0f, .max=31.5f, .step=0.5f}}
};

VariableParameter txAttenCW = {
    .variable = NULL,
    .type = TYPE_F32,
    .limits = {.f32 = {.min = 0.0f, .max=31.5f, .step=0.5f}}
};

//VariableParameter txAttenSSB = {
//    .variable = NULL,
//    .type = TYPE_F32,
//    .limits = {.f32 = {.min = 0.0f, .max=31.5f, .step=0.5f}}
//};

VariableParameter antenna = {
    .variable = NULL,
    .type = TYPE_I32,
    .limits = {.i32 = {.min = 0, .max=3, .step=1}}
};

/**
 * Post-update callback to apply RX attenuation value to hardware.
 * Called after rxAtten variable is modified via menu.
 */
void UpdateRatten(void){
    SetRXAttenuation(*(float32_t *)rxAtten.variable);
    SetInterrupt(iPOWER_CHANGE);
}

/**
 * Post-update callback to apply TX attenuation value for CW mode.
 * Called after txAttenCW variable is modified via menu.
 */
void UpdateTXAttenCW(void){
    // ED.Xatten[band] was changed. Change the set power so they are consistent
    float32_t att_dB = *(float32_t *)txAttenCW.variable;
    float32_t p = CalculateCWPowerLevel(att_dB,ED.PA100Wactive);
    if ((p >= 0) && (p <= 100*1000)){
        ED.powerOutCW[ED.currentBand[ED.activeVFO]] = p*1000;
        Debug("TXAtten "+String(att_dB)+"dB gives power [W]:"+String(p));
    } else {
        Debug("Updating TXAtten resulted in invalid power [W]:"+String(p));
    }
    SetInterrupt(iPOWER_CHANGE);
}

void UpdateSSBPower(void){
    float32_t setPower = *(float32_t *)ssbPower.variable;
    // Gain is calculated by DSP chain... do nothing here
    Debug("SSB set power is " + String(setPower));
}

void UpdateCWPower(void){
    float32_t setPower_W = *(float32_t *)cwPower.variable;
    bool psel;
    float32_t att_dB = CalculateCWAttenuation(setPower_W,&psel);
    if ((att_dB >= 0) && (att_dB < 32)){
        ED.XAttenCW[ED.currentBand[ED.activeVFO]] = att_dB;
        //Debug("Power "+String(setPower_W)+"W gives attenuation [dB]:"+String(att_dB));
    } else {
        Debug("Updating power resulted in invalid atten [dB]:"+String(att_dB));
    }
    SetInterrupt(iPOWER_CHANGE);
}

struct SecondaryMenuOption RFSet[6] = {
    "SSB Power", variableOption, &ssbPower, NULL, (void *)UpdateSSBPower,
    "CW Power", variableOption, &cwPower, NULL, (void *)UpdateCWPower,
    "RX Attenuation",variableOption, &rxAtten, NULL, (void *)UpdateRatten,
    "Antenna",variableOption, &antenna, NULL, (void *)UpdateTuneState,
    //"[__RX DSP Gain]",variableOption, &gain, NULL, NULL,
    //"[__TX Attenuation(CW)]",variableOption, &txAttenCW, NULL, (void *)UpdateTXAttenCW,
};

// CW Options menu
VariableParameter wpm = {
    .variable = &ED.currentWPM,
    .type = TYPE_I32,
    .limits = {.i32 = {.min = 5, .max=50, .step=1}}
};

/**
 * Menu callback to select straight key mode for CW operation.
 * Sets keyType to KeyTypeId_Straight in the EEPROM data structure.
 */
void SelectStraightKey(void){
    ED.keyType = KeyTypeId_Straight;
}

/**
 * Menu callback to select electronic keyer mode for CW operation.
 * Sets keyType to KeyTypeId_Keyer in the EEPROM data structure.
 */
void SelectKeyer(void){
    ED.keyType = KeyTypeId_Keyer;
}

/**
 * Menu callback to flip the paddle configuration (dit/dah swap).
 * Toggles the keyerFlip flag in the EEPROM data structure.
 */
void FlipPaddle(void){
    ED.keyerFlip = !ED.keyerFlip;
}

VariableParameter cwf = {
    .variable = &ED.CWFilterIndex,
    .type = TYPE_I32,
    .limits = {.i32 = {.min = 0, .max=5, .step=1}}
};

VariableParameter stv = {
    .variable = &ED.sidetoneVolume,
    .type = TYPE_F32,
    .limits = {.f32 = {.min = 0.0F, .max=500.0F, .step=1.0F}}
};

struct SecondaryMenuOption CWOptions[6] = {
    "WPM", variableOption, &wpm, NULL, (void *)UpdateDitLength,
    "Straight key", functionOption, NULL, (void *)SelectStraightKey, NULL,
    "Keyer", functionOption, NULL, (void *)SelectKeyer, NULL,
    "Flip paddle", functionOption, NULL, (void *)FlipPaddle, NULL,
    "CW Filter", variableOption, &cwf, NULL, NULL,
    "Sidetone volume", variableOption, &stv, NULL, (void *)UpdateSidetoneOscillator,
};

/**
 * Menu callback to disable Automatic Gain Control (AGC).
 * Sets AGC mode to AGCOff in the EEPROM data structure.
 */
void SelectAGCOff(void){ ED.agc = AGCOff; }

/**
 * Menu callback to set AGC to Long mode (slowest attack/release).
 * Sets AGC mode to AGCLong in the EEPROM data structure.
 */
void SelectAGCLong(void){ ED.agc = AGCLong; }

/**
 * Menu callback to set AGC to Slow mode.
 * Sets AGC mode to AGCSlow in the EEPROM data structure.
 */
void SelectAGCSlow(void){ ED.agc = AGCSlow; }

/**
 * Menu callback to set AGC to Medium mode.
 * Sets AGC mode to AGCMed in the EEPROM data structure.
 */
void SelectAGCMedium(void){ ED.agc = AGCMed; }

/**
 * Menu callback to set AGC to Fast mode (fastest attack/release).
 * Sets AGC mode to AGCFast in the EEPROM data structure.
 */
void SelectAGCFast(void){ ED.agc = AGCFast; }

/**
 * Menu callback to toggle the automatic notch filter on/off.
 * Flips the ANR_notchOn flag in the EEPROM data structure.
 */
void ToggleAutonotch(void){
    if (ED.ANR_notchOn)
        ED.ANR_notchOn = 0;
    else
        ED.ANR_notchOn = 1;
}
/**
 * Menu callback to disable noise reduction.
 * Sets noise reduction mode to NROff in the EEPROM data structure.
 */
void SelectNROff(void){ ED.nrOptionSelect = NROff; }

/**
 * Menu callback to enable Kim noise reduction algorithm.
 * Sets noise reduction mode to NRKim in the EEPROM data structure.
 */
void SelectNRKim(void){ ED.nrOptionSelect = NRKim; }

/**
 * Menu callback to enable spectral noise reduction algorithm.
 * Sets noise reduction mode to NRSpectral in the EEPROM data structure.
 */
void SelectNRSpectral(void){ ED.nrOptionSelect = NRSpectral; }

/**
 * Menu callback to enable LMS (Least Mean Squares) noise reduction algorithm.
 * Sets noise reduction mode to NRLMS in the EEPROM data structure.
 */
void SelectNRLMS(void){ ED.nrOptionSelect = NRLMS; }

/**
 * Menu callback to start the equalizer adjustment interface.
 * Triggers an interrupt to enter the equalizer adjustment mode.
 */
void StartEqualizerAdjust(void){
    SetInterrupt(iEQUALIZER);
}

struct SecondaryMenuOption AudioOptions[11] = {
    "AGC Off", functionOption, NULL, (void *)SelectAGCOff, NULL,
    "AGC Long", functionOption, NULL, (void *)SelectAGCLong, NULL,
    "AGC Slow", functionOption, NULL, (void *)SelectAGCSlow, NULL,
    "AGC Medium", functionOption, NULL, (void *)SelectAGCMedium, NULL,
    "AGC Fast", functionOption, NULL, (void *)SelectAGCFast, NULL,
    "Adjust Equalizers",functionOption, NULL, (void *)StartEqualizerAdjust, NULL,
    "Toggle Autonotch", functionOption, NULL, (void *)ToggleAutonotch, NULL,
    "Noise Reduction Off", functionOption, NULL, (void *)SelectNROff, NULL,
    "Kim Noise Reduction", functionOption, NULL, (void *)SelectNRKim, NULL,
    "Spectral Noise Reduc.", functionOption, NULL, (void *)SelectNRSpectral, NULL,
    "LMS Noise Reduction", functionOption, NULL, (void *)SelectNRLMS, NULL,
};

// Microphone Options
VariableParameter micg = {
    .variable = &ED.currentMicGain,
    .type = TYPE_I32,
    .limits = {.i32 = {.min = -10, .max=30, .step=1}}
};

// Drive level applied in software to the USB transmit audio in digital mode -
// the digital-mode equivalent of microphone gain.
VariableParameter digdrive = {
    .variable = &ED.digitalDriveLevel,
    .type = TYPE_I32,
    .limits = {.i32 = {.min = 0, .max=100, .step=1}}
};

// Level applied to the USB receive audio sent to the host. With AGC off the
// receive chain applies a fixed gain, so this is the only thing standing between
// a strong signal and a clipped USB stream.
VariableParameter digrx = {
    .variable = &ED.digitalRxLevel,
    .type = TYPE_I32,
    .limits = {.i32 = {.min = 0, .max=100, .step=1}}
};

// The SSB transmit audio source item cycles microphone -> single tone ->
// two-tone, and its label shows the source in use. Not saved (see
// SetTXAudioSource()). TXSourceMenuRefreshLabel() keeps it in step.
static char txSourceLabel[24];

/**
 * Write the transmit audio source menu item's label for the current source.
 */
void TXSourceMenuRefreshLabel(void){
    const char *name;
    switch (GetTXAudioSource()){
        case TX_SOURCE_SINGLE_TONE: name = "1 kHz tone"; break;
        case TX_SOURCE_TWO_TONE:    name = "2-tone IMD"; break;
        case TX_SOURCE_MIC:
        default:                    name = "Microphone"; break;
    }
    snprintf(txSourceLabel, sizeof(txSourceLabel), "TX src: %s", name);
}

/**
 * Menu callback to step the SSB transmit audio source to the next one:
 * microphone, 1 kHz test tone, 700 + 1900 Hz two-tone, then back to microphone.
 */
void CycleTXAudioSource(void){
    SetTXAudioSource(((int32_t)GetTXAudioSource() + 1) % TX_SOURCE_COUNT);
    TXSourceMenuRefreshLabel();
}

// The CESSB item is a toggle whose label says what selecting it will do, as the
// ATU menu's toggles do. CESSBMenuRefreshLabel() keeps it in step with ED.
static char cessbLabel[16];

/**
 * Write the CESSB menu item's label for the current setting.
 */
void CESSBMenuRefreshLabel(void){
    snprintf(cessbLabel, sizeof(cessbLabel), "%s", ED.cessbEnabled ? "Disable CESSB" : "Enable CESSB");
}

/**
 * Menu callback to turn Controlled Envelope SSB on or off for SSB transmit.
 * Flips ED.cessbEnabled; the transmit chain reads it every block.
 */
void ToggleCESSB(void){
    ED.cessbEnabled = !ED.cessbEnabled;
    CESSBMenuRefreshLabel();
}

// CESSB processor level: dB of gain ahead of the clipper (DSP_CESSB.h)
VariableParameter cessbDrive = {
    .variable = &ED.cessbDrive_dB,
    .type = TYPE_I32,
    .limits = {.i32 = {.min = 0, .max = CESSB_DRIVE_MAX_DB, .step = 1}}
};

struct SecondaryMenuOption MicOptions[6] = {
    "Mic gain", variableOption, &micg, NULL, NULL,
    "USB drive", variableOption, &digdrive, NULL, NULL,
    "USB RX level", variableOption, &digrx, NULL, NULL,
    txSourceLabel, functionOption, NULL, (void *)CycleTXAudioSource, NULL,
    cessbLabel, functionOption, NULL, (void *)ToggleCESSB, NULL,
    "CESSB level (dB)", variableOption, &cessbDrive, NULL, NULL,
};

// Calibration Menu
VariableParameter rflevelcal = {
    .variable = NULL, // will be set to &ED.dbm_calibration[ED.currentBand[ED.activeVFO]]
    .type = TYPE_F32,
    .limits = {.f32 = {.min = -20.0F, .max=50.0F, .step=0.5F}}
};

/**
 * Menu callback to start frequency calibration process.
 * Triggers an interrupt to enter the frequency calibration mode.
 */
void StartFreqCal(void){
    SetInterrupt(iCALIBRATE_FREQUENCY);
}

/**
 * Menu callback to start receive IQ calibration process.
 * Triggers an interrupt to enter the RX IQ calibration mode.
 */
void StartRXIQCal(void){
    SetInterrupt(iCALIBRATE_RX_IQ);
}

/**
 * Menu callback to start transmit IQ calibration process.
 * Triggers an interrupt to enter the TX IQ calibration mode.
 */
void StartTXIQCal(void){
    SetInterrupt(iCALIBRATE_TX_IQ);
}

/**
 * Menu callback to start power amplifier calibration process.
 * Triggers an interrupt to enter the PA power calibration mode.
 */
void StartPowerCal(void){
    SetInterrupt(iCALIBRATE_POWER);
}

struct SecondaryMenuOption CalOptions[5] = {
    "S meter level", variableOption, &rflevelcal, NULL, NULL,
    "Frequency", functionOption, NULL, (void *)StartFreqCal, NULL,
    "Receive IQ", functionOption, NULL, (void *)StartRXIQCal, NULL,
    "Transmit IQ", functionOption, NULL, (void *)StartTXIQCal, NULL,
    "Power", functionOption, NULL, (void *)StartPowerCal, NULL,
};

// Display menu
VariableParameter spectrumfloor = {
    .variable = NULL,
    .type = TYPE_I16,
    .limits = {.i16 = {.min = -100, .max=100, .step=1}}
};

VariableParameter spectrumscale = {
    .variable = &ED.spectrumScale,
    .type = TYPE_I32,
    .limits = {.i32 = {.min = 0, .max=4, .step=1}}
};

/**
 * Post-update callback when spectrum scale is modified.
 * Marks the spectrum pane as stale to trigger a redraw with the new scale.
 */
void ScaleUpdated(void){
    extern Pane PaneSpectrum;
    PaneSpectrum.stale = true;
}

VariableParameter spectrumgrid = {
    .variable = &ED.spectrumGrid,
    .type = TYPE_BOOL,
    .limits = {.b = {.min = false, .max = true, .step = 1}}
};

void EnableAutonoisefloor(void){
    ED.spectrumFloorAuto = 1;
}
void DisableAutonoisefloor(void){
    ED.spectrumFloorAuto = 0;
}

struct SecondaryMenuOption DisplayOptions[5] = {
    "Auto spectrum floor", functionOption, NULL, (void *)EnableAutonoisefloor, NULL,
    "Manual spectrum floor", functionOption, NULL, (void *)DisableAutonoisefloor, NULL,
    "Spectrum floor", variableOption, &spectrumfloor, NULL, NULL,
    "Spectrum scale", variableOption, &spectrumscale, NULL, (void *)ScaleUpdated,
    "Spectrum grid", variableOption, &spectrumgrid, NULL, (void *)ScaleUpdated,
};

// EEPROM Menu
struct SecondaryMenuOption EEPROMOptions[3] = {
    "Save data to storage", functionOption, NULL, (void *)SaveDataToStorage, NULL,
    "Load from SD card", functionOption, NULL, (void *)RestoreDataFromSDCard, NULL,
    "Print data to Serial", functionOption, NULL, (void *)PrintEDToSerial, NULL,
};

// Diagnostic Menu
void GotoDisplayBIT(void){
    SetInterrupt(iBITDISPLAY);
}

void RestoreReceiveEQ(void){
    for (size_t k = 0; k < EQUALIZER_CELL_COUNT; k++){
        ED.equalizerRec[k] = 100;
    }
}

// "Buffer print" prints the last hardware register write (LPF and BPF bands, antenna,
// TX/RX and VFO bits, attenuators) over Debug(); "Print stored data" prints every field of
// the stored configuration (ED), calibrations included, over Serial
struct SecondaryMenuOption DiagnosticOptions[4] = {
    "I2C BIT test", functionOption, NULL, (void *)GotoDisplayBIT, NULL,
    "Restore receive EQ", functionOption, NULL, (void *)RestoreReceiveEQ, NULL,
    "Buffer print", functionOption, NULL, (void *)buffer_pretty_print_last_entry, NULL,
    "Print stored data", functionOption, NULL, (void *)PrintEDToSerial, NULL,
};

// Sample Rate Menu
/**
 * Menu callback to run the radio at 192 ksps. Changes the sample rate at run time.
 */
void SelectSampleRate192(void){
    ChangeSampleRate(SAMPLE_RATE_192K);
}

/**
 * Menu callback to run the radio at 176.4 ksps. Changes the sample rate at run time.
 */
void SelectSampleRate176(void){
    ChangeSampleRate(SAMPLE_RATE_176K);
}

struct SecondaryMenuOption SampleRateOptions[2] = {
    "192 ksps", functionOption, NULL, (void *)SelectSampleRate192, NULL,
    "176.4 ksps", functionOption, NULL, (void *)SelectSampleRate176, NULL,
};

#ifdef ATU_PRESENT
extern bool redrawMenu;          // defined with the menu navigation, below
// ATU menu. Everything acts on the antenna selected for this band (RF Options ->
// Antenna): the ATU can be bypassed or enabled, and the output connector chosen, per
// antenna; the memory is per band and antenna. Manual relay control is over CAT (AT).
// Toggles are function items whose labels say what selecting them will do.
static char atuEnableLabel[24];
static char atuClearLabel[32];
static char atuOutputLabel[24];
static bool atuClearArmed = false;       // "Clear memory" pressed once; see ATUMenuClearIsArmed()
static uint32_t atuClearArmed_ms = 0;    // millis() of that press
#define ATU_CLEAR_ARM_MS 10000           // a second press within this long clears

/**
 * True if "Clear memory" has been pressed once and a second press would still clear.
 * The first press lapses after ATU_CLEAR_ARM_MS.
 */
static bool ATUMenuClearIsArmed(void){
    if (atuClearArmed && ((uint32_t)(millis() - atuClearArmed_ms) >= ATU_CLEAR_ARM_MS)) atuClearArmed = false;
    return atuClearArmed;
}

/**
 * Write the ATU menu's changing labels for the current antenna's state.
 */
void ATUMenuRefreshLabels(void){
    int32_t ant = ATUCurrentAntenna();
    snprintf(atuEnableLabel, sizeof(atuEnableLabel), "%s", ATUAntennaEnabled(ant) ? "Bypass ATU" : "Enable ATU");
    if (ATUMenuClearIsArmed())
        snprintf(atuClearLabel, sizeof(atuClearLabel), "Press again to clear");
    else
        snprintf(atuClearLabel, sizeof(atuClearLabel), "Clear memory, ant %ld", (long)ant);
    snprintf(atuOutputLabel, sizeof(atuOutputLabel), "Output: %s", ATUAntennaBalun(ant) ? "balun" : "coax");
}

/**
 * Cancel a pending "press again to clear" (the menu moved off the item).
 */
void ATUMenuDisarm(void){
    atuClearArmed = false;
}

/**
 * Menu callback: bypass the ATU on this antenna, or enable it again.
 */
void ATUMenuToggleEnable(void){
    int32_t ant = ATUCurrentAntenna();
    ATUSetEnabled(ant, !ATUAntennaEnabled(ant));
}

/**
 * Menu callback: show the tuning status table (UI state ATU_STATUS; HOME returns).
 */
void ATUMenuShowTable(void){
    SetInterrupt(iATUSTATUSDISPLAY);
}

/**
 * Menu callback: clear the memory of every band for this antenna. The first press
 * arms and re-opens the menu on this item; a second press within ATU_CLEAR_ARM_MS
 * clears.
 */
void ATUMenuClearAntenna(void){
    if (ATUMenuClearIsArmed()){
        atuClearArmed = false;
        ATUMemoryClearAntenna(ATUCurrentAntenna());
        return;
    }
    atuClearArmed = true;
    atuClearArmed_ms = (uint32_t)millis();
    // Selecting a function item has just gone home; come back to this item
    UISm_dispatch_event(&uiSM, UISm_EventId_MENU);
    UISm_dispatch_event(&uiSM, UISm_EventId_SELECT);
    redrawMenu = true;
}

/**
 * Menu callback: retune, as front-panel button 16. The home screen shows progress.
 */
void ATUMenuTune(void){
    ATURetune();
}

/**
 * Menu callback: switch this antenna between the coax and the balun output.
 */
void ATUMenuToggleOutput(void){
    int32_t ant = ATUCurrentAntenna();
    ATUSetBalunOut(ant, !ATUAntennaBalun(ant));
}

VariableParameter atuTunePower = {
    .variable = &ED.ATU_TunePower_W,
    .type = TYPE_F32,
#ifdef USE_ANALOG_SWR
    .limits = {.f32 = {.min = ATU_DIODE_MIN_TUNE_POWER_W, .max = 10.0f, .step = 0.5f}}
#else
    .limits = {.f32 = {.min = 0.5f, .max = 10.0f, .step = 0.5f}}
#endif
};

struct SecondaryMenuOption ATUOptions[ATU_MENU_ITEMS] = {
    atuEnableLabel, functionOption, NULL, (void *)ATUMenuToggleEnable, NULL,
    "Tuning status table", functionOption, NULL, (void *)ATUMenuShowTable, NULL,
    atuClearLabel, functionOption, NULL, (void *)ATUMenuClearAntenna, NULL,
    "Tune", functionOption, NULL, (void *)ATUMenuTune, NULL,
    "Tune power (W)", variableOption, &atuTunePower, NULL, NULL,
    atuOutputLabel, functionOption, NULL, (void *)ATUMenuToggleOutput, NULL,
};
#endif // ATU_PRESENT

// Primary menu structure. NUM_PRIMARY_MENUS (MainBoard_Display.h) must match.
// Keep the order: tests rely on RF Options at 0 and Calibration at 6.
struct PrimaryMenuOption primaryMenu[] = {
    "RF Options", RFSet, sizeof(RFSet)/sizeof(RFSet[0]),
    "CW Options", CWOptions, sizeof(CWOptions)/sizeof(CWOptions[0]),
    "Microphone", MicOptions, sizeof(MicOptions)/sizeof(MicOptions[0]),
    "Audio Options", AudioOptions, sizeof(AudioOptions)/sizeof(AudioOptions[0]),
    "Display", DisplayOptions, sizeof(DisplayOptions)/sizeof(DisplayOptions[0]),
    "EEPROM", EEPROMOptions, sizeof(EEPROMOptions)/sizeof(EEPROMOptions[0]),
    "Calibration", CalOptions, sizeof(CalOptions)/sizeof(CalOptions[0]),
    "Diagnostics", DiagnosticOptions, sizeof(DiagnosticOptions)/sizeof(DiagnosticOptions[0]),
    "Sample Rate", SampleRateOptions, sizeof(SampleRateOptions)/sizeof(SampleRateOptions[0]),
#ifdef ATU_PRESENT
    "ATU", ATUOptions, sizeof(ATUOptions)/sizeof(ATUOptions[0]),
#endif
};

/**
 * Update menu variable pointers to reference current band-specific values.
 */
void UpdateArrayVariables(void){
    ssbPower.variable = &ED.powerOutSSB[ED.currentBand[ED.activeVFO]];
    cwPower.variable = &ED.powerOutCW[ED.currentBand[ED.activeVFO]];
    rxAtten.variable = &ED.RAtten[ED.currentBand[ED.activeVFO]];
    txAttenCW.variable = &ED.XAttenCW[ED.currentBand[ED.activeVFO]];
    //txAttenSSB.variable = &ED.XAttenSSB[ED.currentBand[ED.activeVFO]];
    antenna.variable = &ED.antennaSelection[ED.currentBand[ED.activeVFO]];
    spectrumfloor.variable = &ED.spectrumNoiseFloor[ED.currentBand[ED.activeVFO]];
    rflevelcal.variable = &ED.dbm_calibration[ED.currentBand[ED.activeVFO]];
    CESSBMenuRefreshLabel();
    TXSourceMenuRefreshLabel();
#ifdef ATU_PRESENT
    ATUMenuRefreshLabels();
#endif
}

///////////////////////////////////////////////////////////////////////////////
// MENU NAVIGATION FUNCTIONS
///////////////////////////////////////////////////////////////////////////////

// State tracking for menu navigation
size_t primaryMenuIndex = 0;     // Current primary (category) menu selection
size_t secondaryMenuIndex = 0;   // Current secondary (option) menu selection
bool redrawMenu = true;          // Flag to trigger menu redraw

/**
 * Advance to the next primary menu category (with wrap-around).
 */
void IncrementPrimaryMenu(void){
#ifdef ATU_PRESENT
    ATUMenuDisarm();
#endif
    primaryMenuIndex++;
    if (primaryMenuIndex >= sizeof(primaryMenu)/sizeof(primaryMenu[0]))
        primaryMenuIndex = 0;
    secondaryMenuIndex = 0;
    redrawMenu = true;
}

/**
 * Move to the previous primary menu category (with wrap-around).
 */
void DecrementPrimaryMenu(void){
#ifdef ATU_PRESENT
    ATUMenuDisarm();
#endif
    if (primaryMenuIndex == 0)
        primaryMenuIndex = sizeof(primaryMenu)/sizeof(primaryMenu[0]) - 1;
    else
        primaryMenuIndex--;
    secondaryMenuIndex = 0;
    redrawMenu = true;
}

/**
 * Advance to the next secondary menu option within current category (with wrap-around).
 */
void IncrementSecondaryMenu(void){
#ifdef ATU_PRESENT
    ATUMenuDisarm();
#endif
    secondaryMenuIndex++;
    if (secondaryMenuIndex >= primaryMenu[primaryMenuIndex].length)
        secondaryMenuIndex = 0;
    redrawMenu = true;
}

/**
 * Move to the previous secondary menu option within current category (with wrap-around).
 */
void DecrementSecondaryMenu(void){
#ifdef ATU_PRESENT
    ATUMenuDisarm();
#endif
    if (secondaryMenuIndex == 0)
        secondaryMenuIndex = primaryMenu[primaryMenuIndex].length - 1;
    else
        secondaryMenuIndex--;
    redrawMenu = true;
}

/**
 * Increment the value of the currently selected menu parameter.
 */
void IncrementValue(void){
    IncrementVariable(primaryMenu[primaryMenuIndex].secondary[secondaryMenuIndex].varPam);
    redrawParameter = true;
    void (*funcPtr)(void) = (void (*)(void))primaryMenu[primaryMenuIndex].secondary[secondaryMenuIndex].postUpdateFunc;
    if (funcPtr != NULL) {
        funcPtr();
    }
}

/**
 * Decrement the value of the currently selected menu parameter.
 */
void DecrementValue(void){
    DecrementVariable(primaryMenu[primaryMenuIndex].secondary[secondaryMenuIndex].varPam);
    redrawParameter = true;
    void (*funcPtr)(void) = (void (*)(void))primaryMenu[primaryMenuIndex].secondary[secondaryMenuIndex].postUpdateFunc;
    if (funcPtr != NULL) {
        funcPtr();
    }
}

///////////////////////////////////////////////////////////////////////////////
// MENU RENDERING FUNCTIONS
///////////////////////////////////////////////////////////////////////////////

/**
 * Render the primary (category) menu labels on the display.
 *
 * @param foreground If true, renders in normal foreground mode with current
 *                   selection highlighted in green. If false, renders in
 *                   background mode with muted colors.
 *
 * Displays all primary menu category names in a vertical list with the
 * currently selected category highlighted. Also displays the git commit
 * hash at the bottom of the menu.
 */
void PrintMainMenuOptions(bool foreground){
    int16_t x = 10;
    int16_t y = 20;
    int16_t delta = 27;

    if (foreground)
        tft.setTextColor(RA8875_WHITE);
    else
        tft.setTextColor(DARKGREY, RA8875_BLACK);
    tft.setFontDefault();
    tft.setFontScale(1);

    for (size_t k=0; k<sizeof(primaryMenu)/sizeof(primaryMenu[0]); k++){
        if (k == primaryMenuIndex){
            if (foreground)
                tft.setTextColor(RA8875_GREEN);
            else
                tft.setTextColor(RA8875_WHITE);
        }
        tft.setCursor(x,y);
        tft.print(primaryMenu[k].label);
        if (k == primaryMenuIndex){
            if (foreground)
                tft.setTextColor(RA8875_WHITE);
            else
                tft.setTextColor(DARKGREY, RA8875_BLACK);
        }
        y += delta;
    }
    // Show the git commit
    tft.setFontScale(0);
    String msg = String("Git: ") + GIT_COMMIT_HASH;
    tft.setCursor(x, 460 - delta);
    tft.setTextColor(RA8875_WHITE);
    tft.print(msg);
}

/**
 * Render the secondary (option) menu labels for the current category.
 *
 * @param foreground If true, renders in normal foreground mode with current
 *                   selection highlighted in green. If false, renders in
 *                   background mode with muted colors.
 *
 * Displays all secondary menu option names for the currently selected
 * primary category in a vertical list with the currently selected
 * option highlighted.
 */
void PrintSecondaryMenuOptions(bool foreground){
    int16_t x = 300;
    int16_t y = 20;
    int16_t delta = 27;

    if (foreground)
        tft.setTextColor(RA8875_WHITE);
    else
        tft.setTextColor(DARKGREY, RA8875_BLACK);
    tft.setFontDefault();
    tft.setFontScale(1);

    for (size_t m=0; m<primaryMenu[primaryMenuIndex].length; m++){
        if (m == secondaryMenuIndex){
            if (foreground)
                tft.setTextColor(RA8875_GREEN);
            else
               tft.setTextColor(DARKGREY, RA8875_BLACK);
        }
        tft.setCursor(x,y);
        tft.print(primaryMenu[primaryMenuIndex].secondary[m].label);
        if (m == secondaryMenuIndex){
            if (foreground)
                tft.setTextColor(RA8875_WHITE);
            else
                tft.setTextColor(DARKGREY, RA8875_BLACK);
        }
        y += delta;
    }
}

// State tracking for array variable updates (shared with MainBoard_DisplayHome.cpp)
uint8_t oavfo = 7;   // Previous active VFO value
int32_t oband = -1;  // Previous band value

/**
 * Draw the main menu display (MAIN_MENU state).
 *
 * This function renders the primary menu categories with the secondary menu
 * options visible but dimmed. It handles:
 * - Initial screen clearing when entering the menu state
 * - Band/VFO change detection to update band-specific variable pointers
 * - Drawing the yellow border around the menu area
 * - Rendering primary menu in foreground and secondary menu in background
 *
 * The function only executes when in the MAIN_MENU UI state and only redraws
 * when the redrawMenu flag is set.
 */
void DrawMainMenu(void){
    if (!(uiSM.state_id == UISm_StateId_MAIN_MENU)) return;
    if (uiSM.vars.clearScreen){
        tft.writeTo(L2);
        tft.fillRect(1, 5, 650, 460, RA8875_BLACK);
        tft.writeTo(L1);

        uiSM.vars.clearScreen = false;
        redrawMenu = true;
    }
    if (!redrawMenu)
        return;
    redrawMenu = false;
    CESSBMenuRefreshLabel();
    TXSourceMenuRefreshLabel();
#ifdef ATU_PRESENT
    ATUMenuRefreshLabels();
#endif
    tft.fillRect(1, 5, 650, 460, RA8875_BLACK);
    tft.drawRect(1, 5, 650, 460, RA8875_YELLOW);

    if ((oavfo != ED.activeVFO) || (oband != ED.currentBand[ED.activeVFO])){
        oavfo = ED.activeVFO;
        oband = ED.currentBand[ED.activeVFO];
        UpdateArrayVariables();
    }

    PrintMainMenuOptions(true);
    PrintSecondaryMenuOptions(false);

}

/**
 * Draw the secondary menu display (SECONDARY_MENU state).
 *
 * This function renders the secondary menu options with the primary menu
 * categories visible but dimmed. It handles:
 * - Initial screen clearing when entering the secondary menu state
 * - Drawing the yellow border around the menu area
 * - Rendering primary menu in background and secondary menu in foreground
 *
 * The function only executes when in the SECONDARY_MENU UI state and only
 * redraws when the redrawMenu flag is set.
 */
void DrawSecondaryMenu(void){
    if (!(uiSM.state_id == UISm_StateId_SECONDARY_MENU)) return;
    if (uiSM.vars.clearScreen){
        uiSM.vars.clearScreen = false;
        redrawMenu = true;
    }

    if (!redrawMenu)
        return;
    redrawMenu = false;
    CESSBMenuRefreshLabel();
    TXSourceMenuRefreshLabel();
#ifdef ATU_PRESENT
    ATUMenuRefreshLabels();
#endif

    tft.fillRect(1,  5, 650, 460, RA8875_BLACK);
    tft.drawRect(1,  5, 650, 460, RA8875_YELLOW);

    PrintMainMenuOptions(false);
    PrintSecondaryMenuOptions(true);
}
