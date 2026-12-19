#include "gtest/gtest.h"
#include "../src/PhoenixSketch/SDT.h"
#include "../src/PhoenixSketch/RFBoard_si5351.h"

extern Si5351 si5351;

// Mock control function for Si5351 address simulation
extern void Si5351_Mock_SetDeviceAddress(uint8_t addr);

TEST(RFHardwareState, StateStartInReceive){
    InitializeRFHardware();
    modeSM.state_id = ModeSm_StateId_SSB_RECEIVE;
    UpdateRFHardwareState();

    // RECEIVE STATE
    // We expect CLK0 and CLK1 to be enabled, and CLK2 to be disabled
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK0], 1);
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK1], 1);
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK2], 0);
    // CW is off
    EXPECT_EQ(getCWState(), 0); // CW off
    // RX mode
    EXPECT_EQ(getRXTXState(), 0); // RX
    // Cal feedback off
    EXPECT_EQ(getCalFeedbackState(), 0); // CAL_OFF
    // SSB mode
    EXPECT_EQ(getModulationState(), 1); // XMIT_SSB

    // BPF/XVTR/PA control states for receive mode
    EXPECT_EQ(GET_BIT(hardwareRegister, TXBPFBIT), 0); // TX BPF bypassed
    EXPECT_EQ(GET_BIT(hardwareRegister, RXBPFBIT), 1); // RX BPF selected
    EXPECT_EQ(GET_BIT(hardwareRegister, XVTRBIT), 0);  // XVTR selected (active low)
    EXPECT_EQ(GET_BIT(hardwareRegister, PA100WBIT), 0); // 100W PA bypassed
}

TEST(RFHardwareState, StateTransitionToSSBTransmit){
    InitializeRFHardware();
    modeSM.state_id = ModeSm_StateId_SSB_TRANSMIT;
    UpdateRFHardwareState();

    // SSB TRANSMIT STATE
    // We expect CLK0 and CLK1 to be enabled, and CLK2 to be disabled
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK0], 1);
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK1], 1);
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK2], 0);
    // CW is off
    EXPECT_EQ(getCWState(), 0); // CW off
    // TX mode
    EXPECT_EQ(getRXTXState(), 1); // TX
    // Cal feedback off
    EXPECT_EQ(getCalFeedbackState(), 0); // CAL_OFF
    // SSB mode
    EXPECT_EQ(getModulationState(), 1); // XMIT_SSB

    // BPF/XVTR/PA control states for SSB transmit mode
    EXPECT_EQ(GET_BIT(hardwareRegister, TXBPFBIT), 1); // TX BPF selected
    EXPECT_EQ(GET_BIT(hardwareRegister, RXBPFBIT), 0); // RX BPF bypassed
    EXPECT_EQ(GET_BIT(hardwareRegister, XVTRBIT), 1);  // XVTR bypassed
    EXPECT_EQ(GET_BIT(hardwareRegister, PA100WBIT), 0); // 100W PA bypassed
}

TEST(RFHardwareState, StateTransitionToCWSpace){
    Si5351_Mock_SetDeviceAddress(SI5351_DUAL_VFO_ADDR); // Simulate dual VFO hardware
    InitializeRFHardware();
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_SPACE;
    UpdateRFHardwareState();

    // CW TRANSMIT SPACE STATE
    // We expect CLK0 and CLK1 (RX VFO) to be disabled, CLK4/CLK5 (TX VFO) to be disabled, and CLK6 (CW VFO) to be enabled
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK0], 0);
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK1], 0);
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK6], 1);
    // CW is off
    EXPECT_EQ(getCWState(), 0); // CW off
    // TX mode
    EXPECT_EQ(getRXTXState(), 1); // TX
    // Cal feedback on (for power reduction during space)
    EXPECT_EQ(getCalFeedbackState(), 1); // CAL_ON
    // CW mode
    EXPECT_EQ(getModulationState(), 0); // XMIT_CW

    // BPF/XVTR/PA control states for CW transmit space mode
    EXPECT_EQ(GET_BIT(hardwareRegister, TXBPFBIT), 1); // TX BPF selected
    EXPECT_EQ(GET_BIT(hardwareRegister, RXBPFBIT), 0); // RX BPF bypassed
    EXPECT_EQ(GET_BIT(hardwareRegister, XVTRBIT), 1);  // XVTR bypassed
    EXPECT_EQ(GET_BIT(hardwareRegister, PA100WBIT), 0); // 100W PA bypassed
}

TEST(RFHardwareState, StateTransitionToCWMark){
    Si5351_Mock_SetDeviceAddress(SI5351_DUAL_VFO_ADDR); // Simulate dual VFO hardware
    InitializeRFHardware();
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_MARK;
    UpdateRFHardwareState();

    // CW TRANSMIT MARK STATE
    // We expect CLK0 and CLK1 (RX VFO) to be disabled, CLK4/CLK5 (TX VFO) to be disabled, and CLK6 (CW VFO) to be enabled
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK0], 0);
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK1], 0);
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK6], 1);
    // CW is on
    EXPECT_EQ(getCWState(), 1); // CW on
    // TX mode
    EXPECT_EQ(getRXTXState(), 1); // TX
    // Cal feedback off
    EXPECT_EQ(getCalFeedbackState(), 0); // CAL_OFF
    // CW mode
    EXPECT_EQ(getModulationState(), 0); // XMIT_CW

    // BPF/XVTR/PA control states for CW transmit mark mode
    EXPECT_EQ(GET_BIT(hardwareRegister, TXBPFBIT), 1); // TX BPF selected
    EXPECT_EQ(GET_BIT(hardwareRegister, RXBPFBIT), 0); // RX BPF bypassed
    EXPECT_EQ(GET_BIT(hardwareRegister, XVTRBIT), 1);  // XVTR bypassed
    EXPECT_EQ(GET_BIT(hardwareRegister, PA100WBIT), 0); // 100W PA bypassed
}

