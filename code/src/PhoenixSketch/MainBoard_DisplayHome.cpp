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
 * @file MainBoard_DisplayHome.cpp
 * @brief Home screen, splash screen, and parameter update display rendering
 *
 * This module contains all display pane rendering functions for the main
 * operating screen (HOME), startup splash screen, and parameter update overlay.
 *
 * Functions in this file follow a strict read-only pattern:
 * - Read the state of the radio from global variables
 * - Draw on the display based on that state
 * - DO NOT modify any external state variables
 *
 * @see MainBoard_Display.cpp for core display infrastructure
 * @see MainBoard_DisplayMenus.cpp for menu system
 */

#include "SDT.h"
#include "LPFBoard.h"
#include "MainBoard_Display.h"
#include <RA8875.h>
#include <TimeLib.h>
#include "FreeSansBold24pt7b.h"
#include "FreeSansBold18pt7b.h"

// External references to objects and variables defined in MainBoard_Display.cpp
extern RA8875 tft;
#define SPECTRUM_REFRESH_MS 50

// Shared display state variables
bool redrawParameter = true;

void FormatFrequency(long freq, char *freqBuffer);
void UpdateSetting(uint16_t charWidth, uint16_t charHeight, uint16_t xoffset,
                   char *labelText, uint8_t NLabelChars,
                   char *valueText, uint8_t NValueChars,
                   uint16_t yoffset, bool redrawFunction, bool redrawValue);

///////////////////////////////////////////////////////////////////////////////
// PANE DEFINITIONS (HOME SCREEN SPECIFIC)
///////////////////////////////////////////////////////////////////////////////

static const int8_t NUMBER_OF_PANES = 13;

// Forward declarations for pane drawing functions (implemented below in this file)
static void DrawVFOPanes(void);
static void DrawFreqBandModPane(void);
static void DrawSpectrumPane(void);
static void DrawStateOfHealthPane(void);
static void DrawTimePane(void);
static void DrawSWRPane(void);
static void DrawTXRXStatusPane(void);
static void DrawSMeterPane(void);
static void DrawAudioSpectrumPane(void);
static void DrawSettingsPane(void);
static void DrawNameBadgePane(void);
static void DrawSAMOffsetPane(void);

// Pane instances
static Pane PaneVFOA =        {5,5,280,50,DrawVFOPanes,1};
static Pane PaneVFOB =        {300,5,220,40,DrawVFOPanes,1};
static Pane PaneFreqBandMod = {5,60,310,30,DrawFreqBandModPane,1};
Pane PaneSpectrum =    {5,95,520,345,DrawSpectrumPane,1}; // this one is updated by menus
static Pane PaneStateOfHealth={5,445,260,30,DrawStateOfHealthPane,1};
static Pane PaneTime =        {270,445,260,30,DrawTimePane,1};
static Pane PaneSWR =         {535,15,170,40,DrawSWRPane,1}; // ends at 705, before TX/RX
static Pane PaneTXRXStatus =  {710,20,60,30,DrawTXRXStatusPane,1};
static Pane PaneSMeter =      {515,60,260,50,DrawSMeterPane,1};
// 5 px right of the other right-hand panes (ends at 799, the screen edge) to leave room
// for the spectrum's level scale labels between the two
static Pane PaneAudioSpectrum={540,115,260,150,DrawAudioSpectrumPane,1};
static Pane PaneSettings =    {535,270,260,170,DrawSettingsPane,1};
static Pane PaneNameBadge =   {535,445,260,30,DrawNameBadgePane,1};
static Pane PaneSAMOffset =   {320,60,180,30,DrawSAMOffsetPane,1};

// Array of all panes for iteration
static Pane* WindowPanes[NUMBER_OF_PANES] = {&PaneVFOA,&PaneVFOB,&PaneFreqBandMod,
                                    &PaneSpectrum,&PaneStateOfHealth,
                                    &PaneTime,&PaneSWR,&PaneTXRXStatus,
                                    &PaneSMeter,&PaneAudioSpectrum,&PaneSettings,
                                    &PaneNameBadge, &PaneSAMOffset};

///////////////////////////////////////////////////////////////////////////////
// DISPLAY SCALE AND COLOR STRUCTURES (HOME SCREEN SPECIFIC)
///////////////////////////////////////////////////////////////////////////////
// dbText, dBScale, pixelsPerDB
struct dispSc displayScale[] = {
    { "20 dB/", 10.0, 2},
    { "10 dB/", 20.0, 4},
    { "5 dB/",  40.0, 8},
    { "2 dB/", 100.0, 20},
    { "1 dB/", 200.0, 40}
};

// The transmit spectrum's vertical scale: 15 dB/div (one division is 20 px, so 20*10/15
// pixels per 10 dB). Fixed, and independent of the receive setting (ED.spectrumScale),
// so the transmitted signal's peaks and its opposite sideband / splatter fit on screen
// together. Kept out of displayScale[]: the receive menu steps through that table and
// the saved setting is an index into it.
const struct dispSc txDisplayScale = { "15 dB/", 20.0f*10.0f/15.0f, 1 };

const uint16_t gradient[] = {
  0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9,
  0x10, 0x1F, 0x11F, 0x19F, 0x23F, 0x2BF, 0x33F, 0x3BF, 0x43F, 0x4BF,
  0x53F, 0x5BF, 0x63F, 0x6BF, 0x73F, 0x7FE, 0x7FA, 0x7F5, 0x7F0, 0x7EB,
  0x7E6, 0x7E2, 0x17E0, 0x3FE0, 0x67E0, 0x8FE0, 0xB7E0, 0xD7E0, 0xFFE0, 0xFFC0,
  0xFF80, 0xFF20, 0xFEE0, 0xFE80, 0xFE40, 0xFDE0, 0xFDA0, 0xFD40, 0xFD00, 0xFCA0,
  0xFC60, 0xFC00, 0xFBC0, 0xFB60, 0xFB20, 0xFAC0, 0xFA80, 0xFA20, 0xF9E0, 0xF980,
  0xF940, 0xF8E0, 0xF8A0, 0xF840, 0xF800, 0xF802, 0xF804, 0xF806, 0xF808, 0xF80A,
  0xF80C, 0xF80E, 0xF810, 0xF812, 0xF814, 0xF816, 0xF818, 0xF81A, 0xF81C, 0xF81E,
  0xF81E, 0xF81E, 0xF81E, 0xF83E, 0xF83E, 0xF83E, 0xF83E, 0xF85E, 0xF85E, 0xF85E,
  0xF85E, 0xF87E, 0xF87E, 0xF83E, 0xF83E, 0xF83E, 0xF83E, 0xF85E, 0xF85E, 0xF85E,
  0xF85E, 0xF87E, 0xF87E, 0xF87E, 0xF87E, 0xF87E, 0xF87E, 0xF87E, 0xF87E, 0xF87E,
  0xF87E, 0xF87E, 0xF87E, 0xF87E, 0xF88F, 0xF88F, 0xF88F
};


///////////////////////////////////////////////////////////////////////////////
// FREQUENCY HELPER FUNCTIONS (HOME SCREEN SPECIFIC)
///////////////////////////////////////////////////////////////////////////////

/**
 * True while the spectrum pane shows the transmit spectrum: a dual-VFO radio in SSB
 * or DIGITAL transmit. TransmitReceiveProcessing() then computes the PSD centred on
 * the transmit carrier at the fixed zoom RXTXZoom, not at ED.spectrum_zoom around the
 * receive center, so the frequency scale has to follow it.
 */
bool ShowingTransmitSpectrum(void){
    return IsSSBTransmit() && HasDualVFOs();
}

/**
 * Get the zoom the spectrum currently on screen was computed at.
 */
uint32_t GetDisplayZoom(void){
    return ShowingTransmitSpectrum() ? RXTXZoom : ED.spectrum_zoom;
}

/**
 * Get the vertical scale (dB/div) the spectrum is currently drawn with.
 */
const struct dispSc *GetSpectrumScale(void){
    return ShowingTransmitSpectrum() ? &txDisplayScale : &displayScale[ED.spectrumScale];
}

/**
 * Get the center frequency for the spectrum display.
 */
int64_t GetCenterFreq_Hz(){
    if (ShowingTransmitSpectrum())
        return GetTXRXFreq(ED.activeVFO); // the transmit carrier sits at the center bin
    if (ED.spectrum_zoom == 0)
        return ED.centerFreq_Hz[ED.activeVFO];
    else
        return ED.centerFreq_Hz[ED.activeVFO] - SR[SampleRate].rate/4;
}

/**
 * Get the lower edge frequency of the spectrum display.
 */
int64_t GetLowerFreq_Hz(){
    return GetCenterFreq_Hz()-SR[SampleRate].rate/(2*(1<<GetDisplayZoom()));
}

/**
 * Get the upper edge frequency of the spectrum display.
 */
int64_t GetUpperFreq_Hz(){
    return GetCenterFreq_Hz()+SR[SampleRate].rate/(2*(1<<GetDisplayZoom()));
}


///////////////////////////////////////////////////////////////////////////////
// HELPER FUNCTIONS (HOME SCREEN SPECIFIC)
///////////////////////////////////////////////////////////////////////////////

/**
 * Format a frequency value as a human-readable string with thousands separators.
 */
void FormatFrequency(long freq, char *freqBuffer) {
    if (freq >= 1000000) {
        sprintf(freqBuffer, "%3ld.%03ld.%03ld", freq / (long)1000000, (freq % (long)1000000) / (long)1000, freq % (long)1000);
    } else {
        sprintf(freqBuffer, "    %03ld.%03ld", freq % (long)1000000 / (long)1000, freq % (long)1000);
    }
}

/**
 * Update a single setting display line in the settings pane.
 */
void UpdateSetting(uint16_t charWidth, uint16_t charHeight, uint16_t xoffset,
                   char *labelText, uint8_t NLabelChars,
                   char *valueText, uint8_t NValueChars,
                   uint16_t yoffset, bool redrawFunction, bool redrawValue){
    int16_t x = PaneSettings.x0 + xoffset - NLabelChars*charWidth;
    int16_t y = PaneSettings.y0 + yoffset;
    Rectangle box;
    if (redrawFunction){
        CalculateTextCorners(x,y,&box,NLabelChars,charWidth,charHeight);
        BlankBox(&box);
        tft.setCursor(x, y);
        tft.setTextColor(RA8875_WHITE);
        tft.print(labelText);
    }

    if (redrawValue){
        x = PaneSettings.x0 + xoffset + 1*charWidth;
        CalculateTextCorners(x,y,&box,NValueChars,charWidth,charHeight);
        BlankBox(&box);
        tft.setCursor(x, y);
        tft.setTextColor(RA8875_GREEN);
        tft.print(valueText);
    }
}

///////////////////////////////////////////////////////////////////////////////
// PANE-SPECIFIC HELPER FUNCTIONS
///////////////////////////////////////////////////////////////////////////////

/**
 * Convert a frequency in Hz to spectrum bin number
 */
FASTRUN int16_t FreqToBin(int64_t freq_Hz){
    int16_t val = SPECTRUM_RES*((float32_t)(freq_Hz - GetLowerFreq_Hz()) / (float32_t)(SR[SampleRate].rate/(1<<GetDisplayZoom())));
    if (val < 0) val = 0;
    if (val > SPECTRUM_RES) val = SPECTRUM_RES;
    return val;
}

///////////////////////////////////////////////////////////////////////////////
// VFO PANES
///////////////////////////////////////////////////////////////////////////////

// State tracking for VFO display updates
static int64_t TxRxFreq_old = 0;
static uint8_t activeVFO_old = 10;

/**
 * Render both VFO A and VFO B frequency displays.
 */