TEST(RFHardwareState, CWAttenuationOverrideReplacesPowerModel){
    InitializeRFHardware();
    modeSM.state_id = ModeSm_StateId_CW_RECEIVE;
    UpdateRFHardwareState();

    SetCWAttenuationOverride(12.5);
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_MARK;
    UpdateRFHardwareState();
    EXPECT_FLOAT_EQ(GetTXAttenuation(), 12.5);

    modeSM.state_id = ModeSm_StateId_CW_RECEIVE;
    UpdateRFHardwareState();
    SetCWAttenuationOverride(0);
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_MARK;
    UpdateRFHardwareState();
    EXPECT_FLOAT_EQ(GetTXAttenuation(), 0.0) << "0 dB is a valid override, not 'off'";

    // Cleared: the power setting decides again
    modeSM.state_id = ModeSm_StateId_CW_RECEIVE;
    UpdateRFHardwareState();
    SetCWAttenuationOverride(-1);
    bool pa;
    float32_t model = CalculateCWAttenuation(ED.powerOutCW[ED.currentBand[ED.activeVFO]], &pa);
    float32_t expected = ((model >= 0) && (model < 32)) ? model : ED.XAttenCW[ED.currentBand[ED.activeVFO]];
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_MARK;
    UpdateRFHardwareState();
    EXPECT_NEAR(GetTXAttenuation(), expected, 0.26);

    modeSM.state_id = ModeSm_StateId_CW_RECEIVE;
    UpdateRFHardwareState();
}

TEST(RFHardwareState, CWAttenuationOverrideAppliesFromSpaceToo){
    InitializeRFHardware();
    modeSM.state_id = ModeSm_StateId_CW_RECEIVE;
    UpdateRFHardwareState();

    SetCWAttenuationOverride(31.5);
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_SPACE;
    UpdateRFHardwareState();
    EXPECT_FLOAT_EQ(GetTXAttenuation(), 31.5);

    modeSM.state_id = ModeSm_StateId_CW_RECEIVE;
    UpdateRFHardwareState();
    SetCWAttenuationOverride(-1);
}

TEST(RFHardwareState, FrequenciesSetUponStateChange){
    // Set up the arrays
    ED.centerFreq_Hz[ED.activeVFO] = 7100000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 500L;
    int64_t rxtx = 7100000L - 500L - 192000L/4;

/*think about frequency control. How will this change as I switch between SSB mode and CW mode?
and between SSB receive and SSB transmit mode? it changes from state to state.
* CW/SSB Receive:  RXfreq = centerFreq_Hz - fineTuneFreq_Hz - SampleRate/4 (see Tune.cpp:98)
* SSB Transmit:    TXfreq = centerFreq_Hz - fineTuneFreq_Hz - SampleRate/4
* CW Transmit:     TXfreq = centerFreq_Hz - fineTuneFreq_Hz - SampleRate/4 -/+ CWToneOffset
*/

    InitializeRFHardware();
    modeSM.state_id = ModeSm_StateId_CW_RECEIVE;
    UpdateRFHardwareState();
    EXPECT_EQ(GetRXVFOFrequency(), 7100000L);
    EXPECT_EQ(ED.fineTuneFreq_Hz[ED.activeVFO], 500L);
    EXPECT_EQ(GetTXRXFreq_cHz(),rxtx*100);

}

///////////////////////////////////////////////////////////////////////////////////////////////////
// Tune State Machine Tests
///////////////////////////////////////////////////////////////////////////////////////////////////

TEST(RFHardwareState, TuneStateMachine_UpdateTuneStateFromSSBReceive) {
    si5351 = Si5351(); // Reset mock
    ResetVFOState(); // Reset VFO state for fresh frequency calculation
    ED.centerFreq_Hz[ED.activeVFO] = 7074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    SampleRate = SAMPLE_RATE_48K;

    modeSM.state_id = ModeSm_StateId_SSB_RECEIVE;
    UpdateTuneState();

    // Should set RX VFO frequency to centerFreq_Hz * 100
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK0], 707400000);
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK1], 707400000);
}

TEST(RFHardwareState, TuneStateMachine_UpdateTuneStateFromCWReceive) {
    si5351 = Si5351(); // Reset mock
    ResetVFOState(); // Reset VFO state for fresh frequency calculation
    ED.centerFreq_Hz[ED.activeVFO] = 7074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    SampleRate = SAMPLE_RATE_48K;

    modeSM.state_id = ModeSm_StateId_CW_RECEIVE;
    UpdateTuneState();

    // Should set RX VFO frequency to centerFreq_Hz * 100 (same as SSB receive)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK0], 707400000);
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK1], 707400000);
}

TEST(RFHardwareState, TuneStateMachine_UpdateTuneStateFromSSBTransmit) {
    SetDualVFOs(true);
    si5351 = Si5351(); // Reset mock
    ResetVFOState(); // Reset VFO state for fresh frequency calculation
    ED.centerFreq_Hz[ED.activeVFO] = 7074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    SampleRate = SAMPLE_RATE_48K;

    modeSM.state_id = ModeSm_StateId_SSB_TRANSMIT;
    UpdateTuneState();

    // Should set TX VFO frequency to GetTXRXFreq_cHz()
    // Calculation: 7074000 - 100 - 48000/4 = 7061900 Hz * 100 = 706190000 (see Tune.cpp:98)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK4], 706190000);
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK5], 706190000);
}

TEST(RFHardwareState, TuneStateMachine_UpdateTuneStateFromCWTransmitMark) {
    SetDualVFOs(true);
    si5351 = Si5351(); // Reset mock
    ED.centerFreq_Hz[ED.activeVFO] = 7074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_40M; // LSB
    ED.CWToneIndex = 3; // 750 Hz

    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_MARK;
    UpdateTuneState();

    // Should set CW VFO frequency to GetCWTXFreq_cHz()
    // GetTXRXFreq_cHz() = (7074000 - 100 - 12000) * 100 = 706190000 (see Tune.cpp:98)
    // GetCWTXFreq_cHz() = 706190000 - 75000 = 706115000 (LSB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK6], 706115000);
}

TEST(RFHardwareState, TuneStateMachine_UpdateTuneStateFromCWTransmitSpace) {
    SetDualVFOs(true);
    si5351 = Si5351(); // Reset mock
    ED.centerFreq_Hz[ED.activeVFO] = 14074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_20M; // USB
    ED.CWToneIndex = 3; // 750 Hz
    
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_SPACE;
    UpdateTuneState();
    
    // Should set CW VFO frequency to GetCWTXFreq_cHz()
    // GetTXRXFreq_cHz() = (14074000 - 100 - 12000) * 100 = 1406190000 (see Tune.cpp:98)
    // GetCWTXFreq_cHz() = 1406190000 + 75000 = 1406265000 (USB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK6], 1406265000);
}

TEST(RFHardwareState, TuneStateMachine_UpdateTuneStateFromCWTransmitDitMark) {
    SetDualVFOs(true);
    si5351 = Si5351(); // Reset mock
    ED.centerFreq_Hz[ED.activeVFO] = 7074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_40M; // LSB
    ED.CWToneIndex = 2; // 656.5 Hz
    
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_DIT_MARK;
    UpdateTuneState();
    
    // Should set CW VFO frequency to GetCWTXFreq_cHz()
    // GetTXRXFreq_cHz() = (7074000 - 100 - 12000) * 100 = 706190000 (see Tune.cpp:98)
    // GetCWTXFreq_cHz() = 706190000 - 65650 = 706124350 (LSB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK6], 706124350);
}

TEST(RFHardwareState, TuneStateMachine_UpdateTuneStateFromCWTransmitDahMark) {
    SetDualVFOs(true);
    si5351 = Si5351(); // Reset mock
    ED.centerFreq_Hz[ED.activeVFO] = 14074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 200L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_20M; // USB
    ED.CWToneIndex = 1; // 562.5 Hz
    
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_DAH_MARK;
    UpdateTuneState();
    
    // Should set CW VFO frequency to GetCWTXFreq_cHz()
    // GetTXRXFreq_cHz() = (14074000 - 200 - 12000) * 100 = 1406180000 (see Tune.cpp:98)
    // GetCWTXFreq_cHz() = 1406180000 + 56250 = 1406236250 (USB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK6], 1406236250);
}

TEST(RFHardwareState, TuneStateMachine_UpdateTuneStateFromCWTransmitKeyerSpace) {
    SetDualVFOs(true);
    si5351 = Si5351(); // Reset mock
    ED.centerFreq_Hz[ED.activeVFO] = 3574000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 50L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_80M; // LSB
    ED.CWToneIndex = 0; // 400 Hz
    
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_KEYER_SPACE;
    UpdateTuneState();
    
    // Should set CW VFO frequency to GetCWTXFreq_cHz()
    // GetTXRXFreq_cHz() = (3574000 - 50 - 12000) * 100 = 356195000 (see Tune.cpp:98)
    // GetCWTXFreq_cHz() = 356195000 - 40000 = 356155000 (LSB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK6], 356155000);
}

TEST(RFHardwareState, TuneStateMachine_UpdateTuneStateFromCWTransmitKeyerWait) {
    SetDualVFOs(true);
    si5351 = Si5351(); // Reset mock
    ED.centerFreq_Hz[ED.activeVFO] = 21074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = -50L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_15M; // USB
    ED.CWToneIndex = 4; // 843.75 Hz
    
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_KEYER_WAIT;
    UpdateTuneState();
    
    // Should set CW VFO frequency to GetCWTXFreq_cHz()
    // GetTXRXFreq_cHz() = (21074000 - (-50) - 12000) * 100 = 2106205000 (see Tune.cpp:98)
    // GetCWTXFreq_cHz() = 2106205000 + 84375 = 2106289375 (USB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK6], 2106289375);
}

TEST(RFHardwareState, TuneStateMachine_StateTransitionSequenceSSBToReceive) {
    SetDualVFOs(true);
    si5351 = Si5351(); // Reset mock
    ED.centerFreq_Hz[ED.activeVFO] = 14230000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    SampleRate = SAMPLE_RATE_48K;
    
    // Start in SSB receive
    modeSM.state_id = ModeSm_StateId_SSB_RECEIVE;
    UpdateTuneState();
    EXPECT_EQ(GetRXVFOFrequency(), 14230000);

    // Transition to SSB transmit
    modeSM.state_id = ModeSm_StateId_SSB_TRANSMIT;
    UpdateTuneState();
    // GetTXRXFreq_cHz() = (14230000 - 100 - 12000) * 100 = 1421790000 (see Tune.cpp:98)
    EXPECT_EQ(GetTXVFOFrequency(), 14217900);

    // Back to SSB receive
    modeSM.state_id = ModeSm_StateId_SSB_RECEIVE;
    UpdateTuneState();
    EXPECT_EQ(GetRXVFOFrequency(), 14230000);
}