void DrawVFOPanes(void) {
    int64_t TxRxFreq = GetTXRXFreq_cHz()/100;
    if ((TxRxFreq == TxRxFreq_old) && (ED.activeVFO == activeVFO_old) &&
        (!PaneVFOA.stale) && (!PaneVFOB.stale))
        return;
    if ((ED.activeVFO != activeVFO_old) || (PaneSettings.stale)){
        PaneVFOA.stale = 1;
        PaneVFOB.stale = 1;
    } else {
        if (ED.activeVFO == 0){
            PaneVFOA.stale = 1;
            PaneVFOB.stale = 0;
        } else {
            PaneVFOA.stale = 0;
            PaneVFOB.stale = 1;
        }
    }
    TxRxFreq_old = TxRxFreq;
    activeVFO_old = ED.activeVFO;

    int16_t pixelOffset;
    char freqBuffer[15];

    if (PaneVFOA.stale){
        tft.fillRect(PaneVFOA.x0, PaneVFOA.y0, PaneVFOA.width, PaneVFOA.height, RA8875_BLACK);

        TxRxFreq = GetTXRXFreq(0);
        if (TxRxFreq < bands[ED.currentBand[0]].fBandLow_Hz ||
            TxRxFreq > bands[ED.currentBand[0]].fBandHigh_Hz) {
            tft.setTextColor(RA8875_RED);
        } else {
            tft.setTextColor(RA8875_GREEN);
        }
        if (ED.activeVFO == 1)
            tft.setTextColor(RA8875_LIGHT_GREY);
        pixelOffset = 0;
        if (TxRxFreq < 10000000L)
            pixelOffset = 13;

        tft.setFont(&FreeSansBold24pt7b);
        tft.setCursor(PaneVFOA.x0+pixelOffset, PaneVFOA.y0+10);
        FormatFrequency(TxRxFreq, freqBuffer);
        tft.print(freqBuffer);
        PaneVFOA.stale = false;
    }

    if (PaneVFOB.stale){
        tft.fillRect(PaneVFOB.x0, PaneVFOB.y0, PaneVFOB.width, PaneVFOB.height, RA8875_BLACK);

        TxRxFreq = GetTXRXFreq(1);
        if (TxRxFreq < bands[ED.currentBand[1]].fBandLow_Hz ||
            TxRxFreq > bands[ED.currentBand[1]].fBandHigh_Hz) {
            tft.setTextColor(RA8875_RED);
        } else {
            tft.setTextColor(RA8875_GREEN);
        }
        if (ED.activeVFO == 0)
            tft.setTextColor(RA8875_LIGHT_GREY);

        pixelOffset = 0;
        if (TxRxFreq < 10000000L)
            pixelOffset = 8;

        tft.setFont(&FreeSansBold18pt7b);
        tft.setCursor(PaneVFOB.x0+pixelOffset, PaneVFOB.y0+10);
        FormatFrequency(TxRxFreq, freqBuffer);
        tft.print(freqBuffer);
        PaneVFOB.stale = false;
    }

    // The font source is sticky in the RA8875 library: setFontScale() does not clear a
    // GFX font, only setFontDefault() does. These are the only panes that install one, so
    // put the shared font state back before any other pane draws, otherwise those panes
    // render their text in FreeSansBold and overflow their boxes.
    tft.setFontDefault();
}

///////////////////////////////////////////////////////////////////////////////
// FREQUENCY/BAND/MODE PANE
///////////////////////////////////////////////////////////////////////////////

// State tracking for frequency/band/mode display
static int64_t oldCenterFreq = 0;
static int32_t oldBand = -1;
static ModeSm_StateId oldState = ModeSm_StateId_ROOT;
static ModulationType oldModulation = DCF77;

/**
 * Render the frequency, band name, and modulation mode pane.
 */
void DrawFreqBandModPane(void) {
    if ((oldCenterFreq != ED.centerFreq_Hz[ED.activeVFO]) ||
        (oldBand != ED.currentBand[ED.activeVFO]) ||
        (oldState != modeSM.state_id) ||
        (oldModulation != ED.modulation[ED.activeVFO])){
        PaneFreqBandMod.stale = true;
    }
    if (!PaneFreqBandMod.stale) return;

    oldCenterFreq = ED.centerFreq_Hz[ED.activeVFO];
    oldBand = ED.currentBand[ED.activeVFO];
    oldState = modeSM.state_id;
    oldModulation = ED.modulation[ED.activeVFO];

    tft.setFontDefault();
    tft.fillRect(PaneFreqBandMod.x0, PaneFreqBandMod.y0, PaneFreqBandMod.width, PaneFreqBandMod.height, RA8875_BLACK);

    tft.setFontScale((enum RA8875tsize)0);
    tft.setTextColor(RA8875_CYAN);
    tft.setCursor(PaneFreqBandMod.x0,PaneFreqBandMod.y0);
    tft.print("LO Freq:");
    tft.setTextColor(RA8875_LIGHT_ORANGE);
    tft.print(ED.centerFreq_Hz[ED.activeVFO]);

    tft.setTextColor(RA8875_CYAN);
    tft.setCursor(PaneFreqBandMod.x0+PaneFreqBandMod.width/2+20, PaneFreqBandMod.y0);
    tft.print(bands[ED.currentBand[ED.activeVFO]].name);

    tft.setTextColor(RA8875_GREEN);
    tft.setCursor(PaneFreqBandMod.x0+3*PaneFreqBandMod.width/4, PaneFreqBandMod.y0);

    switch (modeSM.state_id){
        case ModeSm_StateId_SSB_RECEIVE:
        case ModeSm_StateId_SSB_TRANSMIT:
            tft.print("SSB ");
            break;
        case ModeSm_StateId_DIGITAL_RECEIVE:
        case ModeSm_StateId_DIGITAL_TRANSMIT:
            tft.print("DATA");
            break;
        default:
            tft.print("CW ");
            break;
    }

    tft.setTextColor(RA8875_CYAN);
    switch (ED.modulation[ED.activeVFO]) {
        case LSB:
            tft.print("(LSB)");
            break;
        case USB:
            tft.print("(USB)");
            break;
        case AM:
            tft.print("(AM)");
            break;
        case SAM:
            tft.print("(SAM)");
            break;
        case IQ:
            tft.print("(IQ)");
            break;
        case DCF77:
            tft.print("(DCF77)");
            break;
    }

    PaneFreqBandMod.stale = false;
}

static float32_t ooff = 0.0;

void DrawSAMOffsetPane(void){
    if (ED.modulation[ED.activeVFO] != SAM){
        tft.fillRect(PaneSAMOffset.x0, PaneSAMOffset.y0, PaneSAMOffset.width, PaneSAMOffset.height, RA8875_BLACK);
        return;
    }
    float32_t SAMoff = GetSAMCarrierOffset();
    if (ooff != SAMoff){
        PaneSAMOffset.stale = true;
    }
    if (!PaneSAMOffset.stale) return;

    ooff = SAMoff;

    tft.setFontDefault();
    tft.fillRect(PaneSAMOffset.x0, PaneSAMOffset.y0, PaneSAMOffset.width, PaneSAMOffset.height, RA8875_BLACK);

    tft.setFontScale((enum RA8875tsize)0);
    tft.setTextColor(RA8875_WHITE);
    tft.setCursor(PaneSAMOffset.x0,PaneSAMOffset.y0);
    tft.print("Err: ");
    tft.setTextColor(RA8875_LIGHT_ORANGE);
    char buff[10];
    sprintf(buff,"%2.1f",SAMoff);
    tft.print(SAMoff);

    PaneSAMOffset.stale = false;
}

///////////////////////////////////////////////////////////////////////////////
// SPECTRUM PANE FUNCTIONS
///////////////////////////////////////////////////////////////////////////////

// Spectrum display geometry constants
const uint16_t MAX_WATERFALL_WIDTH = SPECTRUM_RES;
const uint16_t SPECTRUM_LEFT_X = PaneSpectrum.x0;
const uint16_t SPECTRUM_TOP_Y  = PaneSpectrum.y0;
const uint16_t SPECTRUM_HEIGHT = 150;
const uint16_t WATERFALL_LEFT_X = SPECTRUM_LEFT_X;
const uint16_t WATERFALL_TOP_Y = (SPECTRUM_TOP_Y + SPECTRUM_HEIGHT + 5);
const uint16_t FIRST_WATERFALL_LINE = (WATERFALL_TOP_Y + 20);
const uint16_t MAX_WATERFALL_ROWS = 170;

// Spectrum display rendering parameters
float xExpand = 1.4;
uint16_t spectrum_x = 10;
uint16_t FILTER_PARAMETERS_X = PaneSpectrum.x0 + PaneSpectrum.width / 3;
uint16_t FILTER_PARAMETERS_Y = PaneSpectrum.y0+1;
#define FILTER_WIN 0x10
// Spectrum grid: a dim grey. The display runs at 8 bits per pixel (RGB332); this maps
// to (2,2,1) of (7,7,3) whether the 565 value is rounded or truncated down to it.
#define SPECTRUM_GRID_COLOR 0x4A4A
// Room for the frequency ticks: about 8 divisions, at most 13 ticks across the span
#define MAX_FREQUENCY_TICKS 16

// Spectrum data buffers
uint16_t pixelold[MAX_WATERFALL_WIDTH];
uint16_t waterfall[MAX_WATERFALL_WIDTH];
#define NCHUNKS 6

// S-meter constants (used by DisplaydbM function within spectrum rendering)
#define SMETER_X PaneSMeter.x0+20
#define SMETER_Y PaneSMeter.y0+24
#define SMETER_BAR_LENGTH 180
#define SMETER_BAR_HEIGHT 18
uint16_t pixels_per_s = 12;

// Audio spectrum constants (used by ShowSpectrum function)
#define AUDIO_SPECTRUM_BOTTOM (PaneAudioSpectrum.y0+PaneAudioSpectrum.height-30)
#define CLIP_AUDIO_PEAK 115

/**
 * Compute the effective audio passband edges (Hz, relative to the carrier) for
 * the *current* modulation.
 *
 * The stored FLoCut_Hz/FHiCut_Hz follow the sign convention of the band's
 * default mode (bands[].mode), which is not necessarily the current
 * ED.modulation: the front-panel DEMODULATION toggle changes ED.modulation
 * without converting the stored cuts. InitFilterMask() applies this same
 * normalization so the audio passband ends up on the correct sideband - display
 * code that positions filter markers must do it too, otherwise (for example) a
 * USB-over-an-LSB-band bar draws on the LSB side, or an AM-over-an-SSB-band
 * marker lands on the wrong edge.
 */
static void EffectivePassbandEdges_Hz(int32_t *low_Hz, int32_t *high_Hz){
    int32_t loCut = bands[ED.currentBand[ED.activeVFO]].FLoCut_Hz;
    int32_t hiCut = bands[ED.currentBand[ED.activeVFO]].FHiCut_Hz;
    if (ED.modulation[ED.activeVFO] == bands[ED.currentBand[ED.activeVFO]].mode){
        *low_Hz = loCut; *high_Hz = hiCut;
    } else if (ED.modulation[ED.activeVFO] == LSB || ED.modulation[ED.activeVFO] == USB){
        // Switched sideband from the band default: flip the cuts
        *low_Hz = -hiCut; *high_Hz = -loCut;
    } else { // AM / SAM: symmetric passband about the carrier
        int32_t edge = max(abs(hiCut), abs(loCut));
        *low_Hz = -edge; *high_Hz = edge;
    }
}

/**
 * Stamp the tuning bar (filter-bandwidth highlight + cyan center marker) at the
 * current tuned frequency onto whichever layer is currently selected for writing.
 * Does not clear or switch layers - the caller owns the surface.
 */
FASTRUN void StampTuningBar(void){
    float32_t pixel_per_khz = ((1 << GetDisplayZoom()) * SPECTRUM_RES * 1000.0 / SR[SampleRate].rate);
    int16_t vline = SPECTRUM_LEFT_X + FreqToBin(GetTXRXFreq(ED.activeVFO));

    int32_t low_Hz, high_Hz;
    EffectivePassbandEdges_Hz(&low_Hz, &high_Hz);

    float32_t scale = pixel_per_khz * 1.06 / 1000.0;
    int16_t xLeft  = vline + (int16_t)(low_Hz  * scale);
    int16_t xRight = vline + (int16_t)(high_Hz * scale);
    tft.fillRect(xLeft, SPECTRUM_TOP_Y + 20, xRight - xLeft, SPECTRUM_HEIGHT - 20, FILTER_WIN);
    tft.drawFastVLine(vline, SPECTRUM_TOP_Y + 20, SPECTRUM_HEIGHT-25, RA8875_CYAN);
}

/**
 * Draw Tuned Bandwidth on Spectrum Plot
 */
FASTRUN void DrawBandWidthIndicatorBar(void){
    tft.fillRect(0, SPECTRUM_TOP_Y + 20, MAX_WATERFALL_WIDTH+PaneSpectrum.x0, SPECTRUM_HEIGHT - 20, RA8875_BLACK);
    tft.writeTo(L2);
    StampTuningBar();
    DrawSpectrumGrid(); // over the bar, under the trace drawn after it
}

/**
 * Display filter bandwidth and dB scale information on the spectrum pane.
 */
void ShowBandwidth() {
    char buff[10];
    int centerLine = (MAX_WATERFALL_WIDTH + SPECTRUM_LEFT_X) / 2;
    int pos_left;
    float32_t pixel_per_khz;

    pixel_per_khz = 0.0055652173913043;
    pos_left = centerLine + ((int)(bands[ED.currentBand[ED.activeVFO]].FLoCut_Hz / 1000.0 * pixel_per_khz));
    if (pos_left < spectrum_x) {
        pos_left = spectrum_x;
    }

    tft.writeTo(L2);
    tft.setFontScale((enum RA8875tsize)0);
    tft.setTextColor(RA8875_WHITE);

    tft.setCursor(PaneSpectrum.x0+5, FILTER_PARAMETERS_Y);
    tft.fillRect(PaneSpectrum.x0+5,FILTER_PARAMETERS_Y,8*tft.getFontWidth(),tft.getFontHeight(),RA8875_BLACK);
    tft.print(GetSpectrumScale()->dbText);

    sprintf(buff,"%2.1fkHz",(float32_t)(bands[ED.currentBand[ED.activeVFO]].FLoCut_Hz / 1000.0f));
    tft.setCursor(FILTER_PARAMETERS_X, FILTER_PARAMETERS_Y);
    tft.fillRect(FILTER_PARAMETERS_X,FILTER_PARAMETERS_Y,8*tft.getFontWidth(),tft.getFontHeight(),RA8875_BLACK);
    tft.print(buff);

    tft.setTextColor(RA8875_LIGHT_GREY);
    sprintf(buff,"%2.1fkHz",(float32_t)(bands[ED.currentBand[ED.activeVFO]].FHiCut_Hz / 1000.0f));
    tft.setCursor(FILTER_PARAMETERS_X+80, FILTER_PARAMETERS_Y);
    tft.fillRect(FILTER_PARAMETERS_X+80,FILTER_PARAMETERS_Y,8*tft.getFontWidth(),tft.getFontHeight(),RA8875_BLACK);
    tft.print(buff);

}