TEST(RFHardwareState, TuneStateMachine_StateTransitionSequenceCWReceiveToTransmit) {
    SetDualVFOs(true);
    si5351 = Si5351(); // Reset mock
    ED.centerFreq_Hz[ED.activeVFO] = 7030000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 200L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_40M; // LSB
    ED.CWToneIndex = 3; // 750 Hz
    
    // Start in CW receive
    modeSM.state_id = ModeSm_StateId_CW_RECEIVE;
    UpdateTuneState();
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK0], 703000000);
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK1], 703000000);
    
    // Transition to CW transmit mark
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_MARK;
    UpdateTuneState();
    // GetTXRXFreq_cHz() = (7030000 - 200 - 12000) * 100 = 701780000 (see Tune.cpp:98)
    // GetCWTXFreq_cHz() = 701780000 - 75000 = 701705000 (LSB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK6], 701705000);

    // Transition to CW transmit space
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_SPACE;
    UpdateTuneState();
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK6], 701705000);
    
    // Back to CW receive
    modeSM.state_id = ModeSm_StateId_CW_RECEIVE;
    UpdateTuneState();
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK0], 703000000);
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK1], 703000000);
}

TEST(RFHardwareState, TuneStateMachine_DifferentSampleRates) {
    SetDualVFOs(true);
    si5351 = Si5351(); // Reset mock
    ED.centerFreq_Hz[ED.activeVFO] = 14074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    
    // Test with 192kHz sample rate
    SampleRate = SAMPLE_RATE_192K;
    modeSM.state_id = ModeSm_StateId_SSB_TRANSMIT;
    UpdateTuneState();
    // GetTXRXFreq_cHz() = (14074000 - 100 - 192000/4) * 100 = (14073900 - 48000) * 100 = 1402590000 (see Tune.cpp:98)
    EXPECT_EQ(GetTXVFOFrequency(), 14025900);

    // Test with 96kHz sample rate
    SampleRate = SAMPLE_RATE_96K;
    UpdateTuneState();
    // GetTXRXFreq_cHz() = (14074000 - 100 - 96000/4) * 100 = (14073900 - 24000) * 100 = 1404990000 (see Tune.cpp:98)
    EXPECT_EQ(GetTXVFOFrequency(), 14049900);

    // Test with 48kHz sample rate
    SampleRate = SAMPLE_RATE_48K;
    UpdateTuneState();
    // GetTXRXFreq_cHz() = (14074000 - 100 - 48000/4) * 100 = (14073900 - 12000) * 100 = 1406190000 (see Tune.cpp:98)
    EXPECT_EQ(GetTXVFOFrequency(), 14061900);
}

// ================== SHARED PLLB TESTS ==================
// On dual-VFO boards the TX quadrature outputs (CLK4/CLK5) and the CW output (CLK6)
// both run from PLLB. Setting CLK6 retunes PLLB, and both VFO setters cache their
// last frequency, so moving between CW and SSB transmit without retuning must still
// leave PLLB where the output in use needs it.

extern int32_t EvenDivisor(int64_t freq2_Hz);

// The TX outputs divide PLLB by EvenDivisor(f), so PLLB must be exactly f times that
static void ExpectPLLBTunedForTX(void){
    uint64_t tx_cHz = GetTXRXFreq_cHz();
    EXPECT_EQ(si5351.pllb_freq, tx_cHz * EvenDivisor(tx_cHz / SI5351_FREQ_MULT));
}

// CLK6 is an integer-only divider, so PLLB must be an even multiple of the CW frequency
static void ExpectPLLBTunedForCW(void){
    uint64_t cw_cHz = GetCWTXFreq_cHz();
    EXPECT_EQ(si5351.pllb_freq % cw_cHz, 0u);
    EXPECT_EQ((si5351.pllb_freq / cw_cHz) % 2, 0u);
}

static void SetUpSharedPLLBTest(void){
    SetDualVFOs(true);
    si5351 = Si5351(); // Reset mock
    si5351.reset();
    ResetVFOState();
    InitRXVFO();  // CLK0/CLK1 on PLLA
    InitTXVFO();  // CLK4/CLK5 on PLLB
    InitCWVFO();  // CLK6 on PLLB
    SampleRate = SAMPLE_RATE_192K;
    ED.centerFreq_Hz[ED.activeVFO] = 14248000L; // TX at 14.200 MHz
    ED.fineTuneFreq_Hz[ED.activeVFO] = 0;
    ED.currentBand[ED.activeVFO] = BAND_20M;
    ED.CWToneIndex = 3;
}

// The power calibration sequence on one band: an earlier SSB transmission primes the
// TX VFO cache, steps 1-3 transmit CW, and step 4 transmits SSB at the same frequency
TEST(RFHardwareState, SharedPLLB_SSBAfterCWAtSameFrequencyRetunesPLLB) {
    SetUpSharedPLLBTest();

    modeSM.state_id = ModeSm_StateId_SSB_TRANSMIT;
    UpdateTuneState();
    ExpectPLLBTunedForTX();

    modeSM.state_id = ModeSm_StateId_CALIBRATE_POWER_MARK;
    UpdateTuneState();
    ExpectPLLBTunedForCW();

    uint8_t resets = si5351.pll_reset_calls[SI5351_PLLB];
    modeSM.state_id = ModeSm_StateId_CALIBRATE_OFFSET_MARK;
    UpdateTuneState();
    ExpectPLLBTunedForTX();
    // The full reprogram ends with a PLL reset to realign the I and Q outputs
    EXPECT_GT(si5351.pll_reset_calls[SI5351_PLLB], resets);
}