/**
 * Frequencies of the spectrum's frequency-scale ticks, in kHz: multiples of a "nice"
 * step (1/2/5 x 10^n kHz) giving roughly 8 divisions, from the lower edge of the
 * display to the upper edge. Shared by the frequency labels and the grid so the
 * grid lines sit on the ticks.
 *
 * @param f_kHz Receives up to maxTicks tick frequencies
 * @param maxTicks Size of f_kHz
 * @param step_kHz If not NULL, receives the step between ticks
 * @return Number of ticks written to f_kHz
 */
uint8_t GetFrequencyTicks(double *f_kHz, uint8_t maxTicks, double *step_kHz){
    int64_t lower_Hz = GetLowerFreq_Hz();
    int64_t upper_Hz = GetUpperFreq_Hz();
    double span_kHz = (double)(upper_Hz - lower_Hz) / 1000.0;

    // Choose a "nice" label step (1/2/5 x 10^n kHz) giving roughly 8 divisions.
    double raw = span_kHz / 8.0;
    double mag = pow(10.0, floor(log10(raw)));
    double norm = raw / mag;
    double step = (norm < 1.5 ? 1.0 : (norm < 3.0 ? 2.0 : (norm < 7.0 ? 5.0 : 10.0))) * mag;
    if (step_kHz != NULL) *step_kHz = step;

    // First tick at or above the lower edge, snapped to the step.
    double first_kHz = ceil((double)lower_Hz / 1000.0 / step) * step;
    uint8_t n = 0;
    for (double f = first_kHz; f * 1000.0 <= (double)upper_Hz && n < maxTicks; f += step)
        f_kHz[n++] = f;
    return n;
}

/**
 * Draw frequency labels along the bottom of the spectrum display.
 */
void DrawFrequencyBarValue(void) {
    char txt[16];

    tft.setFontDefault();
    tft.setFontScale((enum RA8875tsize)0);
    // Clear the tick + label strip. The ticks extend 5 px above WATERFALL_TOP_Y
    // (up to the spectrum-pane bottom border), so the clear must start there too;
    // otherwise old ticks persist when they move (e.g. on a zoom change), since
    // FreqToBin-based ticks are not redrawn at the same pixels each time.
    tft.fillRect(0, WATERFALL_TOP_Y - 5, MAX_WATERFALL_WIDTH + PaneSpectrum.x0 + 10, tft.getFontHeight() + 5, RA8875_BLACK);
    // Restore the spectrum-pane bottom border that the clear above overlaps.
    tft.drawFastHLine(PaneSpectrum.x0 - 2, WATERFALL_TOP_Y - 5, MAX_WATERFALL_WIDTH + 5, RA8875_YELLOW);

    // Position every tick/label from its frequency via FreqToBin() - the same
    // mapping the spectrum trace uses - so ticks stay aligned with the trace at any
    // sample rate. (The previous version used a hand-tuned fixed pixel table and a
    // non-round label step, which drifted at sample rates other than 192 ksps.)
    int64_t center_Hz = GetCenterFreq_Hz();
    double ticks_kHz[MAX_FREQUENCY_TICKS];
    double step_kHz;
    uint8_t nticks = GetFrequencyTicks(ticks_kHz, MAX_FREQUENCY_TICKS, &step_kHz);

    int charW = tft.getFontWidth();
    for (uint8_t i = 0; i < nticks; i++) {
        double f_kHz = ticks_kHz[i];
        int64_t f_Hz = (int64_t)llround(f_kHz * 1000.0);
        int16_t px = SPECTRUM_LEFT_X + FreqToBin(f_Hz);

        if (step_kHz >= 1.0)
            snprintf(txt, sizeof(txt), "%ld", (long)llround(f_kHz));
        else
            snprintf(txt, sizeof(txt), "%.1f", f_kHz);

        // Highlight the tick nearest the center frequency in green.
        int64_t dCenter = (f_Hz > center_Hz) ? (f_Hz - center_Hz) : (center_Hz - f_Hz);
        tft.setTextColor(dCenter < (int64_t)(step_kHz * 500.0) ? RA8875_GREEN : RA8875_WHITE);

        // Yellow tick mark with the label centered underneath it.
        tft.drawFastVLine(px, WATERFALL_TOP_Y - 5, 7, RA8875_YELLOW);
        int16_t labelX = px - (int16_t)(strlen(txt) * charW) / 2;
        if (labelX < SPECTRUM_LEFT_X) labelX = SPECTRUM_LEFT_X;
        tft.setCursor(labelX, WATERFALL_TOP_Y);
        tft.print(txt);
    }
    tft.setTextColor(RA8875_WHITE);
}

// Vertical (level) scale on the right of the spectrum. One division is 20 px at every
// dB/div setting (dispSc.dBScale is pixels per 10 dB), and 0 is the bottom of the trace.
#define SPECTRUM_DIVISION_PX 20
#define SPECTRUM_LEVEL_ZERO_Y (SPECTRUM_TOP_Y + SPECTRUM_HEIGHT) // the trace's bottom row
#define LEVEL_TICK_LEN 3

/**
 * dB per division of the spectrum currently on screen (receive setting, or the fixed
 * transmit scale while transmitting).
 */
float32_t GetSpectrumDBPerDivision(void){
    return 10.0f * SPECTRUM_DIVISION_PX / GetSpectrumScale()->dBScale;
}

/**
 * Number of level ticks that fit in the trace area: one at the bottom (0 dB) and
 * one every division above it, up to the top of the trace area.
 */
uint8_t GetSpectrumLevelTickCount(void){
    return (SPECTRUM_LEVEL_ZERO_Y - (SPECTRUM_TOP_Y + 20)) / SPECTRUM_DIVISION_PX + 1;
}

/**
 * Draw the level scale on the right of the spectrum: a yellow tick out from the
 * frame at every division, labelled with its height in dB above the bottom of the
 * trace, label to the right of the tick. The bottom tick (0 dB) is left unlabelled. Follows the current
 * dB/div, so it is redrawn with the rest of the static overlay on a scale change
 * and on entering/leaving transmit. Draws on the currently selected layer.
 *
 * The labels fit in the strip between the spectrum frame and the audio spectrum
 * pane (two characters); a label too wide for it (100 and up, at 20 dB/div) is
 * left off and only its tick drawn.
 */
void DrawSpectrumLevelAxis(void){
    const int16_t axisX = PaneSpectrum.x0 - 2 + MAX_WATERFALL_WIDTH + 5; // first column right of the frame
    const int16_t lastX = PaneAudioSpectrum.x0 - 1;                     // last column before the audio pane
    const int16_t labelX = axisX + LEVEL_TICK_LEN + 1;

    tft.setFontDefault();
    tft.setFontScale((enum RA8875tsize)0);
    int16_t charW = tft.getFontWidth();
    int16_t charH = tft.getFontHeight();

    // Clear the old scale, over the height of the trace area. Above it is the S-meter
    // pane; below it the frequency label strip, which DrawFrequencyBarValue() owns.
    // The top label (tick 10 px below the top of the trace area) sits inside it.
    tft.fillRect(axisX, SPECTRUM_TOP_Y + 20, lastX - axisX + 1,
                 SPECTRUM_LEVEL_ZERO_Y - (SPECTRUM_TOP_Y + 20) + 1, RA8875_BLACK);

    float32_t dBPerDiv = GetSpectrumDBPerDivision();
    uint8_t nticks = GetSpectrumLevelTickCount();
    char txt[8];
    tft.setTextColor(RA8875_WHITE);
    for (uint8_t k = 0; k < nticks; k++){
        int16_t y = SPECTRUM_LEVEL_ZERO_Y - k*SPECTRUM_DIVISION_PX;
        tft.drawFastHLine(axisX, y, LEVEL_TICK_LEN, RA8875_YELLOW);
        if (k == 0)
            continue; // the bottom tick is 0 dB; it needs no label
        snprintf(txt, sizeof(txt), "%ld", (long)lroundf(k * dBPerDiv));
        if (labelX + (int16_t)strlen(txt)*charW - 1 > lastX)
            continue; // no room for this label
        // Centre the label on its tick, inside the trace area
        int16_t ty = y - charH/2;
        if (ty + charH > SPECTRUM_LEVEL_ZERO_Y) ty = SPECTRUM_LEVEL_ZERO_Y - charH;
        if (ty < SPECTRUM_TOP_Y + 20) ty = SPECTRUM_TOP_Y + 20;
        tft.setCursor(labelX, ty);
        tft.print(txt);
    }
}

/**
 * Draw the spectrum grid, if it is turned on (ED.spectrumGrid, Display menu): a dim
 * horizontal line across the trace area at each level tick above the bottom, and a
 * vertical line at each frequency tick. Draws on the currently selected layer.
 *
 * Called after the filter bar is stamped and before the trace is drawn, every sweep
 * (the sweep-start clear erases it), so the grid shows through the bar and the trace
 * draws over it.
 */
FASTRUN void DrawSpectrumGrid(void){
    if (!ED.spectrumGrid) return;
    const int16_t top = SPECTRUM_TOP_Y + 20; // top of the trace area

    uint8_t nlevels = GetSpectrumLevelTickCount();
    for (uint8_t k = 1; k < nlevels; k++) // k = 0 is the frame's bottom edge
        tft.drawFastHLine(SPECTRUM_LEFT_X, SPECTRUM_LEVEL_ZERO_Y - k*SPECTRUM_DIVISION_PX,
                          MAX_WATERFALL_WIDTH, SPECTRUM_GRID_COLOR);

    double ticks_kHz[MAX_FREQUENCY_TICKS];
    uint8_t nfreq = GetFrequencyTicks(ticks_kHz, MAX_FREQUENCY_TICKS, NULL);
    for (uint8_t i = 0; i < nfreq; i++){
        int16_t px = FreqToBin((int64_t)llround(ticks_kHz[i] * 1000.0));
        if (px <= 0 || px >= MAX_WATERFALL_WIDTH) continue; // on the frame
        tft.drawFastVLine(SPECTRUM_LEFT_X + px, top, SPECTRUM_LEVEL_ZERO_Y - top, SPECTRUM_GRID_COLOR);
    }
}

// State tracking for S-meter display
static float32_t audioMaxSquaredAve = 0;

/**
 * Calculate and display the S-meter reading with dBm value.
 */
void DisplaydbM() {
    char buff[10];
    int16_t smeterPad;
    float32_t dbm;

    tft.fillRect(SMETER_X + 1, SMETER_Y + 1, SMETER_BAR_LENGTH, SMETER_BAR_HEIGHT, RA8875_BLACK);
    //dbm = 10.0 * log10f_fast(audioMaxSquaredAve)
    //        + ED.RAtten[ED.currentBand[ED.activeVFO]]
    //        - ED.rfGainAllBands_dB
    //        + RECEIVE_POWER_OFFSET     // the notional scaling factor for the receive chain
    //        + RECEIVE_SMETER_PSD_DELTA // the level difference between the PSD and audio chains
    //        + ED.dbm_calibration[ED.currentBand[ED.activeVFO]]; // correction factor
    dbm = AudioToDBM(audioMaxSquaredAve);
    smeterPad = map(dbm, -73.0 - 9 * 6.0 /*S1*/, -73.0 /*S9*/, 0, 9 * pixels_per_s);
    smeterPad = max(0, smeterPad);
    smeterPad = min(SMETER_BAR_LENGTH, smeterPad);
    tft.fillRect(SMETER_X + 1, SMETER_Y + 2, smeterPad, SMETER_BAR_HEIGHT - 2, RA8875_RED);

    tft.setFontDefault();
    tft.setTextColor(RA8875_WHITE);
    tft.setFontScale((enum RA8875tsize)0);
    tft.fillRect(SMETER_X + 185, SMETER_Y, 80, tft.getFontHeight(), RA8875_BLACK);
    sprintf(buff,"%2.1fdBm",dbm);
    tft.setCursor(SMETER_X + 184, SMETER_Y);
    tft.print(buff);
}

// State tracking for spectrum line rendering
static int16_t x1 = 0;
static int16_t spectrumChunkIdx = 0;        // which chunk of NCHUNKS is being drawn this sweep
static uint16_t spectrumFrameCtr = 0;       // increments once per spectrum frame; drives the throttles
#define AUDIO_SPECTRUM_DECIMATE 2           // draw the audio spectrum / S-meter every Nth spectrum frame
#define WATERFALL_DECIMATE 2                // scroll the waterfall every Nth frame (phase-offset from audio)
static int16_t y_left;
static int16_t offset = (SPECTRUM_TOP_Y+SPECTRUM_HEIGHT-ED.spectrumNoiseFloor[ED.currentBand[ED.activeVFO]]);
static int16_t y_current = offset;
static int16_t smeterLength;
static bool redrawSpectrum = false;
static int16_t centerLine = (MAX_WATERFALL_WIDTH + SPECTRUM_LEFT_X) / 2;
static int16_t middleSlice = centerLine / 2;
static float32_t adjustment = 0.0f; // used by ED.spectrumFloorAuto
static float32_t newadjust = 0.0f; // used by ED.spectrumFloorAuto
static int16_t pixelmax = 0; // used by ED.spectrumFloorAuto