TEST(RFHardwareState, SharedPLLB_CWAfterSSBAtSameFrequencyRetunesPLLB) {
    SetUpSharedPLLBTest();

    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_MARK;
    UpdateTuneState();
    ExpectPLLBTunedForCW();

    modeSM.state_id = ModeSm_StateId_SSB_TRANSMIT;
    UpdateTuneState();
    ExpectPLLBTunedForTX();

    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_MARK;
    UpdateTuneState();
    ExpectPLLBTunedForCW();
}

// Staying in one mode must not cause redundant Si5351 writes
TEST(RFHardwareState, SharedPLLB_RepeatedSSBTransmitDoesNotReprogram) {
    SetUpSharedPLLBTest();

    modeSM.state_id = ModeSm_StateId_SSB_TRANSMIT;
    UpdateTuneState();
    uint8_t resets = si5351.pll_reset_calls[SI5351_PLLB];
    modeSM.state_id = ModeSm_StateId_SSB_RECEIVE;
    UpdateTuneState();
    modeSM.state_id = ModeSm_StateId_SSB_TRANSMIT;
    UpdateTuneState();
    EXPECT_EQ(si5351.pll_reset_calls[SI5351_PLLB], resets);
    ExpectPLLBTunedForTX();
}

// ================== BUFFER LOGGING TESTS ==================

TEST(RFHardwareState, BufferLogsSSBVFOStateChanges) {
    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Test EnableRXVFOOutput - should call SET_BIT which includes buffer_add()
    EnableRXVFOOutput();

    // Verify buffer has one entry
    EXPECT_EQ(buffer.count, 1);
    EXPECT_EQ(buffer.head, 1);

    // Verify the register value was logged
    EXPECT_EQ(buffer.entries[0].register_value, hardwareRegister);

    // Test DisableRXVFOOutput - should call CLEAR_BIT which includes buffer_add()
    DisableRXVFOOutput();

    // Verify buffer has two entries
    EXPECT_EQ(buffer.count, 2);
    EXPECT_EQ(buffer.head, 2);

    // Verify the register values are different
    EXPECT_NE(buffer.entries[0].register_value, buffer.entries[1].register_value);

    // Verify timestamps are increasing
    EXPECT_LE(buffer.entries[0].timestamp, buffer.entries[1].timestamp);
}

TEST(RFHardwareState, BufferLogsCWVFOStateChanges) {
    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Test EnableCWVFOOutput
    EnableCWVFOOutput();

    // Verify buffer has one entry
    EXPECT_EQ(buffer.count, 1);

    // Test DisableCWVFOOutput
    DisableCWVFOOutput();

    // Verify buffer has two entries with different register values
    EXPECT_EQ(buffer.count, 2);
    EXPECT_NE(buffer.entries[0].register_value, buffer.entries[1].register_value);
}

TEST(RFHardwareState, BufferLogsCWOnOffChanges) {
    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Test CWon
    CWon();

    // Verify buffer has one entry
    EXPECT_EQ(buffer.count, 1);

    uint32_t register_after_on = buffer.entries[0].register_value;

    // Test CWoff
    CWoff();

    // Verify buffer has two entries
    EXPECT_EQ(buffer.count, 2);

    // Verify the register values are different
    EXPECT_NE(register_after_on, buffer.entries[1].register_value);

    // Verify timestamps are increasing
    EXPECT_LE(buffer.entries[0].timestamp, buffer.entries[1].timestamp);
}

TEST(RFHardwareState, BufferLogsModulationChanges) {
    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Test SelectTXSSBModulation
    SelectTXSSBModulation();

    // Verify buffer has one entry
    EXPECT_EQ(buffer.count, 1);

    // Test SelectTXCWModulation
    SelectTXCWModulation();

    // Verify buffer has two entries with different register values
    EXPECT_EQ(buffer.count, 2);
    EXPECT_NE(buffer.entries[0].register_value, buffer.entries[1].register_value);
}

TEST(RFHardwareState, BufferLogsCalFeedbackChanges) {
    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Test EnableCalFeedback
    EnableCalFeedback();

    // Verify buffer has one entry
    EXPECT_EQ(buffer.count, 1);

    // Test DisableCalFeedback
    DisableCalFeedback();

    // Verify buffer has two entries with different register values
    EXPECT_EQ(buffer.count, 2);
    EXPECT_NE(buffer.entries[0].register_value, buffer.entries[1].register_value);
}

TEST(RFHardwareState, BufferLogsRXTXModeChanges) {
    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Test SelectTXMode
    SelectTXMode();

    // Verify buffer has one entry
    EXPECT_EQ(buffer.count, 1);

    // Test SelectRXMode
    SelectRXMode();

    // Verify buffer has two entries with different register values
    EXPECT_EQ(buffer.count, 2);
    EXPECT_NE(buffer.entries[0].register_value, buffer.entries[1].register_value);
}

TEST(RFHardwareState, BufferLogsAttenuatorChanges) {
    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Create RX attenuator (this should log register changes via SET_RF_GPA_RXATT macro)
    RXAttenuatorCreate(10.0);

    // Verify buffer has entries (creation may involve multiple register operations)
    EXPECT_GT(buffer.count, 0);

    size_t initial_count = buffer.count;

    // Change RX attenuation value
    SetRXAttenuation(20.0);

    // Verify buffer count increased
    EXPECT_GT(buffer.count, initial_count);

    // Create TX attenuator (this should log register changes via SET_RF_GPB_TXATT macro)
    size_t count_before_tx = buffer.count;
    TXAttenuatorCreate(15.0);

    // Verify buffer count increased
    EXPECT_GT(buffer.count, count_before_tx);

    // Change TX attenuation value
    size_t count_before_set_tx = buffer.count;
    SetTXAttenuation(25.0);

    // Verify buffer count increased
    EXPECT_GT(buffer.count, count_before_set_tx);
}