/**
 * Calculate vertical pixel position for a spectrum FFT bin. This is an
 * amplitude in pixels such that -124 dBm is at 0 and higher powers are
 * positive.
 *
 * Power to zero point pixel location is calculated as follows:
 *   zeroPoint = (Power [dBm] - RECEIVE_POWER_OFFSET)/10 * dBScale
 *             = (-124 + 93.15)/10 * 20 = -61.74
 *
 * PSD value at a power of -124 dBm should be roughly:
 *  (-124+RECEIVE_POWER_OFFSET)/10 = -3.087
 */
FASTRUN int16_t pixelnew(uint32_t i){
    float32_t dBScale = GetSpectrumScale()->dBScale;
    int16_t zeroPoint = -1*(int16_t)((-124.0 - RECEIVE_POWER_OFFSET)/10.0*dBScale);
    int16_t result = zeroPoint+(int16_t)(dBScale*psdnew[i]);
    return result;
}

/**
 * Render the real-time spectrum line display (FASTRUN - executes from RAM).
 *
 * Phase 1 back-buffer: at the start of each sweep, prime L2 with a clean
 * spectrum surface (via DrawBandWidthIndicatorBar's opening fillRect) and
 * restamp the filter highlight. Subsequent chunks accumulate yellow trace
 * segments on L2 with no per-bin black-erase. At sweep end the whole
 * spectrum rect is published to L1 in one BTE_move. The audio spectrum and
 * waterfall colour stamp stay on L1, indexed exactly as the baseline did.
 */
FASTRUN void ShowSpectrum(void){
    // Sweep-start: prime L2 with a fresh spectrum surface + current filter bar.
    if (x1 == 0) { spectrumChunkIdx = 0; spectrumFrameCtr++; } // new sweep: reset chunk idx, advance frame counter
    // This runs in transmit too: a dual-VFO radio draws the spectrum while transmitting,
    // and without this clear each sweep's trace would pile up on top of the last.
    if (x1 == 0) {
        tft.writeTo(L2);
        DrawBandWidthIndicatorBar();   // its opening fillRect clears the spectrum body (y >= top+20)
        // Restamp the yellow frame: DrawBandWidthIndicatorBar's clear overlaps
        // the bottom + left edges of the spectrum-pane border drawn at stale-redraw time.
        tft.drawRect(PaneSpectrum.x0-2, PaneSpectrum.y0, MAX_WATERFALL_WIDTH+5, SPECTRUM_HEIGHT, RA8875_YELLOW);
    }

    int16_t x1_start = x1;
    // Column boundary for this chunk. Using rounded boundaries (rather than a fixed
    // MAX_WATERFALL_WIDTH/NCHUNKS step) makes the chunks always sum to exactly
    // MAX_WATERFALL_WIDTH even when NCHUNKS does not divide it evenly (e.g. NCHUNKS=6 or 7).
    int16_t x1_end = (int16_t)(((int32_t)(spectrumChunkIdx + 1) * MAX_WATERFALL_WIDTH) / NCHUNKS);
    if (x1_end > MAX_WATERFALL_WIDTH) x1_end = MAX_WATERFALL_WIDTH;
    spectrumChunkIdx++;

    // Pass 1 - spectrum trace on L2 back buffer (no per-bin erase).
    tft.writeTo(L2);
    for (; x1 < x1_end; ){
        y_left = y_current;
        y_current = offset - pixelnew(x1); // offset is line on screen where -124 dBm is located
        if (ED.spectrumFloorAuto && y_current > pixelmax) pixelmax = y_current;
        y_current += (int16_t)adjustment;
        if (y_current > SPECTRUM_TOP_Y+SPECTRUM_HEIGHT) y_current = SPECTRUM_TOP_Y+SPECTRUM_HEIGHT;
        // Clip to the spectrum-body band (excludes the top 20 rows where bandwidth/scale text lives).
        // Without this, trace pixels accumulate above DrawBandWidthIndicatorBar's clear region
        // and gradually paint over the text on L2.
        if (y_current < SPECTRUM_TOP_Y + 20) y_current = SPECTRUM_TOP_Y + 20;

        tft.drawLine(SPECTRUM_LEFT_X+x1, y_left, SPECTRUM_LEFT_X+x1, y_current, RA8875_YELLOW);
        pixelold[x1] = y_current;       // retained as the per-bin y record for the waterfall colour pass
        x1++;
    }

    // Pass 2 - audio spectrum + waterfall colour on L1 (preserves baseline post-increment indexing).
    // The small audio-spectrum + S-meter redraw is a separate, low-priority display element costing
    // ~13 ms/frame, so it is throttled to every AUDIO_SPECTRUM_DECIMATE-th frame to free real-time
    // budget for the main spectrum/waterfall. The waterfall colour computation is NOT throttled.
    // In transmit the audio spectrum and S-meter are not drawn, but a dual-VFO radio, which
    // has a transmit spectrum to show, keeps drawing the waterfall from it.
    tft.writeTo(L1);
    bool transmitting = IsSSBTransmit();
    if (!transmitting || ShowingTransmitSpectrum()){
        bool drawAudioSpectrum = !transmitting && (spectrumFrameCtr % AUDIO_SPECTRUM_DECIMATE) == 0;
        for (int16_t xb = x1_start + 1; xb <= x1; xb++){
            if (drawAudioSpectrum && xb < 128) {
                tft.drawFastVLine(PaneAudioSpectrum.x0 + 2 + 2*xb, PaneAudioSpectrum.y0+2,
                                  AUDIO_SPECTRUM_BOTTOM-PaneAudioSpectrum.y0-3, RA8875_BLACK);
                if (audioYPixel[xb] > 2) {
                    if (audioYPixel[xb] > CLIP_AUDIO_PEAK)
                        audioYPixel[xb] = CLIP_AUDIO_PEAK;
                    if (xb == middleSlice) {
                        smeterLength = pixelold[xb-1];
                    }
                    tft.drawFastVLine(PaneAudioSpectrum.x0 + 2 + 2*xb,
                                      AUDIO_SPECTRUM_BOTTOM - audioYPixel[xb] - 1,
                                      audioYPixel[xb] - 2, RA8875_MAGENTA);
                }
            }
            if (drawAudioSpectrum && xb == 128){
                audioMaxSquaredAve = .5 * GetAudioPowerMax() + .5 * audioMaxSquaredAve;
                DisplaydbM();
            }
            int test1 = -pixelold[xb-1] + 230;
            if (test1 < 0)
                test1 = 0;
            if (test1 > 117)
                test1 = 117;
            waterfall[xb] = gradient[test1];
        }
    }

    if (x1 >= MAX_WATERFALL_WIDTH){
        x1 = 0;
        y_current = offset;
        psdupdated = false;
        redrawSpectrum = false;

        // Publish back-buffered spectrum (L2 -> L1) in one hardware BTE blit.
        // Done in transmit too, so L1 does not keep showing the last receive
        // trace underneath the live transmit trace.
        tft.BTE_move(SPECTRUM_LEFT_X, SPECTRUM_TOP_Y + 20,
                     MAX_WATERFALL_WIDTH, SPECTRUM_HEIGHT - 20,
                     SPECTRUM_LEFT_X, SPECTRUM_TOP_Y + 20, 2, 1);
        while (tft.readStatus()) ;

        if (transmitting){
            // Keep the receive floor settings out of transmit: no auto floor update, and
            // drop the transmit sweep's minimum so it does not steer the next receive one
            pixelmax = 0;
            if (!ShowingTransmitSpectrum()){
                tft.writeTo(L1);
                return; // no transmit spectrum, so no waterfall line to add
            }
        } else {
            // if we're shifting the spectrum automatically, update the adjustment
            if (ED.spectrumFloorAuto){
                // our adjustment puts pixelmax (which is minimum power) at the bottom
                newadjust = float32_t(SPECTRUM_TOP_Y + SPECTRUM_HEIGHT - pixelmax);
                adjustment = 0.8*adjustment + 0.2*newadjust;
                pixelmax = 0;
            } else {
                adjustment = 0.0;
            }
            // In case spectrumNoiseFloor was changed
            offset = (SPECTRUM_TOP_Y+SPECTRUM_HEIGHT-ED.spectrumNoiseFloor[ED.currentBand[ED.activeVFO]]);
        }

        // EXPERIMENT: scroll the waterfall only every WATERFALL_DECIMATE-th frame (phase-offset
        // from the audio-spectrum throttle so the two heavy ops fall on alternate frames). The
        // waterfall therefore advances at spectrum_rate / WATERFALL_DECIMATE.
        if ((spectrumFrameCtr % WATERFALL_DECIMATE) == 1) {
            static int ping = 1, pong = 2;
            tft.BTE_move(WATERFALL_LEFT_X, FIRST_WATERFALL_LINE, MAX_WATERFALL_WIDTH, MAX_WATERFALL_ROWS - 2, WATERFALL_LEFT_X, FIRST_WATERFALL_LINE + 1, ping, pong);
            while (tft.readStatus()) ;
            if(ping == 1) {
              ping = 2;
              pong = 1;
              tft.writeTo(L2);
            } else {
              ping = 1;
              pong = 2;
              tft.writeTo(L1);
            }
            tft.writeRect(WATERFALL_LEFT_X, FIRST_WATERFALL_LINE, MAX_WATERFALL_WIDTH, 1, waterfall);
        }
        tft.writeTo(L1);
    }
}

#ifdef MUTE_ON_RAPID_TUNE
// State for the Fine Tune "frozen trace, moving bar" fast path.
static bool fineFreezeBackdropReady = false;   // L2 holds a clean (bar-less) trace
static int64_t fineFreezeLastFreq = 0;         // last marker freq we stamped

/**
 * Build the clean (bar-less) frozen-trace backdrop on the L2 back-buffer from
 * pixelold[] (the per-column y values from the last completed sweep). Built once per
 * Fine Tune freeze episode; every later bar update just blits this backdrop back to
 * L1 to erase the old bar, which is far cheaper than repainting the whole trace.
 */
FASTRUN static void BuildFrozenBackdrop(void){
    tft.writeTo(L2);
    tft.fillRect(0, SPECTRUM_TOP_Y + 20, MAX_WATERFALL_WIDTH + PaneSpectrum.x0,
                 SPECTRUM_HEIGHT - 20, RA8875_BLACK);
    tft.drawRect(PaneSpectrum.x0-2, PaneSpectrum.y0, MAX_WATERFALL_WIDTH+5, SPECTRUM_HEIGHT, RA8875_YELLOW);
    for (int16_t x = 1; x < MAX_WATERFALL_WIDTH; x++)
        tft.drawLine(SPECTRUM_LEFT_X + x, pixelold[x-1], SPECTRUM_LEFT_X + x, pixelold[x], RA8875_YELLOW);
    tft.writeTo(L1);
}

/**
 * Redraw the tuning bar over the *frozen* spectrum trace at the current Fine Tune
 * position (FASTRUN - executes from RAM).
 *
 * Used while the Fine Tune knob is being spun fast: the center stays fixed, so the
 * trace is held still (paused) and only the blue filter bar + cyan marker move to
 * track where the operator is tuning. The first call builds a clean bar-less backdrop
 * on L2; each call then hardware-blits that backdrop to L1 (erasing the previous bar)
 * and stamps the bar at the current frequency on top. The waterfall is left frozen.
 */
FASTRUN void RedrawFrozenSpectrumWithBar(void){
    if (IsSSBTransmit()) return;

    if (!fineFreezeBackdropReady){
        BuildFrozenBackdrop();
        fineFreezeBackdropReady = true;
    }

    // Restore the clean trace under the previous bar in one hardware BTE blit (L2->L1).
    tft.BTE_move(SPECTRUM_LEFT_X, SPECTRUM_TOP_Y + 20,
                 MAX_WATERFALL_WIDTH, SPECTRUM_HEIGHT - 20,
                 SPECTRUM_LEFT_X, SPECTRUM_TOP_Y + 20, 2, 1);
    while (tft.readStatus()) ;

    // Stamp the bar at the new tuned frequency directly on the visible layer.
    tft.writeTo(L1);
    StampTuningBar();
    DrawSpectrumGrid();
}
#endif

// State tracking for spectrum pane updates
static uint32_t oz = 8;
static int64_t ocf = 0;
static int64_t oft = 0;
static ModulationType omd = IQ;
static bool otxs = false; // whether the frequency scale was last drawn for the transmit spectrum

/**
 * Render the RF spectrum display pane with waterfall.
 */
void DrawSpectrumPane(void) {
#ifdef MUTE_ON_RAPID_TUNE
    // While the Center Tune knob is being spun fast, freeze the spectrum/waterfall:
    // the trace and overlay would otherwise re-center and clear on nearly every loop,
    // producing a jerky, half-drawn sweep. Mark the pane stale so it gets one clean
    // repaint once tuning stops, and leave the last frozen trace on screen until then.
    if (IsRapidCenterTuning()){
        PaneSpectrum.stale = true;
        fineFreezeBackdropReady = false;   // any held fine-tune backdrop is now stale
        tft.writeTo(L1);
        return;
    }
    // While the Fine Tune knob is being spun fast, the center stays put, so hold the
    // trace frozen (no re-sweep) and only move the blue tuning bar/marker so the
    // operator can see where they are tuning. Redraw on every frequency change (not on
    // the 50 ms refresh timer) - each update is a cheap hardware blit + bar stamp, so
    // the bar tracks the knob with no perceptible lag.
    if (IsRapidFineTuning()){
        PaneSpectrum.stale = true;   // force a clean overlay repaint once tuning stops
        int64_t f = GetTXRXFreq(ED.activeVFO);
        if (!fineFreezeBackdropReady || f != fineFreezeLastFreq){
            RedrawFrozenSpectrumWithBar();
            fineFreezeLastFreq = f;
        }
        tft.writeTo(L1);
        return;
    }
    fineFreezeBackdropReady = false;   // not fine-tuning: drop any held backdrop
#endif
    if ((oz != ED.spectrum_zoom) ||
        (ocf != ED.centerFreq_Hz[ED.activeVFO]) ||
        (oft != ED.fineTuneFreq_Hz[ED.activeVFO]) ||
        (omd != ED.modulation[ED.activeVFO]) ||
        (otxs != ShowingTransmitSpectrum())){ // the scale changes on entering/leaving transmit
        PaneSpectrum.stale = true;
    }

    if (psdupdated && redrawSpectrum){
        ShowSpectrum();
    }

    if (!PaneSpectrum.stale) {
        tft.writeTo(L1);
        return;
    }

    // The static spectrum overlay (frequency labels + bandwidth/tuning bar) is
    // redrawn on the L2 back-buffer, and DrawBandWidthIndicatorBar()'s opening
    // fillRect clears the entire L2 spectrum body. If that runs mid-sweep it wipes
    // the chunks ShowSpectrum() has already drawn for the current frame, leaving
    // large blank regions (and a stale/duplicated tuning bar) when tuning rapidly.
    // x1 != 0 means a chunked sweep is in progress, so defer the refresh - leaving
    // PaneSpectrum.stale set - until the sweep is at a frame boundary (x1 == 0).
    if (x1 != 0) {
        tft.writeTo(L1);
        return;
    }

    oz = ED.spectrum_zoom;
    ocf = ED.centerFreq_Hz[ED.activeVFO];
    oft = ED.fineTuneFreq_Hz[ED.activeVFO];
    omd = ED.modulation[ED.activeVFO];
    otxs = ShowingTransmitSpectrum();
    tft.writeTo(L2);
    DrawFrequencyBarValue();
    DrawSpectrumLevelAxis();
    DrawBandWidthIndicatorBar();
    ShowBandwidth();
    tft.drawRect(PaneSpectrum.x0-2,PaneSpectrum.y0,MAX_WATERFALL_WIDTH+5,SPECTRUM_HEIGHT,RA8875_YELLOW);
    tft.writeTo(L1);

    PaneSpectrum.stale = false;
}

///////////////////////////////////////////////////////////////////////////////
// STATE OF HEALTH PANE
///////////////////////////////////////////////////////////////////////////////

// Reuse the state of health pane during transmit to display the VU meters
float32_t GetMicLRMS(void);
float32_t GetMicRRMS(void);
float32_t GetOutIRMS(void);
float32_t GetOutQRMS(void);
// Used to "stretch" the green portion of the bar so it looks nicer and corresponds
// more closely to audio power
#define STRETCH(x) (sqrt(x))
// Change these values to set when green / yellow thresholds are crossed
// Green indicates good audio: low IMD and no clipping
// Yellow indicates raised IMD, but no clipping
// Red indicates that audio hat or RF chain are clipping
// These values were determined experimentally
const float32_t maxval = STRETCH(0.7);
const float32_t greenthreshold = STRETCH(0.36);
const float32_t yellowthreshold = STRETCH(0.6);
int16_t greenLimit = (int16_t)map(greenthreshold,0,maxval,0,100);
int16_t yellowLimit = (int16_t)map(yellowthreshold,0,maxval,0,100);

/**
 * This isn't a real VU meter, but it looks like one!
 */
void DrawVUBar(int16_t x0, int16_t y0, float32_t RMSval){
    int16_t widthbar = (int16_t)map(STRETCH(RMSval),0,maxval,0,100);
    if (widthbar > 100)
        widthbar = 100;
    int16_t widthgreen, widthyellow, widthred;
    if (widthbar <= greenLimit){
        widthgreen = widthbar;
        widthyellow = 0;
        widthred = 0;
    } else {
        if ( widthbar <= yellowLimit ){
            widthgreen = greenLimit;
            widthyellow = widthbar - widthgreen;
            widthred = 0;
        } else {
            widthgreen = greenLimit;
            widthyellow = yellowLimit-greenLimit;
            widthred = widthbar - widthgreen - widthyellow;
        }
    }
    // Draw outline of the bar:
    tft.drawRect(x0, y0, 100, 22, RA8875_WHITE);
    // Fill the bar:
    tft.fillRect(x0+1, y0+1,widthgreen, 20, RA8875_GREEN);
    if (widthyellow > 0)
        tft.fillRect(x0+1+widthgreen, y0+1,widthyellow, 20, RA8875_YELLOW);
    if (widthred > 0)
        tft.fillRect(x0+1+widthgreen+widthyellow, y0+1,widthred, 20, RA8875_RED);
}

/** Full scale of the CESSB compression bar, dB above the ceiling. */
#define COMP_BAR_FULL_DB   12.0f
/** Green up to here: the 3-6 dB of processing W7PUA and W9GR recommend. */
#define COMP_BAR_GREEN_DB  6.0f
/** Yellow up to here; red beyond, where the voice starts to sound processed. */
#define COMP_BAR_YELLOW_DB 9.0f

/**
 * Width in pixels (0-100) of each colour of the CESSB compression bar.
 * Separated from the drawing so it can be tested.
 */
void CompressionBarWidths(float32_t comp_dB, int16_t *green, int16_t *yellow, int16_t *red){
    float32_t db = comp_dB;
    if (db < 0.0f) db = 0.0f;
    if (db > COMP_BAR_FULL_DB) db = COMP_BAR_FULL_DB;
    const int16_t total  = (int16_t)(100.0f * db / COMP_BAR_FULL_DB + 0.5f);
    const int16_t gLimit = (int16_t)(100.0f * COMP_BAR_GREEN_DB / COMP_BAR_FULL_DB + 0.5f);
    const int16_t yLimit = (int16_t)(100.0f * COMP_BAR_YELLOW_DB / COMP_BAR_FULL_DB + 0.5f);
    *green  = (total < gLimit) ? total : gLimit;
    *yellow = (total < yLimit) ? total - *green : yLimit - gLimit;
    if (*yellow < 0) *yellow = 0;
    *red    = total - *green - *yellow;
}

/**
 * The CESSB compression meter: how far the voice is pushed past the ceiling.
 */
void DrawCompressionBar(int16_t x0, int16_t y0, float32_t comp_dB){
    int16_t g, y, r;
    CompressionBarWidths(comp_dB, &g, &y, &r);
    tft.drawRect(x0, y0, 100, 22, RA8875_WHITE);
    if (g > 0) tft.fillRect(x0+1, y0+1, g, 20, RA8875_GREEN);
    if (y > 0) tft.fillRect(x0+1+g, y0+1, y, 20, RA8875_YELLOW);
    if (r > 0) tft.fillRect(x0+1+g+y, y0+1, r, 20, RA8875_RED);
}

/**
 * Render the state of health pane showing DSP load and system status. Use this pane for
 * VU meters of transmit amplitude in SSB transmit mode.
 */
void DrawStateOfHealthPane(void) {
    if (IsSSBTransmit() && PaneStateOfHealth.stale){

        // Draw some color bars to warn when the audio power is getting too large for
        // the transmit IQ chain. The RF board starts to clip when RMS values exceed 0.6.
        // The audio hat starts to clip when they exceed 0.7
        //    __________     __________
        // I |__________| Q |__________|
        //   <---100 --->

        tft.fillRect(PaneStateOfHealth.x0, PaneStateOfHealth.y0, PaneStateOfHealth.width, PaneStateOfHealth.height, RA8875_BLACK);
        tft.setFontDefault();
        tft.setFontScale((enum RA8875tsize)1);
        tft.setTextColor(RA8875_WHITE);

        tft.setCursor(PaneStateOfHealth.x0, PaneStateOfHealth.y0);
        tft.print("I");
        tft.setCursor(PaneStateOfHealth.x0+PaneStateOfHealth.width/2, PaneStateOfHealth.y0);
        // With CESSB running, Q (which tracks I closely) gives way to the
        // compression meter: "C", dB of clipping, 0-12 dB across the bar
        const bool cessb = CESSBActive();
        tft.print(cessb ? "C" : "Q");
        //Debug(GetOutIRMS()); // uncomment to print the RMS values on the Serial line
        DrawVUBar(PaneStateOfHealth.x0+20, PaneStateOfHealth.y0+7, GetOutIRMS());
        if (cessb)
            DrawCompressionBar(PaneStateOfHealth.x0+PaneStateOfHealth.width/2+20,
                               PaneStateOfHealth.y0+7, GetCESSBCompression_dB());
        else
            DrawVUBar(PaneStateOfHealth.x0+PaneStateOfHealth.width/2+20, PaneStateOfHealth.y0+7, GetOutQRMS());

        PaneStateOfHealth.stale = false;
        return;
    }

    // State of health data is something you might want to display, but most won't
    // Remove the return statement below to enable the state of health information
    return;

    if (!PaneStateOfHealth.stale) return;
    if ((modeSM.state_id == ModeSm_StateId_CW_RECEIVE) && (ED.decoderFlag))
        return;
    tft.setFontDefault();
    tft.fillRect(PaneStateOfHealth.x0, PaneStateOfHealth.y0, PaneStateOfHealth.width, PaneStateOfHealth.height, RA8875_BLACK);

    char buff[10];
    int valueColor = RA8875_GREEN;
    double block_time;
    double processor_load;
    elapsed_micros_mean = elapsed_micros_sum / elapsed_micros_idx_t;

    block_time = 128.0 / (double)SR[SampleRate].rate;
    block_time = block_time * N_BLOCKS;

    block_time *= 1000000.0;
    processor_load = elapsed_micros_mean / block_time * 100;

    if (processor_load >= 100.0) {
        processor_load = 100.0;
        valueColor = RA8875_RED;
    }

    tft.setFontScale((enum RA8875tsize)0);

    float32_t CPU_temperature = TGetTemp();

    tft.setCursor(PaneStateOfHealth.x0+15, PaneStateOfHealth.y0+5);
    tft.setTextColor(RA8875_WHITE);
    tft.print("Temp:");
    tft.setTextColor(valueColor);
    sprintf(buff,"%2.1f",CPU_temperature);
    tft.print(buff);
    tft.drawCircle(PaneStateOfHealth.x0+18+tft.getFontWidth()*9,
                    PaneStateOfHealth.y0+7, 2, valueColor);

    tft.setCursor(PaneStateOfHealth.x0+PaneStateOfHealth.width/2, PaneStateOfHealth.y0+5);
    tft.setTextColor(RA8875_WHITE);
    tft.print("Load:");
    tft.setTextColor(valueColor);
    sprintf(buff,"%2.1f%%",processor_load);
    tft.print(buff);
    elapsed_micros_idx_t = 0;
    elapsed_micros_sum = 0;
    elapsed_micros_mean = 0;

    PaneStateOfHealth.stale = false;
}

///////////////////////////////////////////////////////////////////////////////
// TIME PANE
///////////////////////////////////////////////////////////////////////////////

/**
 * Render the time pane showing current time and date.
 */
void DrawTimePane(void) {
    if (!PaneTime.stale) return;
    tft.setFontDefault();
    tft.fillRect(PaneTime.x0, PaneTime.y0, PaneTime.width, PaneTime.height, RA8875_BLACK);

    char timeBuffer[15];
    char temp[5];
    temp[0] = '\0';
    timeBuffer[0] = '\0';
    strcpy(timeBuffer, MY_TIMEZONE);
    #ifdef TIME_24H
    itoa(hour(), temp, DEC);
    #else
    itoa(hourFormat12(), temp, DEC);
    #endif
    if (strlen(temp) < 2) {
        strcat(timeBuffer, "0");
    }
    strcat(timeBuffer, temp);
    strcat(timeBuffer, ":");

    itoa(minute(), temp, DEC);
    if (strlen(temp) < 2) {
        strcat(timeBuffer, "0");
    }
    strcat(timeBuffer, temp);
    strcat(timeBuffer, ":");

    itoa(second(), temp, DEC);
    if (strlen(temp) < 2) {
        strcat(timeBuffer, "0");
    }
    strcat(timeBuffer, temp);

    tft.setFontScale( (enum RA8875tsize) 1);
    tft.setTextColor(RA8875_WHITE);
    tft.setCursor(PaneTime.x0, PaneTime.y0);
    tft.print(timeBuffer);

    PaneTime.stale = false;
}