TEST(RFHardwareState, BufferLogsSequentialOperations) {
    // Initialize timing and buffer
    StartMillis();

    // Record the initial buffer count
    size_t initial_count = buffer.count;

    // Perform a simple sequence of operations
    EnableRXVFOOutput();
    DisableRXVFOOutput();

    // Verify we have at least 2 new entries
    EXPECT_GE(buffer.count, initial_count + 2);

    // Verify that buffer functionality is working by checking the count increased
    // This is a simple test that doesn't rely on complex buffer indexing
    EXPECT_GT(buffer.count, initial_count);
}

///////////////////////////////////////////////////////////////////////////////////////////////////
// Single VFO Tests (dualVFO = false)
// In single VFO mode:
// - TX SSB uses CLK0/CLK1 (RX VFO) instead of CLK4/CLK5 (TX VFO)
// - CW uses CLK2 instead of CLK6
///////////////////////////////////////////////////////////////////////////////////////////////////

TEST(RFHardwareState, SingleVFO_StateTransitionToCWSpace){
    Si5351_Mock_SetDeviceAddress(SI5351_BUS_BASE_ADDR); // Simulate single VFO hardware
    si5351 = Si5351(); // Reset mock
    InitializeRFHardware();
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_SPACE;
    UpdateRFHardwareState();

    // CW TRANSMIT SPACE STATE (Single VFO)
    // We expect CLK0 and CLK1 (RX VFO) to be disabled, and CLK2 (CW single VFO) to be enabled
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK0], 0);
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK1], 0);
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK2], 1); // CLK2 for single VFO CW
    // CW is off (space)
    EXPECT_EQ(getCWState(), 0); // CW off
    // TX mode
    EXPECT_EQ(getRXTXState(), 1); // TX
    // Cal feedback on (for power reduction during space)
    EXPECT_EQ(getCalFeedbackState(), 1); // CAL_ON
    // CW mode
    EXPECT_EQ(getModulationState(), 0); // XMIT_CW

    // BPF/XVTR/PA control states for CW transmit space mode
    EXPECT_EQ(GET_BIT(hardwareRegister, TXBPFBIT), 1); // TX BPF selected
    EXPECT_EQ(GET_BIT(hardwareRegister, RXBPFBIT), 0); // RX BPF bypassed
    EXPECT_EQ(GET_BIT(hardwareRegister, XVTRBIT), 1);  // XVTR bypassed
    EXPECT_EQ(GET_BIT(hardwareRegister, PA100WBIT), 0); // 100W PA bypassed
}

TEST(RFHardwareState, SingleVFO_StateTransitionToCWMark){
    Si5351_Mock_SetDeviceAddress(SI5351_BUS_BASE_ADDR); // Simulate single VFO hardware
    si5351 = Si5351(); // Reset mock
    InitializeRFHardware();
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_MARK;
    UpdateRFHardwareState();

    // CW TRANSMIT MARK STATE (Single VFO)
    // We expect CLK0 and CLK1 (RX VFO) to be disabled, and CLK2 (CW single VFO) to be enabled
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK0], 0);
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK1], 0);
    EXPECT_EQ(si5351.output_enable_calls[SI5351_CLK2], 1); // CLK2 for single VFO CW
    // CW is on (mark)
    EXPECT_EQ(getCWState(), 1); // CW on
    // TX mode
    EXPECT_EQ(getRXTXState(), 1); // TX
    // Cal feedback off
    EXPECT_EQ(getCalFeedbackState(), 0); // CAL_OFF
    // CW mode
    EXPECT_EQ(getModulationState(), 0); // XMIT_CW

    // BPF/XVTR/PA control states for CW transmit mark mode
    EXPECT_EQ(GET_BIT(hardwareRegister, TXBPFBIT), 1); // TX BPF selected
    EXPECT_EQ(GET_BIT(hardwareRegister, RXBPFBIT), 0); // RX BPF bypassed
    EXPECT_EQ(GET_BIT(hardwareRegister, XVTRBIT), 1);  // XVTR bypassed
    EXPECT_EQ(GET_BIT(hardwareRegister, PA100WBIT), 0); // 100W PA bypassed
}

TEST(RFHardwareState, SingleVFO_TuneStateMachine_SSBTransmit) {
    SetDualVFOs(false);
    si5351 = Si5351(); // Reset mock
    ResetVFOState(); // Reset VFO state for fresh frequency calculation
    ED.centerFreq_Hz[ED.activeVFO] = 7074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    SampleRate = SAMPLE_RATE_48K;

    modeSM.state_id = ModeSm_StateId_SSB_TRANSMIT;
    UpdateTuneState();

    // In single VFO mode, TX uses RX VFO (CLK0/CLK1) instead of TX VFO (CLK4/CLK5)
    // Calculation: 7074000 - 100 - 48000/4 = 7061900 Hz * 100 = 706190000
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK0], 706190000);
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK1], 706190000);
}

TEST(RFHardwareState, SingleVFO_TuneStateMachine_CWTransmitMark) {
    SetDualVFOs(false);
    si5351 = Si5351(); // Reset mock
    ResetVFOState();
    ED.centerFreq_Hz[ED.activeVFO] = 7074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_40M; // LSB
    ED.CWToneIndex = 3; // 750 Hz

    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_MARK;
    UpdateTuneState();

    // In single VFO mode, CW uses CLK2 instead of CLK6
    // GetTXRXFreq_cHz() = (7074000 - 100 - 12000) * 100 = 706190000
    // GetCWTXFreq_cHz() = 706190000 - 75000 = 706115000 (LSB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK2], 706115000);
}