///////////////////////////////////////////////////////////////////////////////
// SWR PANE
///////////////////////////////////////////////////////////////////////////////

/**
 * Format a power for the SWR pane: "PEP 98W", "AVG 4.2W", with a trailing '*'
 * when flagged. One decimal below 10 W, whole watts above.
 */
void FormatPowerReading(char *buf, size_t n, const char *label, float32_t W, bool flag){
    if (W < 0.0f) W = 0.0f;
    if (W < 9.95f)
        snprintf(buf, n, "%s %.1fW%s", label, W, flag ? "*" : "");
    else
        snprintf(buf, n, "%s %.0fW%s", label, W, flag ? "*" : "");
}

void DrawSWRPane(void) {

    // Refresh rate
    static uint32_t last = 0;
    if (millis() - last < 250) return;   // 4 Hz
    last = millis();

    // TX is considered "active" if SWR was updated recently
    const uint32_t age_ms = millis() - ReadSWRLastUpdateMs();
    const bool txActive = (age_ms < 600);   // adjust 400..1000 as desired

    // SSB and digital-mode transmit feed the power meter's digital side: show its
    // PEP and average. CW, tune and the calibrations show the bridge's forward
    // power, which on a steady carrier is the same as both.
    const uint32_t now = millis();
    const bool voice = txActive && PowerMeterHasDigital(now);

    float32_t s  = txActive ? (voice ? PowerMeterSWR(now) : ReadSWR()) : 1.0f;
    float32_t pf = txActive ? ReadForwardPower() : 0.0f;

    // Guard rails
    if (s < 1.0f) s = 1.0f;
    if (s > 10.0f) s = 10.0f;
    if (pf < 0.0f) pf = 0.0f;

    tft.setFontDefault();
    tft.fillRect(PaneSWR.x0, PaneSWR.y0, PaneSWR.width, PaneSWR.height, RA8875_BLACK);

    // Smaller font: if 0 doesn't work in your build, change to 1.
    tft.setFontScale((enum RA8875tsize)0);

    // White on RX, Red on TX
    tft.setTextColor(txActive ? RA8875_RED : RA8875_WHITE);

    // Line 1: SWR
    tft.setCursor(PaneSWR.x0, PaneSWR.y0);
    tft.print("SWR ");
    tft.print(s, 1);

    if (voice){
        // Lines 2 and 3: PEP and average power. A '*' marks a reading the
        // bridge disagrees with by more than PM_FLAG_DB: the band's power
        // calibration is off, or the PA is compressing.
        char buf[16];
        const bool flag = fabsf(PowerMeterCorrection_dB()) > PM_FLAG_DB;
        FormatPowerReading(buf, sizeof(buf), "PEP", PowerMeterPEP_W(now), flag);
        tft.setCursor(PaneSWR.x0, PaneSWR.y0 + 12);
        tft.print(buf);
        FormatPowerReading(buf, sizeof(buf), "AVG", PowerMeterAvg_W(now), flag);
        tft.setCursor(PaneSWR.x0, PaneSWR.y0 + 24);
        tft.print(buf);
    } else {
        // Line 2: Forward power (1 decimal)
        tft.setCursor(PaneSWR.x0, PaneSWR.y0 + 12);
        tft.print("PWR ");
        tft.print(pf, 1);
        tft.print("W");
    }

#ifdef ATU_PRESENT
    // The ATU setting (nominal values) or the tuner's status, to the right
    if (bit_results.ATU_MCP23017_present && bit_results.ATU_MCP23008_present){
        char line1[16], line2[16];
        ATUTextColour c = ATUStatusText(line1, line2, sizeof(line1));
        tft.setTextColor((c == ATU_TEXT_ALERT) ? RA8875_RED :
                         (c == ATU_TEXT_BUSY) ? RA8875_YELLOW : RA8875_WHITE);
        tft.setCursor(PaneSWR.x0 + 88, PaneSWR.y0);
        tft.print(line1);
        tft.setCursor(PaneSWR.x0 + 88, PaneSWR.y0 + 12);
        tft.print(line2);
    }
#endif
}


///////////////////////////////////////////////////////////////////////////////
// TX/RX STATUS PANE
///////////////////////////////////////////////////////////////////////////////

// State tracking for TX/RX status display
static ModeSm_StateId oldMState = ModeSm_StateId_ROOT;

/**
 * Render the TX/RX status indicator pane.
 */
void DrawTXRXStatusPane(void) {
    TXRXType state;
    if (oldMState != modeSM.state_id){
        switch (modeSM.state_id){
            case ModeSm_StateId_CW_RECEIVE:
            case ModeSm_StateId_DIGITAL_RECEIVE:
            case ModeSm_StateId_SSB_RECEIVE:
                PaneTXRXStatus.stale = true;
                state = RX;
                break;
            case ModeSm_StateId_DIGITAL_TRANSMIT:
            case ModeSm_StateId_SSB_TRANSMIT:
            case ModeSm_StateId_CW_TRANSMIT_KEYER_WAIT:
            case ModeSm_StateId_CW_TRANSMIT_DAH_MARK:
            case ModeSm_StateId_CW_TRANSMIT_DIT_MARK:
            case ModeSm_StateId_CW_TRANSMIT_KEYER_SPACE:
            case ModeSm_StateId_CW_TRANSMIT_MARK:
            case ModeSm_StateId_CW_TRANSMIT_SPACE:
                PaneTXRXStatus.stale = true;
                state = TX;
                break;
            default:
                PaneTXRXStatus.stale = false;
                oldMState = modeSM.state_id;
                break;
        }
    }
    if (!PaneTXRXStatus.stale) return;

    oldMState = modeSM.state_id;
    tft.fillRect(PaneTXRXStatus.x0, PaneTXRXStatus.y0, PaneTXRXStatus.width, PaneTXRXStatus.height, RA8875_BLACK);

    tft.setFontDefault();
    tft.setFontScale((enum RA8875tsize)1);
    tft.setTextColor(RA8875_BLACK);
    switch (state) {
        case RX:{
            tft.fillRect(PaneTXRXStatus.x0, PaneTXRXStatus.y0, PaneTXRXStatus.width, PaneTXRXStatus.height, RA8875_GREEN);
            tft.setCursor(PaneTXRXStatus.x0 + 4, PaneTXRXStatus.y0 - 5);
            tft.print("REC");
            FrontPanelSetLed(0, 1);
            FrontPanelSetLed(1, 0);
            break;
        }
        case TX:{
            tft.fillRect(PaneTXRXStatus.x0, PaneTXRXStatus.y0, PaneTXRXStatus.width, PaneTXRXStatus.height, RA8875_RED);
            tft.setCursor(PaneTXRXStatus.x0 + 4, PaneTXRXStatus.y0 - 5);
            tft.print("XMT");
            FrontPanelSetLed(0, 0);
            FrontPanelSetLed(1, 1);
            break;
        }
    }
    PaneTXRXStatus.stale = false;
}


///////////////////////////////////////////////////////////////////////////////
// S-METER PANE
///////////////////////////////////////////////////////////////////////////////

// S-meter feature flag
#define TCVSDR_SMETER

/**
 * Draw the S-meter container with scale markings (one-time initialization).
 */
void DrawSMeterContainer(void) {
    int32_t i;
    tft.setFontDefault();
    tft.drawFastHLine(SMETER_X, SMETER_Y - 1, 9 * pixels_per_s, RA8875_WHITE);
    tft.drawFastHLine(SMETER_X, SMETER_Y + SMETER_BAR_HEIGHT + 2, 9 * pixels_per_s, RA8875_WHITE);

    for (i = 0; i < 10; i++) {
        tft.drawRect(SMETER_X + i * pixels_per_s, SMETER_Y - 6 - (i % 2) * 2, 2, 6 + (i % 2) * 2, RA8875_WHITE);

    }

    tft.drawFastHLine(SMETER_X + 9 * pixels_per_s, SMETER_Y - 1, SMETER_BAR_LENGTH + 2 - 9 * pixels_per_s, RA8875_GREEN);
    tft.drawFastHLine(SMETER_X + 9 * pixels_per_s, SMETER_Y + SMETER_BAR_HEIGHT + 2, SMETER_BAR_LENGTH + 2 - 9 * pixels_per_s, RA8875_GREEN);

    for (i = 1; i <= 3; i++) {
        tft.drawRect(SMETER_X + 9 * pixels_per_s + i * pixels_per_s * 10.0 / 6.0, SMETER_Y - 8 + (i % 2) * 2, 2, 8 - (i % 2) * 2, RA8875_GREEN);
    }

    tft.drawFastVLine(SMETER_X, SMETER_Y - 1, SMETER_BAR_HEIGHT + 3, RA8875_WHITE);
    tft.drawFastVLine(SMETER_X + SMETER_BAR_LENGTH + 2, SMETER_Y - 1, SMETER_BAR_HEIGHT + 3, RA8875_GREEN);

    tft.setFontScale((enum RA8875tsize)0);
    tft.setTextColor(RA8875_WHITE);
    tft.setCursor(SMETER_X - 8, SMETER_Y - 25);
    tft.print("S");
    tft.setCursor(SMETER_X + 8, SMETER_Y - 25);
    tft.print("1");
    tft.setCursor(SMETER_X + 32, SMETER_Y - 25);
    tft.print("3");
    tft.setCursor(SMETER_X + 56, SMETER_Y - 25);
    tft.print("5");
    tft.setCursor(SMETER_X + 80, SMETER_Y - 25);
    tft.print("7");
    tft.setCursor(SMETER_X + 104, SMETER_Y - 25);
    tft.print("9");
    tft.setCursor(SMETER_X + 133, SMETER_Y - 25);
    tft.print("+20dB");

}

/**
 * Render the S-meter pane (container and dynamic signal level).
 */
void DrawSMeterPane(void) {
    if (!PaneSMeter.stale) return;
    tft.setFontDefault();
    tft.fillRect(PaneSMeter.x0, PaneSMeter.y0, PaneSMeter.width, PaneSMeter.height, RA8875_BLACK);
    DrawSMeterContainer();
    PaneSMeter.stale = false;
}

///////////////////////////////////////////////////////////////////////////////
// AUDIO SPECTRUM PANE
///////////////////////////////////////////////////////////////////////////////

// State tracking for audio spectrum filter markers (used by container and pane functions)
static int32_t ohi = 0;
static int32_t olo = 0;
static int32_t ofi = 0;

/**
 * Draw the audio spectrum pane container with frequency scale and filter markers.
 */
void DrawAudioSpectContainer() {
    tft.setFontDefault();
    tft.setFontScale((enum RA8875tsize)0);
    tft.setTextColor(RA8875_WHITE);
    tft.drawRect(PaneAudioSpectrum.x0, PaneAudioSpectrum.y0, PaneAudioSpectrum.width, AUDIO_SPECTRUM_BOTTOM-PaneAudioSpectrum.y0, RA8875_GREEN);
    // The audio spectrum shows the first 128 bins of a 512-point FFT of the audio,
    // which runs at Fs/8. So the 256-pixel-wide pane (bin k drawn at pixel 2k) spans
    // 0 .. 128*(Fs/8)/512 = Fs/32 Hz (6 kHz at 192ksps, 5.5 kHz at 176.4ksps).
    // Deriving the axis from the sample rate keeps the ticks/markers correct at any rate.
    int32_t audioSpan_Hz = SR[SampleRate].rate / 32;
    float pxPerKHz = 256.0f * 1000.0f / (float)audioSpan_Hz;
    for (int k = 0; k * 1000 <= audioSpan_Hz; k++) {
        tft.drawFastVLine(PaneAudioSpectrum.x0 + (int)(k * pxPerKHz), AUDIO_SPECTRUM_BOTTOM, 15, RA8875_GREEN);
        // Keep the label on screen: the pane ends at the screen edge, so the last one
        // ("6k" at 192 ksps) would otherwise run off it
        int16_t labelX = PaneAudioSpectrum.x0 - 4 + (int)(k * pxPerKHz);
        int16_t labelW = (k >= 10 ? 3 : 2) * tft.getFontWidth();
        if (labelX + labelW > WINDOW_WIDTH) labelX = WINDOW_WIDTH - labelW;
        tft.setCursor(labelX, AUDIO_SPECTRUM_BOTTOM + 16);
        tft.print(k);
        tft.print("k");
    }
    tft.writeTo(L2);
    int16_t fLo = map(olo, 0, audioSpan_Hz, 0, 256);
    int16_t fHi = map(ohi, 0, audioSpan_Hz, 0, 256);
    tft.drawFastVLine(PaneAudioSpectrum.x0 + 2 + abs(fLo), PaneAudioSpectrum.y0+2, AUDIO_SPECTRUM_BOTTOM-PaneAudioSpectrum.y0-3, RA8875_BLACK);
    tft.drawFastVLine(PaneAudioSpectrum.x0 + 2 + abs(fHi), PaneAudioSpectrum.y0+2, AUDIO_SPECTRUM_BOTTOM-PaneAudioSpectrum.y0-3, RA8875_BLACK);

    // Use the effective passband edges for the current modulation, not the raw
    // stored cuts (which carry the band-default sideband's sign convention). For
    // AM/SAM the two |edges| coincide at the symmetric bandwidth; for LSB/USB
    // they are the low and high audio cutoffs. Drawing both markers works for
    // every mode - overlapping harmlessly in the AM/SAM case.
    int32_t low_Hz, high_Hz;
    EffectivePassbandEdges_Hz(&low_Hz, &high_Hz);
    int16_t filterLoPositionMarker = map(low_Hz, 0, audioSpan_Hz, 0, 256);
    int16_t filterHiPositionMarker = map(high_Hz, 0, audioSpan_Hz, 0, 256);
    tft.drawFastVLine(PaneAudioSpectrum.x0 + 2 + abs(filterLoPositionMarker), PaneAudioSpectrum.y0+2, AUDIO_SPECTRUM_BOTTOM-PaneAudioSpectrum.y0-3, RA8875_LIGHT_GREY);
    tft.drawFastVLine(PaneAudioSpectrum.x0 + 2 + abs(filterHiPositionMarker), PaneAudioSpectrum.y0+2, AUDIO_SPECTRUM_BOTTOM-PaneAudioSpectrum.y0-3, RA8875_LIGHT_GREY);

    if (modeSM.state_id == ModeSm_StateId_CW_RECEIVE){
        int16_t fcutoffs[] = {840,1080,1320,1800,2000,0};

        int16_t fcw = map(fcutoffs[ofi], 0, audioSpan_Hz, 0, 256);
        tft.drawFastVLine(PaneAudioSpectrum.x0 + 2 + fcw, PaneAudioSpectrum.y0+2, AUDIO_SPECTRUM_BOTTOM-PaneAudioSpectrum.y0-3, RA8875_BLACK);
        int16_t cwFilterPosition = map(fcutoffs[ED.CWFilterIndex], 0, audioSpan_Hz, 0, 256);
        if (cwFilterPosition > 0)
            tft.drawFastVLine(PaneAudioSpectrum.x0 + 2 + cwFilterPosition, PaneAudioSpectrum.y0+2, AUDIO_SPECTRUM_BOTTOM-PaneAudioSpectrum.y0-3, RA8875_YELLOW);
    }

    tft.writeTo(L1);
}

/**
 * Render the audio spectrum pane showing demodulated audio frequency content.
 */
void DrawAudioSpectrumPane(void) {
    if ((ohi != bands[ED.currentBand[ED.activeVFO]].FHiCut_Hz) ||
        (olo != bands[ED.currentBand[ED.activeVFO]].FLoCut_Hz) ||
        (ofi != ED.CWFilterIndex))
        PaneAudioSpectrum.stale = true;
    if (!PaneAudioSpectrum.stale) return;
    tft.fillRect(PaneAudioSpectrum.x0, PaneAudioSpectrum.y0, PaneAudioSpectrum.width, PaneAudioSpectrum.height, RA8875_BLACK);
    DrawAudioSpectContainer();
    ohi = bands[ED.currentBand[ED.activeVFO]].FHiCut_Hz;
    olo = bands[ED.currentBand[ED.activeVFO]].FLoCut_Hz;
    ofi = ED.CWFilterIndex;
    PaneAudioSpectrum.stale = false;
}

///////////////////////////////////////////////////////////////////////////////
// SETTINGS PANE
///////////////////////////////////////////////////////////////////////////////

// Settings pane column positions (shared across all update functions)
static uint16_t column1x = 0;
static uint16_t column2x = 0;

// State tracking for volume setting display
static VolumeFunction oldVolumeFunction = InvalidVolumeFunction;
static int32_t oldVolumeSetting = 0;

void UpdateVolumeSetting(void) {
    int32_t value;
    switch (volumeFunction) {
        case AudioVolume:
            value = ED.audioVolume;
            break;
        case AGCGain:
            value = bands[ED.currentBand[ED.activeVFO]].AGC_thresh;
            break;
        case MicGain:
            value = ED.currentMicGain;
            break;
        case SidetoneVolume:
            value = (int32_t)ED.sidetoneVolume;
            break;
        default:
            value = -1;
            Debug("Invalid volume function!");
            break;
    }
    bool redrawFunction = true;
    bool redrawValue = true;
    if ((volumeFunction == oldVolumeFunction) && (!PaneSettings.stale)){
        redrawFunction = false;
        if ((value == oldVolumeSetting) && (!PaneSettings.stale)){
            redrawValue = false;
        }
    }
    if (!redrawFunction && !redrawValue) return;

    oldVolumeSetting = value;
    oldVolumeFunction = volumeFunction;

    tft.setFontDefault();
    tft.setFontScale((enum RA8875tsize)1);
    char settingText[5];
    switch (volumeFunction) {
        case AudioVolume:
            sprintf(settingText,"Vol:");
            break;
        case AGCGain:
            sprintf(settingText,"AGC:");
            break;
        case MicGain:
            sprintf(settingText,"Mic:");
            break;
        case SidetoneVolume:
            sprintf(settingText,"STn:");
            break;
        default:
            sprintf(settingText,"Err:");
            Debug("Invalid volume function!");
            break;
    }
    char valueText[5];
    sprintf(valueText,"%ld",value);
    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column1x,
                  settingText, 4,
                  valueText, 3,
                  1,redrawFunction,redrawValue);

}

// State tracking for AGC setting display
static AGCMode oldAGC = AGCInvalid;

void UpdateAGCSetting(void){
    if ((oldAGC == ED.agc) && (!PaneSettings.stale))
        return;
    oldAGC = ED.agc;

    tft.setFontScale((enum RA8875tsize)1);
    char valueText[5];
    switch (ED.agc) {
        case AGCOff:
            sprintf(valueText,"0");
            break;
        case AGCLong:
            sprintf(valueText,"L");
            break;
        case AGCSlow:
            sprintf(valueText,"S");
            break;
        case AGCMed:
            sprintf(valueText,"M");
            break;
        case AGCFast:
            sprintf(valueText,"F");
            break;
        default:
            sprintf(valueText,"E");
            Debug("Invalid AGC choice");
            break;
    }
    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column2x,
                  (char *)"AGC:", 4,
                  valueText, 4,
                  1,true,true);

}

// State tracking for increment setting display
static int32_t oldFreqIncrement = 0;
static int64_t oldStepFineTune = 0;

void UpdateIncrementSetting(void) {
    if ((oldFreqIncrement != ED.freqIncrement) || (PaneSettings.stale)){
        tft.setFontDefault();
        tft.setFontScale((enum RA8875tsize)0);
        char valueText[8];
        sprintf(valueText,"%ld",ED.freqIncrement);
        UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column1x,
                    (char *)"Tune Inc:", 9,
                    valueText, 7,
                    PaneSettings.height/5,true,true);
        oldFreqIncrement = ED.freqIncrement;
    }

    if ((oldStepFineTune != ED.stepFineTune) || (PaneSettings.stale)){
        tft.setFontDefault();
        tft.setFontScale((enum RA8875tsize)0);
        char valueText[8];
        sprintf(valueText,"%ld",(long)ED.stepFineTune); // no %lld on Teensy
        UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column2x,
                    (char *)"FT Inc:", 7,
                    valueText, 4,
                    PaneSettings.height/5,true,true);

        oldStepFineTune = ED.stepFineTune;
    }
}

// State tracking for autonotch setting display
static uint8_t oldANR_notchOn = 8;

void UpdateAutonotchSetting(void){
    if ((ED.ANR_notchOn == oldANR_notchOn) && (!PaneSettings.stale))
        return;
    oldANR_notchOn = ED.ANR_notchOn;

    tft.setFontScale((enum RA8875tsize)0);
    char valueText[4];
    if (ED.ANR_notchOn){
        sprintf(valueText,"On");
    } else {
        sprintf(valueText,"Off");
    }
    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column2x,
        (char *)"AutoNotch:", 10,
        valueText, 3,
        PaneSettings.height/5 + tft.getFontHeight() + 1,true,true);
}

// State tracking for RF gain setting display
static float32_t oldRAtten = -70;
static float32_t oldTAtten = -70;

void UpdateRFGainSetting(void){
    if ((oldRAtten != ED.RAtten[ED.currentBand[ED.activeVFO]]) || (PaneSettings.stale)){
        oldRAtten = ED.RAtten[ED.currentBand[ED.activeVFO]];
        tft.setFontScale((enum RA8875tsize)0);
        char valueText[5];
        sprintf(valueText,"%2.1f",ED.RAtten[ED.currentBand[ED.activeVFO]]);
        UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column1x,
            (char *)"RX Atten:", 9,
            valueText, 4,
            PaneSettings.height/5 + tft.getFontHeight() + 1,true,true);
    }

    float32_t comp;
    switch (modeSM.state_id){
        case ModeSm_StateId_CW_RECEIVE:
            comp = ED.XAttenCW[ED.currentBand[ED.activeVFO]];
            break;
        case ModeSm_StateId_DIGITAL_RECEIVE:
        case ModeSm_StateId_SSB_RECEIVE:
            // Digital transmit uses the SSB transmit path, so no CW attenuation
            comp = 0.0;
            break;
        default:
            comp = oldTAtten;
            break;
    }
    if ((oldTAtten != comp) || (PaneSettings.stale)){
        oldTAtten = comp;
        tft.setFontScale((enum RA8875tsize)0);
        char valueText[5];
        sprintf(valueText,"%2.1f",comp);
        UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column1x,
            (char *)"TX Atten:", 9,
            valueText, 4,
            PaneSettings.height/5 + 2*tft.getFontHeight() + 1,true,true);
    }
}

// State tracking for noise reduction setting display
static NoiseReductionType oldNR = NRInvalid;

void UpdateNoiseSetting(void){
    if ((oldNR == ED.nrOptionSelect) && (!PaneSettings.stale))
        return;
    oldNR = ED.nrOptionSelect;
    tft.setFontScale((enum RA8875tsize)0);
    char valueText[9];
    switch (ED.nrOptionSelect){
        case NROff:
            sprintf(valueText,"Off");
            break;
        case NRKim:
            sprintf(valueText,"Kim");
            break;
        case NRSpectral:
            sprintf(valueText,"Spec");
            break;
        case NRLMS:
            sprintf(valueText,"LMS");
            break;
        default:
            sprintf(valueText,"err");
            Debug("Invalid noise reduction type selection!");
            break;
    }
    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column2x,
        (char *)"Noise:", 6,
        valueText, 4,
        PaneSettings.height/5 + 2*tft.getFontHeight() + 1,true,true);
}

// State tracking for zoom setting display
static uint32_t oldZoom = 10000;

void UpdateZoomSetting(void){
    if ((oldZoom == ED.spectrum_zoom) && (!PaneSettings.stale))
        return;
    oldZoom = ED.spectrum_zoom;
    tft.setFontScale((enum RA8875tsize)0);
    char valueText[5]; // room for "255x" plus the nul
    sprintf(valueText,"%dx",(uint8_t)(1<<ED.spectrum_zoom));
    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column2x,
        (char *)"Zoom:", 5,
        valueText, 3,
        PaneSettings.height/5 + 4*tft.getFontHeight() + 1,true,true);
}

// State tracking for key type setting display
static KeyTypeId oldKeyType = KeyTypeId_Invalid;
static int32_t oldWPM = -1;

void UpdateKeyTypeSetting(void){
    if ((oldKeyType == ED.keyType) && (oldWPM == ED.currentWPM) && (!PaneSettings.stale))
        return;
    oldKeyType = ED.keyType;
    oldWPM = ED.currentWPM;
    tft.setFontScale((enum RA8875tsize)0);
    char valueText[16];
    switch (ED.keyType){
        case KeyTypeId_Straight:
            sprintf(valueText,"Straight key");
            break;
        case KeyTypeId_Keyer:
            sprintf(valueText,"Keyer (%ld WPM)",ED.currentWPM);
            break;
        default:
            sprintf(valueText,"err");
            Debug("Invalid key type selection");
            break;
    }

    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column1x,
        (char *)"Key Type:", 9,
        valueText, 15,
        PaneSettings.height/5 + 7*tft.getFontHeight() + 1,true,true);
}

// State tracking for mic gain setting display
static int32_t oldMicGainSetting = INT32_MIN;

void UpdateMicGainSetting(void){
    if ((oldMicGainSetting == ED.currentMicGain) && (!PaneSettings.stale))
        return;
    oldMicGainSetting = ED.currentMicGain;
    tft.setFontScale((enum RA8875tsize)0);
    char valueText[12];
    snprintf(valueText, sizeof(valueText), "%ld", (long)ED.currentMicGain);
    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column1x,
        (char *)"Mic Gain:", 9,
        valueText, 3,
        PaneSettings.height/5 + 6*tft.getFontHeight() + 1,true,true);
}

/**
 * Write the settings pane's CESSB value: "Off" when CESSB is disabled, otherwise
 * the processor level in dB, e.g. "6dB".
 */
void CESSBSettingText(char *text, size_t size){
    if (ED.cessbEnabled)
        snprintf(text, size, "%lddB", (long)ED.cessbDrive_dB);
    else
        snprintf(text, size, "Off");
}

// State tracking for CESSB setting display
static int8_t oldCESSBEnabled = -1;
static int32_t oldCESSBDrive_dB = INT32_MIN;