TEST(RFHardwareState, SingleVFO_TuneStateMachine_CWTransmitSpace) {
    SetDualVFOs(false);
    si5351 = Si5351(); // Reset mock
    ResetVFOState();
    ED.centerFreq_Hz[ED.activeVFO] = 14074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_20M; // USB
    ED.CWToneIndex = 3; // 750 Hz

    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_SPACE;
    UpdateTuneState();

    // In single VFO mode, CW uses CLK2 instead of CLK6
    // GetTXRXFreq_cHz() = (14074000 - 100 - 12000) * 100 = 1406190000
    // GetCWTXFreq_cHz() = 1406190000 + 75000 = 1406265000 (USB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK2], 1406265000);
}

TEST(RFHardwareState, SingleVFO_TuneStateMachine_CWTransmitDitMark) {
    SetDualVFOs(false);
    si5351 = Si5351(); // Reset mock
    ResetVFOState();
    ED.centerFreq_Hz[ED.activeVFO] = 7074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_40M; // LSB
    ED.CWToneIndex = 2; // 656.5 Hz

    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_DIT_MARK;
    UpdateTuneState();

    // In single VFO mode, CW uses CLK2 instead of CLK6
    // GetTXRXFreq_cHz() = (7074000 - 100 - 12000) * 100 = 706190000
    // GetCWTXFreq_cHz() = 706190000 - 65650 = 706124350 (LSB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK2], 706124350);
}

TEST(RFHardwareState, SingleVFO_TuneStateMachine_CWTransmitDahMark) {
    SetDualVFOs(false);
    si5351 = Si5351(); // Reset mock
    ResetVFOState();
    ED.centerFreq_Hz[ED.activeVFO] = 14074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 200L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_20M; // USB
    ED.CWToneIndex = 1; // 562.5 Hz

    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_DAH_MARK;
    UpdateTuneState();

    // In single VFO mode, CW uses CLK2 instead of CLK6
    // GetTXRXFreq_cHz() = (14074000 - 200 - 12000) * 100 = 1406180000
    // GetCWTXFreq_cHz() = 1406180000 + 56250 = 1406236250 (USB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK2], 1406236250);
}

TEST(RFHardwareState, SingleVFO_TuneStateMachine_CWTransmitKeyerSpace) {
    SetDualVFOs(false);
    si5351 = Si5351(); // Reset mock
    ResetVFOState();
    ED.centerFreq_Hz[ED.activeVFO] = 3574000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 50L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_80M; // LSB
    ED.CWToneIndex = 0; // 400 Hz

    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_KEYER_SPACE;
    UpdateTuneState();

    // In single VFO mode, CW uses CLK2 instead of CLK6
    // GetTXRXFreq_cHz() = (3574000 - 50 - 12000) * 100 = 356195000
    // GetCWTXFreq_cHz() = 356195000 - 40000 = 356155000 (LSB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK2], 356155000);
}

TEST(RFHardwareState, SingleVFO_TuneStateMachine_CWTransmitKeyerWait) {
    SetDualVFOs(false);
    si5351 = Si5351(); // Reset mock
    ResetVFOState();
    ED.centerFreq_Hz[ED.activeVFO] = 21074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = -50L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_15M; // USB
    ED.CWToneIndex = 4; // 843.75 Hz

    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_KEYER_WAIT;
    UpdateTuneState();

    // In single VFO mode, CW uses CLK2 instead of CLK6
    // GetTXRXFreq_cHz() = (21074000 - (-50) - 12000) * 100 = 2106205000
    // GetCWTXFreq_cHz() = 2106205000 + 84375 = 2106289375 (USB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK2], 2106289375);
}

TEST(RFHardwareState, SingleVFO_StateTransitionSequenceSSBToReceive) {
    SetDualVFOs(false);
    si5351 = Si5351(); // Reset mock
    ResetVFOState();
    ED.centerFreq_Hz[ED.activeVFO] = 14230000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;
    SampleRate = SAMPLE_RATE_48K;

    // Start in SSB receive
    modeSM.state_id = ModeSm_StateId_SSB_RECEIVE;
    UpdateTuneState();
    EXPECT_EQ(GetRXVFOFrequency(), 14230000);

    // Transition to SSB transmit - in single VFO mode, RX VFO is used for TX
    modeSM.state_id = ModeSm_StateId_SSB_TRANSMIT;
    UpdateTuneState();
    // GetTXRXFreq_cHz() = (14230000 - 100 - 12000) * 100 = 1421790000
    // In single VFO mode, GetTXVFOFrequency returns RX VFO frequency
    EXPECT_EQ(GetRXVFOFrequency(), 14217900);

    // Back to SSB receive
    modeSM.state_id = ModeSm_StateId_SSB_RECEIVE;
    UpdateTuneState();
    EXPECT_EQ(GetRXVFOFrequency(), 14230000);
}

TEST(RFHardwareState, SingleVFO_StateTransitionSequenceCWReceiveToTransmit) {
    SetDualVFOs(false);
    si5351 = Si5351(); // Reset mock
    ResetVFOState();
    ED.centerFreq_Hz[ED.activeVFO] = 7030000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 200L;
    SampleRate = SAMPLE_RATE_48K;
    ED.currentBand[ED.activeVFO] = BAND_40M; // LSB
    ED.CWToneIndex = 3; // 750 Hz

    // Start in CW receive
    modeSM.state_id = ModeSm_StateId_CW_RECEIVE;
    UpdateTuneState();
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK0], 703000000);
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK1], 703000000);

    // Transition to CW transmit mark - uses CLK2 in single VFO mode
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_MARK;
    UpdateTuneState();
    // GetTXRXFreq_cHz() = (7030000 - 200 - 12000) * 100 = 701780000
    // GetCWTXFreq_cHz() = 701780000 - 75000 = 701705000 (LSB)
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK2], 701705000);

    // Transition to CW transmit space
    modeSM.state_id = ModeSm_StateId_CW_TRANSMIT_SPACE;
    UpdateTuneState();
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK2], 701705000);

    // Back to CW receive
    modeSM.state_id = ModeSm_StateId_CW_RECEIVE;
    UpdateTuneState();
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK0], 703000000);
    EXPECT_EQ(si5351.clk_freq[SI5351_CLK1], 703000000);
}