void UpdateCESSBSetting(void){
    if ((oldCESSBEnabled == (int8_t)ED.cessbEnabled) &&
        (oldCESSBDrive_dB == ED.cessbDrive_dB) &&
        (!PaneSettings.stale))
        return;
    oldCESSBEnabled = (int8_t)ED.cessbEnabled;
    oldCESSBDrive_dB = ED.cessbDrive_dB;
    tft.setFontScale((enum RA8875tsize)0);
    char valueText[12];
    CESSBSettingText(valueText, sizeof(valueText));
    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column2x,
        (char *)"CESSB:", 6,
        valueText, 4,
        PaneSettings.height/5 + 6*tft.getFontHeight() + 1,true,true);
}

// State tracking for sample rate setting display
static uint8_t oldSampleRateSetting = 0xFF;

void UpdateSampleRateSetting(void){
    if ((oldSampleRateSetting == SampleRate) && (!PaneSettings.stale))
        return;
    oldSampleRateSetting = SampleRate;
    tft.setFontScale((enum RA8875tsize)0);
    char valueText[8];
    sprintf(valueText,"%s",SR[SampleRate].text);
    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column1x,
        (char *)"Rate:", 5,
        valueText, 7,
        PaneSettings.height/5 + 5*tft.getFontHeight() + 1,true,true);
}

// State tracking for decoder setting display
static int32_t oldDecoderFlag = -1;
static bool oldLockStatus = false;

void UpdateDecoderSetting(void){
    if ((oldDecoderFlag == ED.decoderFlag) &&
        (!PaneSettings.stale) &&
        (oldLockStatus == IsCWDecodeLocked()))
        return;
    oldDecoderFlag = ED.decoderFlag;
    tft.setFontScale((enum RA8875tsize)0);

    int16_t yoff = PaneSettings.height/5 + 3*tft.getFontHeight() + 1;
    int16_t boxw = 12;
    int16_t boxy = PaneSettings.y0+yoff+4;
    int16_t boxx = PaneSettings.x0+PaneSettings.width-boxw-4;
    char valueText[4];
    if (ED.decoderFlag){
        sprintf(valueText,"On");
    } else {
        sprintf(valueText,"Off");
        tft.fillRect(boxx,boxy,boxw,boxw,RA8875_BLACK);
    }
    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column2x,
        (char *)"Decoder:", 8,
        valueText, 3,
        yoff,true,true);
    if (ED.decoderFlag){
        if (IsCWDecodeLocked())
            tft.fillRect(boxx,boxy,boxw,boxw,RA8875_GREEN);
        else
            tft.fillRect(boxx,boxy,boxw,boxw,RA8875_RED);
    }
}

// State tracking for DSP gain setting display
static float32_t oldrfGainAllBands_dB = -1000;

void UpdateDSPGainSetting(void){
    if ((oldrfGainAllBands_dB == ED.rfGainAllBands_dB) && (!PaneSettings.stale))
        return;
    oldrfGainAllBands_dB = ED.rfGainAllBands_dB;
    tft.setFontScale((enum RA8875tsize)0);
    char valueText[5];
    sprintf(valueText,"%2.1f",ED.rfGainAllBands_dB);
    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column1x,
        (char *)"DSP Gain:", 9,
        valueText, 4,
        PaneSettings.height/5 + 3*tft.getFontHeight() + 1,true,true);
}

// State tracking for antenna setting display
static int32_t oldAntennaSelection = -1;

void UpdateAntennaSetting(void){
    if ((oldAntennaSelection == ED.antennaSelection[ED.currentBand[ED.activeVFO]]) && (!PaneSettings.stale))
        return;
    oldAntennaSelection = ED.antennaSelection[ED.currentBand[ED.activeVFO]];
    tft.setFontScale((enum RA8875tsize)0);
    char valueText[2];
    sprintf(valueText,"%ld",ED.antennaSelection[ED.currentBand[ED.activeVFO]]);
    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column1x,
        (char *)"Antenna:", 8,
        valueText, 2,
        PaneSettings.height/5 + 4*tft.getFontHeight() + 1,true,true);
}

// State tracking for the transmit audio source display
static int32_t oldTXAudioSource = -1;

/**
 * Show the SSB transmit audio source. "Mic" in the usual green; a test tone
 * ("Tone" for the single tone, "IMD" for the two-tone) in red, so nobody puts a
 * test tone on the air without noticing.
 */
void UpdateTXSourceSetting(void){
    TXAudioSource source = GetTXAudioSource();
    if ((oldTXAudioSource == (int32_t)source) && (!PaneSettings.stale))
        return;
    oldTXAudioSource = (int32_t)source;
    tft.setFontScale((enum RA8875tsize)0);
    char valueText[5];
    switch (source){
        case TX_SOURCE_SINGLE_TONE: sprintf(valueText,"Tone"); break;
        case TX_SOURCE_TWO_TONE:    sprintf(valueText,"IMD");  break;
        case TX_SOURCE_MIC:
        default:                    sprintf(valueText,"Mic");  break;
    }
    int16_t yoff = PaneSettings.height/5 + 5*tft.getFontHeight() + 1;
    UpdateSetting(tft.getFontWidth(), tft.getFontHeight(), column2x,
        (char *)"TX src:", 7,
        valueText, 4,
        yoff,true,true);
    if (source != TX_SOURCE_MIC){
        // UpdateSetting always prints the value in green; overprint it in red
        tft.setCursor(PaneSettings.x0 + column2x + tft.getFontWidth(), PaneSettings.y0 + yoff);
        tft.setTextColor(RA8875_RED);
        tft.print(valueText);
    }
}

void DrawSettingsPane(void) {
    // The individual settings only set the font scale, so select the built-in font here
    // for all of them rather than inheriting whatever font was last installed.
    tft.setFontDefault();
    if (PaneSettings.stale){
        tft.fillRect(PaneSettings.x0, PaneSettings.y0, PaneSettings.width, PaneSettings.height, RA8875_BLACK);
        tft.setFontScale((enum RA8875tsize)1);
        column1x = 5.5*tft.getFontWidth();
        column2x = 13.5*tft.getFontWidth();
    }

    UpdateVolumeSetting();
    UpdateAGCSetting();
    UpdateIncrementSetting();
    UpdateAutonotchSetting();
    UpdateRFGainSetting();
    UpdateNoiseSetting();
    UpdateZoomSetting();
    UpdateSampleRateSetting();
    UpdateKeyTypeSetting();
    UpdateMicGainSetting();
    UpdateCESSBSetting();
    UpdateDecoderSetting();
    UpdateDSPGainSetting();
    UpdateAntennaSetting();
    UpdateTXSourceSetting();

    if (PaneSettings.stale){
        tft.drawRect(PaneSettings.x0, PaneSettings.y0, PaneSettings.width, PaneSettings.height, RA8875_WHITE);
        PaneSettings.stale = false;
    }
}

///////////////////////////////////////////////////////////////////////////////
// MORSE CHARACTER DISPLAY
///////////////////////////////////////////////////////////////////////////////

void MorseCharacterDisplay() {
    if ((modeSM.state_id != ModeSm_StateId_CW_RECEIVE) || (!ED.decoderFlag))
        return;
    if (!IsMorseCharacterBufferUpdated())
        return;
    tft.fillRect(PaneStateOfHealth.x0, PaneStateOfHealth.y0, PaneStateOfHealth.width, PaneStateOfHealth.height+2, RA8875_BLACK);
    tft.setFontDefault();
    tft.setFontScale((enum RA8875tsize)1);
    tft.setTextColor(RA8875_WHITE);
    tft.setCursor(PaneStateOfHealth.x0, PaneStateOfHealth.y0);
    tft.print(GetMorseCharacterBuffer());
}

///////////////////////////////////////////////////////////////////////////////
// NAME BADGE PANE
///////////////////////////////////////////////////////////////////////////////

void DrawNameBadgePane(void) {
    if (!PaneNameBadge.stale) return;
    tft.setFontDefault();
    tft.fillRect(PaneNameBadge.x0, PaneNameBadge.y0, PaneNameBadge.width, PaneNameBadge.height, RA8875_BLACK);

    tft.setFontScale((enum RA8875tsize)1);
    tft.setTextColor(RA8875_YELLOW);
    tft.setCursor(PaneNameBadge.x0, PaneNameBadge.y0);
    tft.print(RIGNAME);

    tft.setFontScale(0);
    tft.print(" ");
    tft.setTextColor(RA8875_RED);
    tft.setCursor(PaneNameBadge.x0+2*PaneNameBadge.width/3, PaneNameBadge.y0+tft.getFontHeight()/2);
    tft.print(VERSION);

    PaneNameBadge.stale = false;
}

///////////////////////////////////////////////////////////////////////////////
// HOME SCREEN
///////////////////////////////////////////////////////////////////////////////

// State tracking for periodic display updates
static uint32_t timer_ms = 0;
static uint32_t timerDisplay_ms = 0;

/**
 * Render the main operating screen with all 12 display panes.
 */
void DrawHome(){
    if (!((uiSM.state_id == UISm_StateId_HOME) || (uiSM.state_id == UISm_StateId_UPDATE)
        || (uiSM.state_id == UISm_StateId_CALIBRATE_RX_IQ))) // temporary case
        return;
    tft.writeTo(L1);
    if (uiSM.vars.clearScreen){
        tft.fillWindow();
        uiSM.vars.clearScreen = false;
        for (size_t i = 0; i < NUMBER_OF_PANES; i++){
            WindowPanes[i]->stale = true;
        }
        // For the purposes of displaying the correct values, set the TX CW
        // attenuation values to be based on the desired power
        bool tmp;
        for (size_t k = FIRST_BAND; k <= LAST_BAND; k++)
            ED.XAttenCW[k] = CalculateCWAttenuation(ED.powerOutCW[k],&tmp);
    }
    if (millis()-timer_ms > 1000) {
        timer_ms = millis();
        PaneStateOfHealth.stale = true;
        PaneTime.stale = true;
    }

    if (millis()-timerDisplay_ms > SPECTRUM_REFRESH_MS) {
        timerDisplay_ms = millis();
        if (redrawSpectrum == false)
            redrawSpectrum = true;
        if (IsSSBTransmit())
            PaneStateOfHealth.stale = true;
    }
    for (size_t i = 0; i < NUMBER_OF_PANES; i++){
        WindowPanes[i]->DrawFunction();
    }
    MorseCharacterDisplay();
}

///////////////////////////////////////////////////////////////////////////////
// SPLASH SCREEN
///////////////////////////////////////////////////////////////////////////////

void Splash(){
    tft.clearScreen(RA8875_BLACK);

    tft.setTextColor(RA8875_MAGENTA);
    tft.setCursor(50, WINDOW_HEIGHT/ 10);
    tft.setFontScale(2);
    tft.print("Experimental Phoenix Code Base");

    tft.setFontScale(3);
    tft.setTextColor(RA8875_GREEN);
    tft.setCursor(WINDOW_WIDTH / 3 - 120, WINDOW_HEIGHT / 10 + 53);
    tft.print("T41-EP SDR Radio");

    tft.setFontScale(1);
    tft.setTextColor(RA8875_YELLOW);
    tft.setCursor(WINDOW_WIDTH / 2 - (2 * tft.getFontWidth() / 2), WINDOW_HEIGHT / 3);
    tft.print("By");
    tft.setFontScale(1);
    tft.setTextColor(RA8875_WHITE);
    tft.setCursor((WINDOW_WIDTH / 2) - (38 * tft.getFontWidth() / 2) + 0, WINDOW_HEIGHT / 4 + 70);
    tft.print("           Oliver King, KI3P");
}

static bool alreadyDrawn = false;
void DrawSplash(){
    if (alreadyDrawn) return;
    Splash();
    alreadyDrawn = true;
}

///////////////////////////////////////////////////////////////////////////////
// PARAMETER UPDATE SCREEN
///////////////////////////////////////////////////////////////////////////////
extern uint8_t oavfo;
extern int32_t oband;

void DrawParameter(void){
    // Update the array variables if the active VFO or band have changed:
    if ((oavfo != ED.activeVFO) || (oband != ED.currentBand[ED.activeVFO])){
        oavfo = ED.activeVFO;
        oband = ED.currentBand[ED.activeVFO];
        UpdateArrayVariables();
        redrawParameter = true;
    }
    if (redrawParameter){
        tft.fillRect(PaneNameBadge.x0, PaneNameBadge.y0, PaneNameBadge.width, PaneNameBadge.height, RA8875_BLACK);
        tft.drawRect(PaneNameBadge.x0, PaneNameBadge.y0, PaneNameBadge.width, PaneNameBadge.height, RA8875_RED);

        tft.setFontDefault();
        tft.setFontScale((enum RA8875tsize)0.5);
        tft.setCursor(PaneNameBadge.x0+5, PaneNameBadge.y0+5);
        tft.setTextColor(RA8875_WHITE);
        tft.print(primaryMenu[primaryMenuIndex].secondary[secondaryMenuIndex].label);
        tft.print(": ");
        tft.print(GetVariableValueAsString(primaryMenu[primaryMenuIndex].secondary[secondaryMenuIndex].varPam));
        redrawParameter = false;
    }
}