TEST(RFHardwareState, SingleVFO_DifferentSampleRates) {
    SetDualVFOs(false);
    si5351 = Si5351(); // Reset mock
    ResetVFOState();
    ED.centerFreq_Hz[ED.activeVFO] = 14074000L;
    ED.fineTuneFreq_Hz[ED.activeVFO] = 100L;

    // Test with 192kHz sample rate
    SampleRate = SAMPLE_RATE_192K;
    modeSM.state_id = ModeSm_StateId_SSB_TRANSMIT;
    UpdateTuneState();
    // GetTXRXFreq_cHz() = (14074000 - 100 - 192000/4) * 100 = (14073900 - 48000) * 100 = 1402590000
    // In single VFO mode, this is on RX VFO
    EXPECT_EQ(GetRXVFOFrequency(), 14025900);

    // Test with 96kHz sample rate
    SampleRate = SAMPLE_RATE_96K;
    UpdateTuneState();
    // GetTXRXFreq_cHz() = (14074000 - 100 - 96000/4) * 100 = (14073900 - 24000) * 100 = 1404990000
    EXPECT_EQ(GetRXVFOFrequency(), 14049900);

    // Test with 48kHz sample rate
    SampleRate = SAMPLE_RATE_48K;
    UpdateTuneState();
    // GetTXRXFreq_cHz() = (14074000 - 100 - 48000/4) * 100 = (14073900 - 12000) * 100 = 1406190000
    EXPECT_EQ(GetRXVFOFrequency(), 14061900);
}

TEST(RFHardwareState, SingleVFO_BufferLogsCWVFOStateChanges) {
    SetDualVFOs(false);
    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Test EnableCWVFOOutput - in single VFO mode uses CLK2
    EnableCWVFOOutput();

    // Verify buffer has one entry
    EXPECT_EQ(buffer.count, 1);

    // Test DisableCWVFOOutput
    DisableCWVFOOutput();

    // Verify buffer has two entries with different register values
    EXPECT_EQ(buffer.count, 2);
    EXPECT_NE(buffer.entries[0].register_value, buffer.entries[1].register_value);
}
/**
 * Regression: a 20.0 W setting (the menu maximum, equal to the default 20W->100W
 * threshold) must keep the 100 W PA bypassed in SSB and CW transmit. Previously it
 * switched in the 100 W PA, giving 0 W on radios without one.
 */
TEST(RFHardwareState, MaxMenuPowerKeeps100WPABypassed){
    int32_t band = ED.currentBand[ED.activeVFO];
    float32_t savedSSB = ED.powerOutSSB[band];
    float32_t savedCW = ED.powerOutCW[band];
    float32_t savedThreshold = ED.PowerCal_20W_to_100W_threshold_W;
    ED.PowerCal_20W_to_100W_threshold_W = 20.0f;
    ED.powerOutSSB[band] = 20.0f;
    ED.powerOutCW[band] = 20.0f;

    for (auto st : {ModeSm_StateId_SSB_TRANSMIT, ModeSm_StateId_CW_TRANSMIT_MARK}){
        Si5351_Mock_SetDeviceAddress(SI5351_DUAL_VFO_ADDR);
        InitializeRFHardware();
        ED.PA100Wactive = true; // must be recomputed on entry to transmit
        modeSM.state_id = st;
        UpdateRFHardwareState();
        EXPECT_FALSE(ED.PA100Wactive) << "state " << st;
        EXPECT_EQ(GET_BIT(hardwareRegister, PA100WBIT), 0) << "state " << st;
    }

    ED.powerOutSSB[band] = savedSSB;
    ED.powerOutCW[band] = savedCW;
    ED.PowerCal_20W_to_100W_threshold_W = savedThreshold;
    ED.PA100Wactive = false;
}

// On a dual-VFO radio in SSB transmit the receive VFO runs the receiver on its third
// harmonic, tuned Fs/4 above the carrier, so that the receiver's own I/Q image of the
// transmitted signal falls outside the displayed transmit spectrum.
TEST(RFHardwareState, SSBTransmitTunesTheReceiverThirdHarmonicFs4AboveTheCarrier){
    InitializeRFHardware();
    SetDualVFOs(true);
    modeSM.state_id = ModeSm_StateId_SSB_TRANSMIT;
    UpdateRFHardwareState();
    UpdateTuneState();

    int64_t carrier_cHz = GetTXRXFreq_cHz();
    int64_t expected_cHz = (carrier_cHz + 100*(int64_t)(SR[SampleRate].rate/4))/3;
    EXPECT_EQ(GetRXVFOFrequency(), expected_cHz/100);
    // Third harmonic within a few Hz of carrier + Fs/4 (integer division rounding)
    EXPECT_NEAR((double)(3*GetRXVFOFrequency()),
                (double)(carrier_cHz/100 + SR[SampleRate].rate/4), 3.0);

    modeSM.state_id = ModeSm_StateId_SSB_RECEIVE;
    UpdateRFHardwareState();
}
