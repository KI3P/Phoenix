#include "gtest/gtest.h"

#include "../src/PhoenixSketch/SDT.h"
#include "SWRTestMode.h"
#include "../src/PhoenixSketch/LPFBoard.h"

// Helper functions to access the internal register state (defined in LPFBoard.cpp)
uint16_t GetLPFRegister() {
    return GetLPFRegisterState();
}

void SetLPFRegister(uint16_t value) {
    SetLPFRegisterState(value);
}

class LPFBoardTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Reset register to a known state before each test
        SetLPFRegister(0x0000);
    }

    void TearDown() override {
        // Clean up after each test
        SetLPFRegister(0x0000);
    }
};

// ================== BIT MANIPULATION MACRO TESTS ==================

TEST_F(LPFBoardTest, SetBitMacro) {
    uint16_t testReg = 0x0000;

    // Test setting individual bits
    SET_BIT(testReg, 0);
    EXPECT_EQ(testReg, 0x0001);

    SET_BIT(testReg, 3);
    EXPECT_EQ(testReg, 0x0009);

    SET_BIT(testReg, 15);
    EXPECT_EQ(testReg, 0x8009);

    // Test setting already set bit (should remain set)
    SET_BIT(testReg, 0);
    EXPECT_EQ(testReg, 0x8009);
}

TEST_F(LPFBoardTest, ClearBitMacro) {
    uint16_t testReg = 0xFFFF;

    // Test clearing individual bits
    CLEAR_BIT(testReg, 0);
    EXPECT_EQ(testReg, 0xFFFE);

    CLEAR_BIT(testReg, 8);
    EXPECT_EQ(testReg, 0xFEFE);

    CLEAR_BIT(testReg, 15);
    EXPECT_EQ(testReg, 0x7EFE);

    // Test clearing already cleared bit (should remain cleared)
    CLEAR_BIT(testReg, 0);
    EXPECT_EQ(testReg, 0x7EFE);
}

TEST_F(LPFBoardTest, GetBitMacro) {
    uint16_t testReg = 0x8009; // Binary: 1000000000001001

    // Test getting set bits
    EXPECT_EQ(GET_BIT(testReg, 0), 1);
    EXPECT_EQ(GET_BIT(testReg, 3), 1);
    EXPECT_EQ(GET_BIT(testReg, 15), 1);

    // Test getting cleared bits
    EXPECT_EQ(GET_BIT(testReg, 1), 0);
    EXPECT_EQ(GET_BIT(testReg, 2), 0);
    EXPECT_EQ(GET_BIT(testReg, 7), 0);
}

TEST_F(LPFBoardTest, ToggleBitMacro) {
    uint16_t testReg = 0x0000;

    // Test toggling bits from 0 to 1
    TOGGLE_BIT(testReg, 0);
    EXPECT_EQ(testReg, 0x0001);

    TOGGLE_BIT(testReg, 3);
    EXPECT_EQ(testReg, 0x0009);

    // Test toggling bits from 1 to 0
    TOGGLE_BIT(testReg, 0);
    EXPECT_EQ(testReg, 0x0008);

    TOGGLE_BIT(testReg, 3);
    EXPECT_EQ(testReg, 0x0000);
}

// ================== BPF CONTROL FUNCTION TESTS ==================

TEST_F(LPFBoardTest, TXSelectBPF) {
    // Start with cleared register
    SetLPFRegister(0x0000);

    TXSelectBPF();

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(GET_BIT(result, TXBPFBIT), 1);
    EXPECT_EQ(result & (1 << TXBPFBIT), 1 << TXBPFBIT);
}

TEST_F(LPFBoardTest, TXBypassBPF) {
    // Start with TX BPF bit set
    SetLPFRegister(1 << TXBPFBIT);

    TXBypassBPF();

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(GET_BIT(result, TXBPFBIT), 0);
    EXPECT_EQ(result & (1 << TXBPFBIT), 0);
}

TEST_F(LPFBoardTest, RXSelectBPF) {
    // Start with cleared register
    SetLPFRegister(0x0000);

    RXSelectBPF();

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(GET_BIT(result, RXBPFBIT), 1);
    EXPECT_EQ(result & (1 << RXBPFBIT), 1 << RXBPFBIT);
}

TEST_F(LPFBoardTest, RXBypassBPF) {
    // Start with RX BPF bit set
    SetLPFRegister(1 << RXBPFBIT);

    RXBypassBPF();

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(GET_BIT(result, RXBPFBIT), 0);
    EXPECT_EQ(result & (1 << RXBPFBIT), 0);
}

TEST_F(LPFBoardTest, BPFControlIndependence) {
    // Test that TX and RX BPF controls don't interfere with each other
    SetLPFRegister(0x0000);

    TXSelectBPF();
    RXSelectBPF();

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(GET_BIT(result, TXBPFBIT), 1);
    EXPECT_EQ(GET_BIT(result, RXBPFBIT), 1);

    TXBypassBPF();
    result = GetLPFRegister();
    EXPECT_EQ(GET_BIT(result, TXBPFBIT), 0);
    EXPECT_EQ(GET_BIT(result, RXBPFBIT), 1); // RX should remain set
}

// ================== XVTR CONTROL FUNCTION TESTS ==================

TEST_F(LPFBoardTest, SelectXVTR) {
    // XVTR is active low, so selecting should clear the bit
    SetLPFRegister(0xFFFF); // Start with all bits set

    SelectXVTR();

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(GET_BIT(result, XVTRBIT), 0);
    EXPECT_EQ(result & (1 << XVTRBIT), 0);
}

TEST_F(LPFBoardTest, BypassXVTR) {
    // Bypassing XVTR should set the bit (inactive high)
    SetLPFRegister(0x0000);

    BypassXVTR();

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(GET_BIT(result, XVTRBIT), 1);
    EXPECT_EQ(result & (1 << XVTRBIT), 1 << XVTRBIT);
}

TEST_F(LPFBoardTest, XVTRControlToggle) {
    // Test toggling XVTR control
    SetLPFRegister(0x0000);

    BypassXVTR();
    EXPECT_EQ(GET_BIT(GetLPFRegister(), XVTRBIT), 1);

    SelectXVTR();
    EXPECT_EQ(GET_BIT(GetLPFRegister(), XVTRBIT), 0);
}

// ================== 100W PA CONTROL FUNCTION TESTS ==================

TEST_F(LPFBoardTest, Select100WPA) {
    SetLPFRegister(0x0000);

    Select100WPA();

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(GET_BIT(result, PA100WBIT), 1);
    EXPECT_EQ(result & (1 << PA100WBIT), 1 << PA100WBIT);
}

TEST_F(LPFBoardTest, Bypass100WPA) {
    SetLPFRegister(1 << PA100WBIT); // Start with 100W PA bit set

    Bypass100WPA();

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(GET_BIT(result, PA100WBIT), 0);
    EXPECT_EQ(result & (1 << PA100WBIT), 0);
}

// ================== LPF BAND SELECTION TESTS ==================

TEST_F(LPFBoardTest, SelectLPFBand160M) {
    SetLPFRegister(0xFFFF);

    SelectLPFBand(BAND_160M);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F; // Lower 4 bits
    EXPECT_EQ(bandBits, BAND_160M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBand80M) {
    SetLPFRegister(0xFFFF);

    SelectLPFBand(BAND_80M);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;
    EXPECT_EQ(bandBits, BAND_80M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBand40M) {
    SetLPFRegister(0xFFFF);

    SelectLPFBand(BAND_40M);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;
    EXPECT_EQ(bandBits, BAND_40M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBand20M) {
    SetLPFRegister(0xFFFF);

    SelectLPFBand(BAND_20M);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;
    EXPECT_EQ(bandBits, BAND_20M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBand10M) {
    SetLPFRegister(0xFFFF);

    SelectLPFBand(BAND_10M);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;
    EXPECT_EQ(bandBits, BAND_10M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBand6M) {
    SetLPFRegister(0xFFFF);

    SelectLPFBand(BAND_6M);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;
    EXPECT_EQ(bandBits, BAND_6M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBandInvalidDefaultsToNF) {
    SetLPFRegister(0x0000);

    SelectLPFBand(99); // Invalid band

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;
    EXPECT_EQ(bandBits, BAND_NF_BCD);
}

TEST_F(LPFBoardTest, LPFBandSelectionPreservesOtherBits) {
    // Set non-band bits and verify they are preserved
    SetLPFRegister(0x03F0); // All bits set except band bits

    SelectLPFBand(BAND_20M);

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(result & 0x03F0, 0x03F0); // Upper bits preserved
    EXPECT_EQ(result & 0x000F, BAND_20M_BCD); // Band bits set correctly
}

// ================== ANTENNA SELECTION TESTS ==================

TEST_F(LPFBoardTest, SelectAntennaValid) {
    SetLPFRegister(0xFFFF);

    SelectAntenna(0);
    uint16_t result = GetLPFRegister();
    uint16_t antennaBits = (result >> 4) & 0x03; // Bits 4-5
    EXPECT_EQ(antennaBits, 0);

    SelectAntenna(1);
    result = GetLPFRegister();
    antennaBits = (result >> 4) & 0x03;
    EXPECT_EQ(antennaBits, 1);

    SelectAntenna(2);
    result = GetLPFRegister();
    antennaBits = (result >> 4) & 0x03;
    EXPECT_EQ(antennaBits, 2);

    SelectAntenna(3);
    result = GetLPFRegister();
    antennaBits = (result >> 4) & 0x03;
    EXPECT_EQ(antennaBits, 3);
}

TEST_F(LPFBoardTest, SelectAntennaInvalidIgnored) {
    SetLPFRegister(0x0020); // Antenna 2 selected (bits 4-5 = 10)
    uint16_t initialState = GetLPFRegister();

    SelectAntenna(4); // Invalid antenna
    uint16_t result = GetLPFRegister();
    EXPECT_EQ(result, initialState); // Should remain unchanged

    SelectAntenna(255); // Invalid antenna
    result = GetLPFRegister();
    EXPECT_EQ(result, initialState); // Should remain unchanged
}

TEST_F(LPFBoardTest, AntennaSelectionPreservesOtherBits) {
    // Set all other bits except antenna bits
    SetLPFRegister(0x03CF); // All bits set except antenna bits (4-5)

    SelectAntenna(1);

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(result & 0x03CF, 0x03CF); // Non-antenna bits preserved
    EXPECT_EQ((result >> 4) & 0x03, 1); // Antenna bits set correctly
}

// ================== REGISTER STATE MANAGEMENT TESTS ==================

TEST_F(LPFBoardTest, LPFGPAStateAccess) {
    SetLPFRegister(0x12AB); // Upper: 0x12, Lower: 0xAB

    uint8_t gpaState = GetLPFRegister() & 0xFF; // LPF_GPA_state equivalent
    EXPECT_EQ(gpaState, 0xAB);
}

TEST_F(LPFBoardTest, LPFGPBStateAccess) {
    SetLPFRegister(0x02AB); // Upper: 0x02, Lower: 0xAB

    uint8_t gpbState = (GetLPFRegister() >> 8) & 0xFF; // LPF_GPB_STATE equivalent
    EXPECT_EQ(gpbState, 0x02);
}

TEST_F(LPFBoardTest, SetLPFGPBMacro) {
    SetLPFRegister(0x0234);

    // Simulate SET_LPF_GPB(0xAB)
    uint16_t newValue = (GetLPFRegister() & 0xFF00) | 0xAB;
    SetLPFRegister(newValue);

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(result, 0x02AB);
    EXPECT_EQ(result & 0xFF, 0xAB); // Lower byte
    EXPECT_EQ((result >> 8) & 0xFF, 0x02); // Upper byte unchanged
}

TEST_F(LPFBoardTest, SetLPFGPAMacro) {
    SetLPFRegister(0x0234);

    // Simulate SET_LPF_GPA(0x00)
    uint16_t newValue = (GetLPFRegister() & 0x00FF) | (0x00 << 8);
    SetLPFRegister(newValue);

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(result, 0x0034);
    EXPECT_EQ(result & 0xFF, 0x34); // Lower byte unchanged
    EXPECT_EQ((result >> 8) & 0xFF, 0x00); // Upper byte
}

TEST_F(LPFBoardTest, ComplexRegisterManipulation) {
    // Test complex scenario with multiple bits set/cleared
    SetLPFRegister(0x0000);

    // Set various control bits
    TXSelectBPF();
    RXSelectBPF();
    Select100WPA();
    BypassXVTR(); // XVTR bypass sets the bit
    SelectLPFBand(BAND_20M);
    SelectAntenna(2);

    uint16_t result = GetLPFRegister();

    // Verify all bits are set correctly
    EXPECT_EQ(GET_BIT(result, TXBPFBIT), 1);
    EXPECT_EQ(GET_BIT(result, RXBPFBIT), 1);
    EXPECT_EQ(GET_BIT(result, PA100WBIT), 1);
    EXPECT_EQ(GET_BIT(result, XVTRBIT), 1);
    EXPECT_EQ(result & 0x0F, BAND_20M_BCD);
    EXPECT_EQ((result >> 4) & 0x03, 2);
}

// ================== INITIALIZATION FUNCTION TESTS ==================

TEST_F(LPFBoardTest, InitBPFPathControlCallsMainInit) {
    // InitBPFPathControl() should return the same result as InitLPFBoardMCP()
    errno_t result = InitBPFPathControl();

    // Since we can't mock the I2C hardware in this test environment,
    // we expect this to return ENOI2C (I2C device not found)
    // This tests that the function executes and returns a valid errno_t
    EXPECT_TRUE(result == ESUCCESS || result == ENOI2C || result == EFAIL);
}

TEST_F(LPFBoardTest, InitXVTRControlCallsMainInit) {
    // InitXVTRControl() should return the same result as InitLPFBoardMCP()
    errno_t result = InitXVTRControl();

    // Since we can't mock the I2C hardware in this test environment,
    // we expect this to return ENOI2C (I2C device not found)
    // This tests that the function executes and returns a valid errno_t
    EXPECT_TRUE(result == ESUCCESS || result == ENOI2C || result == EFAIL);
}

TEST_F(LPFBoardTest, Init100WPAControlCallsMainInit) {
    // Init100WPAControl() should return the same result as InitLPFBoardMCP()
    errno_t result = Init100WPAControl();

    // Since we can't mock the I2C hardware in this test environment,
    // we expect this to return ENOI2C (I2C device not found)
    // This tests that the function executes and returns a valid errno_t
    EXPECT_TRUE(result == ESUCCESS || result == ENOI2C || result == EFAIL);
}

TEST_F(LPFBoardTest, InitLPFBoardCallsMainInit) {
    // InitializeLPFBoard() should return the same result as InitLPFBoardMCP()
    errno_t result = InitializeLPFBoard();

    // Since we can't mock the I2C hardware in this test environment,
    // we expect this to return ENOI2C (I2C device not found)
    // This tests that the function executes and returns a valid errno_t
    EXPECT_TRUE(result == ESUCCESS || result == ENOI2C || result == EFAIL);
}

TEST_F(LPFBoardTest, InitAntennaControlCallsMainInit) {
    // InitAntennaControl() should return the same result as InitLPFBoardMCP()
    errno_t result = InitAntennaControl();

    // Since we can't mock the I2C hardware in this test environment,
    // we expect this to return ENOI2C (I2C device not found)
    // This tests that the function executes and returns a valid errno_t
    EXPECT_TRUE(result == ESUCCESS || result == ENOI2C || result == EFAIL);
}

TEST_F(LPFBoardTest, InitSWRControlReturnsSuccess) {
    // InitSWRControl() currently just returns ESUCCESS
    // as the SWR ADC initialization is commented out
    errno_t result = InitSWRControl();

    EXPECT_EQ(result, ESUCCESS);
}

// Test that each init function can be called multiple times safely
TEST_F(LPFBoardTest, InitFunctionsMultipleCallsSafe) {
    // Each init function should be safe to call multiple times

    errno_t result1 = InitBPFPathControl();
    errno_t result2 = InitBPFPathControl();
    EXPECT_EQ(result1, result2);

    result1 = InitXVTRControl();
    result2 = InitXVTRControl();
    EXPECT_EQ(result1, result2);

    result1 = Init100WPAControl();
    result2 = Init100WPAControl();
    EXPECT_EQ(result1, result2);

    result1 = InitializeLPFBoard();
    result2 = InitializeLPFBoard();
    EXPECT_EQ(result1, result2);

    result1 = InitAntennaControl();
    result2 = InitAntennaControl();
    EXPECT_EQ(result1, result2);

    result1 = InitSWRControl();
    result2 = InitSWRControl();
    EXPECT_EQ(result1, result2);
    EXPECT_EQ(result2, ESUCCESS);
}

// Test the startup state constant
TEST_F(LPFBoardTest, StartupStateConstant) {
    // Test that LPF_REGISTER_STARTUP_STATE has expected values
    uint16_t startupState = 0x020F; // LPF_REGISTER_STARTUP_STATE value

    // Verify bit positions match comment in source:
    // receive mode, antenna 0, filter bypass

    // Bits 0-3 (band): should be 0x0F (no filter)
    EXPECT_EQ(startupState & 0x0F, 0x0F);

    // Bits 4-5 (antenna): should be 0 (antenna 0)
    EXPECT_EQ((startupState >> 4) & 0x03, 0);

    // Bit 6 (XVTR): should be 0 (XVTR selected/active low)
    EXPECT_EQ(GET_BIT(startupState, 6), 0);

    // Bit 7 (100W PA): should be 0 (100W PA bypassed)
    EXPECT_EQ(GET_BIT(startupState, 7), 0);

    // Bit 8 (TX BPF): should be 0 (TX BPF bypassed)
    EXPECT_EQ(GET_BIT(startupState, 8), 0);

    // Bit 9 (RX BPF): should be 1 (RX BPF selected for receive mode)
    EXPECT_EQ(GET_BIT(startupState, 9), 1);

    // Bits 10-15: should be 0 (not used)
    EXPECT_EQ((startupState >> 10) & 0x3F, 0);
}

// Test register state access functions for testing
TEST_F(LPFBoardTest, RegisterStateAccessFunctions) {
    // Test that we can set and get register state
    uint16_t testValue = 0x0234;

    SetLPFRegisterState(testValue);
    uint16_t retrievedValue = GetLPFRegisterState();

    EXPECT_EQ(retrievedValue, testValue);

    // Test with different value
    testValue = 0x01CD;
    SetLPFRegisterState(testValue);
    retrievedValue = GetLPFRegisterState();

    EXPECT_EQ(retrievedValue, testValue);
}

// Test register bit field macros
TEST_F(LPFBoardTest, RegisterBitFieldMacros) {
    SetLPFRegister(0x0234); // Upper: 0x02, Lower: 0x34

    // Test LPF_GPA_STATE (upper 8 bits)
    uint8_t gpaState = (GetLPFRegister() >> 8) & 0xFF;
    EXPECT_EQ(gpaState, 0x02);

    // Test LPF_GPB_STATE (lower 8 bits)
    uint8_t gpbState = GetLPFRegister() & 0xFF;
    EXPECT_EQ(gpbState, 0x34);
}

// Test SET_LPF_BAND macro behavior
TEST_F(LPFBoardTest, SetLPFBandMacro) {
    SetLPFRegister(0x03F0); // All bits set except band bits

    // Simulate SET_LPF_BAND(0x05)
    uint16_t newValue = (GetLPFRegister() & 0xFFF0) | 0x0005;
    SetLPFRegister(newValue);

    uint16_t result = GetLPFRegister();
    EXPECT_EQ(result & 0x000F, 0x05); // Band bits set to 0x05
    EXPECT_EQ(result & 0xFFF0, 0x03F0); // Other bits preserved
}

// Test SET_ANTENNA macro behavior
TEST_F(LPFBoardTest, SetAntennaMacro) {
    SetLPFRegister(0x03CF); // All bits set except antenna bits (4-5)

    // Simulate SET_ANTENNA(0x02)
    uint16_t newValue = (GetLPFRegister() & 0b0000001111001111) | (0x02 << 4);
    SetLPFRegister(newValue);

    uint16_t result = GetLPFRegister();
    EXPECT_EQ((result >> 4) & 0x0003, 0x0002); // Antenna bits set to 0x02
    EXPECT_EQ(result & 0xFFCF, 0x03CF); // Other bits preserved
}

// ================== UPDATEMCPREGISTERS FUNCTION TESTS ==================

TEST_F(LPFBoardTest, UpdateMCPRegistersNoChangeNoUpdate) {
    // Set up a scenario where the register state matches the old values
    SetLPFRegister(0x0234);
    SetLPFMCPAOld(0x02); // Upper 8 bits of register (GPA)
    SetLPFMCPBOld(0x34); // Lower 8 bits of register (GPB)

    // Call UpdateMCPRegisters - should not call writeGPIO since values match
    UpdateMCPRegisters();

    // Old values should remain unchanged since no update was needed
    EXPECT_EQ(GetLPFMCPAOld(), 0x02);
    EXPECT_EQ(GetLPFMCPBOld(), 0x34);
}

TEST_F(LPFBoardTest, UpdateMCPRegistersGPAChanged) {
    // Set up a scenario where GPA register changed
    SetLPFRegister(0x02AB);
    SetLPFMCPAOld(0x03); // Different from current GPA state (0x02)
    SetLPFMCPBOld(0xAB); // Same as current GPB state

    // Call UpdateMCPRegisters - should update GPA but not GPB
    UpdateMCPRegisters();

    // Old GPA value should be updated to match current state
    EXPECT_EQ(GetLPFMCPAOld(), 0x02);
    // Old GPB value should remain unchanged
    EXPECT_EQ(GetLPFMCPBOld(), 0xAB);
}

TEST_F(LPFBoardTest, UpdateMCPRegistersGPBChanged) {
    // Set up a scenario where GPB register changed
    SetLPFRegister(0x0256);
    SetLPFMCPAOld(0x02); // Same as current GPA state
    SetLPFMCPBOld(0x78); // Different from current GPB state (0x56)

    // Call UpdateMCPRegisters - should update GPB but not GPA
    UpdateMCPRegisters();

    // Old GPA value should remain unchanged
    EXPECT_EQ(GetLPFMCPAOld(), 0x02);
    // Old GPB value should be updated to match current state
    EXPECT_EQ(GetLPFMCPBOld(), 0x56);
}

TEST_F(LPFBoardTest, UpdateMCPRegistersBothChanged) {
    // Set up a scenario where both GPA and GPB registers changed
    SetLPFRegister(0x02CD);
    SetLPFMCPAOld(0x03); // Different from current GPA state (0x02)
    SetLPFMCPBOld(0x34); // Different from current GPB state (0xCD)

    // Call UpdateMCPRegisters - should update both GPA and GPB
    UpdateMCPRegisters();

    // Both old values should be updated to match current state
    EXPECT_EQ(GetLPFMCPAOld(), 0x02);
    EXPECT_EQ(GetLPFMCPBOld(), 0xCD);
}

// ================== UPDATED TXSELECTBPF FUNCTION TESTS ==================

TEST_F(LPFBoardTest, TXSelectBPFUpdatesRegisterAndHardware) {
    // Start with cleared register and known old values
    SetLPFRegister(0x0000);
    SetLPFMCPAOld(0x00);
    SetLPFMCPBOld(0x00);

    // Call TXSelectBPF - should set the bit and update hardware
    TXSelectBPF();

    uint16_t result = GetLPFRegister();

    // Verify the TX BPF bit is set
    EXPECT_EQ(GET_BIT(result, TXBPFBIT), 1);
    EXPECT_EQ(result & (1 << TXBPFBIT), 1 << TXBPFBIT);

    // Verify that UpdateMCPRegisters was called and updated the old values
    // Since TXBPFBIT is bit 8, it affects the GPA register (upper 8 bits)
    uint8_t expectedGPA = (result >> 8) & 0xFF;
    EXPECT_EQ(GetLPFMCPAOld(), expectedGPA);
}

TEST_F(LPFBoardTest, TXSelectBPFWithExistingRegisterState) {
    // Start with a register that has some bits already set
    SetLPFRegister(0x0234);
    SetLPFMCPAOld(0x02); // Same as current GPA state initially
    SetLPFMCPBOld(0x34); // Same as current GPB state initially

    // Call TXSelectBPF - should set the TX BPF bit and update hardware
    TXSelectBPF();

    uint16_t result = GetLPFRegister();

    // Verify the TX BPF bit is set
    EXPECT_EQ(GET_BIT(result, TXBPFBIT), 1);

    // Verify other bits are preserved
    uint16_t expectedResult = 0x0234 | (1 << TXBPFBIT);
    EXPECT_EQ(result, expectedResult);

    // Verify that hardware state was updated appropriately
    uint8_t expectedGPA = (result >> 8) & 0xFF;
    EXPECT_EQ(GetLPFMCPAOld(), expectedGPA);
}

// ================== MCP OLD VALUE ACCESSOR TESTS ==================

TEST_F(LPFBoardTest, MCPOldValueAccessors) {
    // Test setting and getting MCP A old value
    SetLPFMCPAOld(0xAB);
    EXPECT_EQ(GetLPFMCPAOld(), 0xAB);

    // Test setting and getting MCP B old value
    SetLPFMCPBOld(0xCD);
    EXPECT_EQ(GetLPFMCPBOld(), 0xCD);

    // Test that they're independent
    SetLPFMCPAOld(0x12);
    EXPECT_EQ(GetLPFMCPAOld(), 0x12);
    EXPECT_EQ(GetLPFMCPBOld(), 0xCD); // Should not have changed

    SetLPFMCPBOld(0x34);
    EXPECT_EQ(GetLPFMCPAOld(), 0x12); // Should not have changed
    EXPECT_EQ(GetLPFMCPBOld(), 0x34);
}

// ================== UPDATED BPF FUNCTION TESTS ==================

TEST_F(LPFBoardTest, TXBypassBPFUpdatesRegisterAndHardware) {
    // Start with TX BPF bit set and known old values
    SetLPFRegister(1 << TXBPFBIT);
    SetLPFMCPAOld((1 << TXBPFBIT) >> 8); // GPA (upper 8 bits) - TXBPFBIT is bit 8
    SetLPFMCPBOld(0x00); // GPB (lower 8 bits)

    // Call TXBypassBPF - should clear the bit and update hardware
    TXBypassBPF();

    uint16_t result = GetLPFRegister();

    // Verify the TX BPF bit is cleared
    EXPECT_EQ(GET_BIT(result, TXBPFBIT), 0);
    EXPECT_EQ(result & (1 << TXBPFBIT), 0);

    // Verify that UpdateMCPRegisters was called and updated the old values
    uint8_t expectedGPA = (result >> 8) & 0xFF;
    EXPECT_EQ(GetLPFMCPAOld(), expectedGPA);
}

TEST_F(LPFBoardTest, RXSelectBPFUpdatesRegisterAndHardware) {
    // Start with cleared register and known old values
    SetLPFRegister(0x0000);
    SetLPFMCPAOld(0x00);
    SetLPFMCPBOld(0x00);

    // Call RXSelectBPF - should set the bit and update hardware
    RXSelectBPF();

    uint16_t result = GetLPFRegister();

    // Verify the RX BPF bit is set
    EXPECT_EQ(GET_BIT(result, RXBPFBIT), 1);
    EXPECT_EQ(result & (1 << RXBPFBIT), 1 << RXBPFBIT);

    // Verify that UpdateMCPRegisters was called and updated the old values
    uint8_t expectedGPA = (result >> 8) & 0xFF;
    EXPECT_EQ(GetLPFMCPAOld(), expectedGPA);
}

TEST_F(LPFBoardTest, RXBypassBPFUpdatesRegisterAndHardware) {
    // Start with RX BPF bit set and known old values
    SetLPFRegister(1 << RXBPFBIT);
    SetLPFMCPAOld((1 << RXBPFBIT) >> 8); // GPA (upper 8 bits) - RXBPFBIT is bit 9
    SetLPFMCPBOld(0x00); // GPB (lower 8 bits)

    // Call RXBypassBPF - should clear the bit and update hardware
    RXBypassBPF();

    uint16_t result = GetLPFRegister();

    // Verify the RX BPF bit is cleared
    EXPECT_EQ(GET_BIT(result, RXBPFBIT), 0);
    EXPECT_EQ(result & (1 << RXBPFBIT), 0);

    // Verify that UpdateMCPRegisters was called and updated the old values
    uint8_t expectedGPA = (result >> 8) & 0xFF;
    EXPECT_EQ(GetLPFMCPAOld(), expectedGPA);
}

// ================== UPDATED XVTR FUNCTION TESTS ==================

TEST_F(LPFBoardTest, SelectXVTRUpdatesRegisterAndHardware) {
    // Start with XVTR bypassed (bit set) and known old values
    SetLPFRegister(1 << XVTRBIT);
    SetLPFMCPAOld(0x00); // GPA (upper 8 bits)
    SetLPFMCPBOld(1 << XVTRBIT); // GPB (lower 8 bits)

    // Call SelectXVTR - should clear the bit (active low) and update hardware
    SelectXVTR();

    uint16_t result = GetLPFRegister();

    // Verify the XVTR bit is cleared (active low)
    EXPECT_EQ(GET_BIT(result, XVTRBIT), 0);
    EXPECT_EQ(result & (1 << XVTRBIT), 0);

    // Verify that UpdateMCPRegisters was called and updated the old values
    uint8_t expectedGPB = result & 0xFF;
    EXPECT_EQ(GetLPFMCPBOld(), expectedGPB);
}

TEST_F(LPFBoardTest, BypassXVTRUpdatesRegisterAndHardware) {
    // Start with XVTR selected (bit cleared) and known old values
    SetLPFRegister(0x0000);
    SetLPFMCPAOld(0x00);
    SetLPFMCPBOld(0x00);

    // Call BypassXVTR - should set the bit and update hardware
    BypassXVTR();

    uint16_t result = GetLPFRegister();

    // Verify the XVTR bit is set (bypass mode)
    EXPECT_EQ(GET_BIT(result, XVTRBIT), 1);
    EXPECT_EQ(result & (1 << XVTRBIT), 1 << XVTRBIT);

    // Verify that UpdateMCPRegisters was called and updated the old values
    uint8_t expectedGPB = result & 0xFF;
    EXPECT_EQ(GetLPFMCPBOld(), expectedGPB);
}

// ================== UPDATED 100W PA FUNCTION TESTS ==================

TEST_F(LPFBoardTest, Select100WPAUpdatesRegisterAndHardware) {
    // Start with cleared register and known old values
    SetLPFRegister(0x0000);
    SetLPFMCPAOld(0x00);
    SetLPFMCPBOld(0x00);

    // Call Select100WPA - should set the bit and update hardware
    Select100WPA();

    uint16_t result = GetLPFRegister();

    // Verify the 100W PA bit is set
    EXPECT_EQ(GET_BIT(result, PA100WBIT), 1);
    EXPECT_EQ(result & (1 << PA100WBIT), 1 << PA100WBIT);

    // Verify that UpdateMCPRegisters was called and updated the old values
    uint8_t expectedGPB = result & 0xFF;
    EXPECT_EQ(GetLPFMCPBOld(), expectedGPB);
}

TEST_F(LPFBoardTest, Bypass100WPAUpdatesRegisterAndHardware) {
    // Start with 100W PA bit set and known old values
    SetLPFRegister(1 << PA100WBIT);
    SetLPFMCPAOld(0x00); // GPA (upper 8 bits)
    SetLPFMCPBOld(1 << PA100WBIT); // GPB (lower 8 bits)

    // Call Bypass100WPA - should clear the bit and update hardware
    Bypass100WPA();

    uint16_t result = GetLPFRegister();

    // Verify the 100W PA bit is cleared
    EXPECT_EQ(GET_BIT(result, PA100WBIT), 0);
    EXPECT_EQ(result & (1 << PA100WBIT), 0);

    // Verify that UpdateMCPRegisters was called and updated the old values
    uint8_t expectedGPB = result & 0xFF;
    EXPECT_EQ(GetLPFMCPBOld(), expectedGPB);
}

// ================== UPDATED SELECTLPFBAND FUNCTION TESTS ==================

TEST_F(LPFBoardTest, SelectLPFBandUpdatesRegisterAndHardware) {
    // Start with all band bits set and known old values
    SetLPFRegister(0x03FF);
    SetLPFMCPAOld(0x03);
    SetLPFMCPBOld(0xFF);

    // Call SelectLPFBand with a specific band
    SelectLPFBand(BAND_20M);

    uint16_t result = GetLPFRegister();

    // Verify the band bits are set correctly
    uint16_t bandBits = result & 0x000F;
    EXPECT_EQ(bandBits, BAND_20M_BCD);

    // Verify other bits are preserved
    EXPECT_EQ(result & 0xFFF0, 0x03F0);

    // Verify that UpdateMCPRegisters was called and updated the old values
    uint8_t expectedGPB = result & 0xFF;
    EXPECT_EQ(GetLPFMCPBOld(), expectedGPB);
}

TEST_F(LPFBoardTest, SelectLPFBandWithDifferentBands) {
    // Test multiple band selections to ensure hardware update is called each time
    SetLPFRegister(0x0000);
    SetLPFMCPAOld(0x00);
    SetLPFMCPBOld(0x00);

    // Test 160M band
    SelectLPFBand(BAND_160M);
    uint16_t result = GetLPFRegister();
    EXPECT_EQ(result & 0x0F, BAND_160M_BCD);
    EXPECT_EQ(GetLPFMCPBOld(), result & 0xFF);

    // Test 80M band
    SelectLPFBand(BAND_80M);
    result = GetLPFRegister();
    EXPECT_EQ(result & 0x0F, BAND_80M_BCD);
    EXPECT_EQ(GetLPFMCPBOld(), result & 0xFF);

    // Test invalid band (should default to NF)
    SelectLPFBand(99);
    result = GetLPFRegister();
    EXPECT_EQ(result & 0x0F, BAND_NF_BCD);
    EXPECT_EQ(GetLPFMCPBOld(), result & 0xFF);
}

// ================== UPDATED SELECTANTENNA FUNCTION TESTS ==================

TEST_F(LPFBoardTest, SelectAntennaUpdatesRegisterAndHardware) {
    // Start with cleared register and known old values
    SetLPFRegister(0x0000);
    SetLPFMCPAOld(0x00);
    SetLPFMCPBOld(0x00);

    // Call SelectAntenna with antenna 2
    SelectAntenna(2);

    uint16_t result = GetLPFRegister();

    // Verify the antenna bits are set correctly
    uint16_t antennaBits = (result >> 4) & 0x03;
    EXPECT_EQ(antennaBits, 2);

    // Verify that UpdateMCPRegisters was called and updated the old values
    uint8_t expectedGPB = result & 0xFF;
    EXPECT_EQ(GetLPFMCPBOld(), expectedGPB);
}

TEST_F(LPFBoardTest, SelectAntennaInvalidDoesNotUpdateHardware) {
    // Start with antenna 1 selected and known old values
    SetLPFRegister(0x0010); // Antenna 1 selected (bits 4-5 = 01)
    SetLPFMCPAOld(0x00);
    SetLPFMCPBOld(0x10);

    // Call SelectAntenna with invalid antenna (should not change register)
    SelectAntenna(4);

    uint16_t result = GetLPFRegister();

    // Verify the register state hasn't changed
    EXPECT_EQ(result, 0x0010);

    // Since register didn't change, UpdateMCPRegisters should still be called
    // but old values should remain the same (no hardware write needed)
    EXPECT_EQ(GetLPFMCPBOld(), 0x10);
}

TEST_F(LPFBoardTest, SelectAntennaWithDifferentValues) {
    // Test multiple antenna selections to ensure hardware update is called each time
    SetLPFRegister(0x0000);
    SetLPFMCPAOld(0x00);
    SetLPFMCPBOld(0x00);

    // Test antenna 0
    SelectAntenna(0);
    uint16_t result = GetLPFRegister();
    EXPECT_EQ((result >> 4) & 0x03, 0);
    EXPECT_EQ(GetLPFMCPBOld(), result & 0xFF);

    // Test antenna 3
    SelectAntenna(3);
    result = GetLPFRegister();
    EXPECT_EQ((result >> 4) & 0x03, 3);
    EXPECT_EQ(GetLPFMCPBOld(), result & 0xFF);

    // Test antenna 1
    SelectAntenna(1);
    result = GetLPFRegister();
    EXPECT_EQ((result >> 4) & 0x03, 1);
    EXPECT_EQ(GetLPFMCPBOld(), result & 0xFF);
}

// ================== BUFFER LOGGING TESTS ==================

TEST_F(LPFBoardTest, BufferAddCallsLogRegisterChanges) {
    // Initialize timing and buffer state
    StartMillis();

    // Clear buffer by setting count to 0
    buffer.head = 0;
    buffer.count = 0;

    // Call buffer_add directly to test the functionality
    SetLPFRegister(0x0100); // Set some test value

    // Get timestamp before calling buffer_add to verify timing works
    uint32_t time_before = micros();
    buffer_add(); // Call manually
    uint32_t time_after = micros();

    // Verify buffer has one entry
    EXPECT_EQ(buffer.count, 1);
    EXPECT_EQ(buffer.head, 1);

    // Verify the logged register value matches current state
    EXPECT_EQ(buffer.entries[0].register_value, hardwareRegister);

    // Verify timestamp is within reasonable range
    EXPECT_GE(buffer.entries[0].timestamp, time_before);
    EXPECT_LE(buffer.entries[0].timestamp, time_after);
}

TEST_F(LPFBoardTest, BufferAddTracksMultipleChanges) {
    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Make several register changes
    SetLPFRegister(0x0000);

    TXSelectBPF();      // Change 1 - sets TX BPF bit (bit 8)
    TXBypassBPF();      // Change 2 - clears TX BPF bit (bit 8)
    RXSelectBPF();      // Change 3 - sets RX BPF bit (bit 9)

    // Verify buffer has three entries
    EXPECT_EQ(buffer.count, 3);
    EXPECT_EQ(buffer.head, 3);

    // Verify timestamps are increasing
    EXPECT_LE(buffer.entries[0].timestamp, buffer.entries[1].timestamp);
    EXPECT_LE(buffer.entries[1].timestamp, buffer.entries[2].timestamp);

    // Verify register values are different and reasonable
    EXPECT_NE(buffer.entries[0].register_value, buffer.entries[1].register_value);
    EXPECT_NE(buffer.entries[1].register_value, buffer.entries[2].register_value);
    EXPECT_NE(buffer.entries[0].register_value, buffer.entries[2].register_value);
}

TEST_F(LPFBoardTest, BufferAddMacroCallsFromBandSelection) {
    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Use SET_LPF_BAND macro (which includes buffer_add)
    SetLPFRegister(0x0000);
    SelectLPFBand(BAND_20M); // This uses SET_LPF_BAND macro

    // Verify buffer_add was called
    EXPECT_EQ(buffer.count, 1);

    // Verify the register value contains the correct band setting
    uint16_t register_value = buffer.entries[0].register_value & 0x03FF;
    EXPECT_EQ(register_value & 0x0F, BAND_20M_BCD);
}

TEST_F(LPFBoardTest, BufferAddMacroCallsFromAntennaSelection) {
    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Use SET_ANTENNA macro (which includes buffer_add)
    SetLPFRegister(0x0000);
    SelectAntenna(2); // This uses SET_ANTENNA macro

    // Verify buffer_add was called
    EXPECT_EQ(buffer.count, 1);

    // Verify the register value contains the correct antenna setting
    uint16_t register_value = buffer.entries[0].register_value & 0x03FF;
    EXPECT_EQ((register_value >> 4) & 0x03, 2);
}

TEST_F(LPFBoardTest, BufferWrapsAroundWhenFull) {
    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    SetLPFRegister(0x0000);

    // Fill buffer completely
    for (int i = 0; i < REGISTER_BUFFER_SIZE; i++) {
        TXSelectBPF();   // Set bit
        TXBypassBPF();   // Clear bit - this creates register changes
    }

    // Verify buffer is full
    EXPECT_EQ(buffer.count, REGISTER_BUFFER_SIZE);
    EXPECT_EQ(buffer.head, 0); // Should wrap around to 0

    // Add one more entry - should overwrite the first
    uint32_t timestamp_before_wrap = buffer.entries[0].timestamp;
    TXSelectBPF(); // This should overwrite entry[0]

    // Buffer should still be full, head should be at 1
    EXPECT_EQ(buffer.count, REGISTER_BUFFER_SIZE);
    EXPECT_EQ(buffer.head, 1);

    // The timestamp at entry[0] should be newer (the entry was overwritten)
    EXPECT_GT(buffer.entries[0].timestamp, timestamp_before_wrap);
}

TEST_F(LPFBoardTest, BufferTracksTimestampsAccurately) {
    UISm_start(&uiSM);
    uiSM.state_id = UISm_StateId_HOME;
    ModeSm_start(&modeSM);

    // Initialize timing and buffer
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    SetLPFRegister(0x0000);

    // Record time before first change
    uint32_t time_before = micros();
    TXSelectBPF();
    uint32_t time_after = micros();

    // Verify timestamp is within reasonable range
    EXPECT_GE(buffer.entries[0].timestamp, time_before);
    EXPECT_LE(buffer.entries[0].timestamp, time_after);

    // Wait a bit (simulate time passage)
    AddMillisTime(10); // Add 10ms to millis (this doesn't affect micros)

    uint32_t time_before_2 = micros();
    RXSelectBPF();
    uint32_t time_after_2 = micros();

    // Second timestamp should be in correct range and later than first
    EXPECT_GE(buffer.entries[1].timestamp, time_before_2);
    EXPECT_LE(buffer.entries[1].timestamp, time_after_2);
    EXPECT_GT(buffer.entries[1].timestamp, buffer.entries[0].timestamp);
}

// ================== MISSING BUFFER COVERAGE TESTS ==================

TEST_F(LPFBoardTest, BufferLogsBPFFunctionCalls) {
    // Test that all BPF functions call buffer_add() via SET_BIT/CLEAR_BIT
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Test TXSelectBPF calls buffer_add
    TXSelectBPF();
    EXPECT_EQ(buffer.count, 1);
    uint32_t register_value_1 = buffer.entries[0].register_value;

    // Test TXBypassBPF calls buffer_add
    TXBypassBPF();
    EXPECT_EQ(buffer.count, 2);
    uint32_t register_value_2 = buffer.entries[1].register_value;
    EXPECT_NE(register_value_1, register_value_2);

    // Test RXSelectBPF calls buffer_add
    RXSelectBPF();
    EXPECT_EQ(buffer.count, 3);
    uint32_t register_value_3 = buffer.entries[2].register_value;
    EXPECT_NE(register_value_2, register_value_3);

    // Test RXBypassBPF calls buffer_add
    RXBypassBPF();
    EXPECT_EQ(buffer.count, 4);
    uint32_t register_value_4 = buffer.entries[3].register_value;
    EXPECT_NE(register_value_3, register_value_4);

    // Verify all timestamps are valid and increasing
    for (size_t i = 0; i < 4; i++) {
        EXPECT_GE(buffer.entries[i].timestamp, 0U);
        if (i > 0) {
            EXPECT_LE(buffer.entries[i-1].timestamp, buffer.entries[i].timestamp);
        }
    }
}

TEST_F(LPFBoardTest, BufferLogsXVTRFunctionCalls) {
    // Test that XVTR functions call buffer_add() via SET_BIT/CLEAR_BIT
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Test SelectXVTR calls buffer_add (CLEAR_BIT - active low)
    SelectXVTR();
    EXPECT_EQ(buffer.count, 1);
    uint32_t register_value_1 = buffer.entries[0].register_value;
    // Allow timestamp to be 0 or greater (timing may be very fast in test environment)
    EXPECT_GE(buffer.entries[0].timestamp, 0U);

    // Test BypassXVTR calls buffer_add (SET_BIT)
    BypassXVTR();
    EXPECT_EQ(buffer.count, 2);
    uint32_t register_value_2 = buffer.entries[1].register_value;
    EXPECT_NE(register_value_1, register_value_2);
    EXPECT_GE(buffer.entries[1].timestamp, 0U);
    EXPECT_LE(buffer.entries[0].timestamp, buffer.entries[1].timestamp);
}

TEST_F(LPFBoardTest, BufferLogs100WPAFunctionCalls) {
    // Test that 100W PA functions call buffer_add() via SET_BIT/CLEAR_BIT
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Test Select100WPA calls buffer_add
    Select100WPA();
    EXPECT_EQ(buffer.count, 1);
    uint32_t register_value_1 = buffer.entries[0].register_value;
    EXPECT_GE(buffer.entries[0].timestamp, 0U);

    // Test Bypass100WPA calls buffer_add
    Bypass100WPA();
    EXPECT_EQ(buffer.count, 2);
    uint32_t register_value_2 = buffer.entries[1].register_value;
    EXPECT_NE(register_value_1, register_value_2);
    EXPECT_GE(buffer.entries[1].timestamp, 0U);
    EXPECT_LE(buffer.entries[0].timestamp, buffer.entries[1].timestamp);
}

TEST_F(LPFBoardTest, BufferLogsInitializationFunctionCalls) {
    // Test that initialization functions call buffer_add() via SET_LPF_BAND and SET_ANTENNA
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Set up mock EEPROM data for initialization
    ED.currentBand[ED.activeVFO] = BAND_20M;
    ED.antennaSelection[BAND_20M] = 2;

    // Call InitBPFPathControl which should call SET_LPF_BAND and SET_ANTENNA
    errno_t result = InitBPFPathControl();

    // Verify buffer_add was called (should have at least 2 entries from the macros)
    EXPECT_GE(buffer.count, 2);

    // Verify all entries have valid timestamps (allow 0 for very fast execution)
    for (size_t i = 0; i < buffer.count; i++) {
        EXPECT_GE(buffer.entries[i].timestamp, 0U);
    }

    // Verify that register values were logged
    bool found_band_change = false;
    bool found_antenna_change = false;

    for (size_t i = 0; i < buffer.count; i++) {
        uint16_t reg_val = buffer.entries[i].register_value & 0x03FF;

        // Check if this entry contains the band setting (bits 0-3)
        if ((reg_val & 0x000F) == BAND_20M_BCD) {
            found_band_change = true;
        }

        // Check if this entry contains the antenna setting (bits 4-5)
        if (((reg_val >> 4) & 0x0003) == 2) {
            found_antenna_change = true;
        }
    }

    EXPECT_TRUE(found_band_change);
    EXPECT_TRUE(found_antenna_change);
}

TEST_F(LPFBoardTest, BufferLogsComprehensiveOperationSequence) {
    // Integration test: verify buffer logging works for all types of operations
    StartMillis();
    buffer.head = 0;
    buffer.count = 0;

    // Perform a comprehensive sequence of operations that should all log to buffer

    // BPF operations (SET_BIT/CLEAR_BIT)
    TXSelectBPF();
    size_t count_after_tx_select = buffer.count;
    EXPECT_GE(count_after_tx_select, 1);

    RXSelectBPF();
    size_t count_after_rx_select = buffer.count;
    EXPECT_GT(count_after_rx_select, count_after_tx_select);

    // XVTR operations (CLEAR_BIT/SET_BIT)
    SelectXVTR();
    size_t count_after_xvtr_select = buffer.count;
    EXPECT_GT(count_after_xvtr_select, count_after_rx_select);

    // 100W PA operations (SET_BIT/CLEAR_BIT)
    Select100WPA();
    size_t count_after_pa_select = buffer.count;
    EXPECT_GT(count_after_pa_select, count_after_xvtr_select);

    // Band selection (SET_LPF_BAND macro)
    SelectLPFBand(BAND_40M);
    size_t count_after_band = buffer.count;
    EXPECT_GT(count_after_band, count_after_pa_select);

    // Antenna selection (SET_ANTENNA macro)
    SelectAntenna(1);
    size_t count_after_antenna = buffer.count;
    EXPECT_GT(count_after_antenna, count_after_band);

    // Verify we have at least 6 entries total
    EXPECT_GE(buffer.count, 6);

    // Verify all timestamps are valid and generally increasing
    uint32_t prev_timestamp = 0;
    bool timestamps_reasonable = true;

    for (size_t i = 0; i < buffer.count; i++) {
        EXPECT_GE(buffer.entries[i].timestamp, 0U);

        // Allow for some timestamp equality due to rapid execution
        if (buffer.entries[i].timestamp < prev_timestamp) {
            timestamps_reasonable = false;
        }
        prev_timestamp = buffer.entries[i].timestamp;
    }

    EXPECT_TRUE(timestamps_reasonable);

    // Verify that register values show the expected changes
    // Check that the final register state contains our expected settings
    uint16_t final_register = GetLPFRegister();

    // Should have BAND_40M in bits 0-3
    EXPECT_EQ(final_register & 0x0F, BAND_40M_BCD);

    // Should have antenna 1 in bits 4-5
    EXPECT_EQ((final_register >> 4) & 0x03, 1);

    // Should have various control bits set appropriately
    EXPECT_EQ(GET_BIT(final_register, TXBPFBIT), 1);  // TX BPF selected
    EXPECT_EQ(GET_BIT(final_register, RXBPFBIT), 1);  // RX BPF selected
    EXPECT_EQ(GET_BIT(final_register, XVTRBIT), 0);   // XVTR selected (active low)
    EXPECT_EQ(GET_BIT(final_register, PA100WBIT), 1); // 100W PA selected
}

// ================== OUT-OF-BAND FREQUENCY HANDLING TESTS ==================

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandFrequencyBelowFirstBand) {
    // Set up a frequency below the first band (160M starts at 1.8 MHz)
    SetLPFRegister(0x0000);
    ED.centerFreq_Hz[ED.activeVFO] = 1000000; // 1 MHz - below 160M band

    // Call SelectLPFBand with -1 (out-of-band indicator)
    SelectLPFBand(-1);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;

    // Should select FIRST_BAND (160M) which maps to BAND_160M_BCD
    EXPECT_EQ(bandBits, BAND_160M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandFrequencyBetween160MAnd80M) {
    // Set up a frequency between 160M (1.8-2.0 MHz) and 80M (3.5-4.0 MHz)
    SetLPFRegister(0x0000);
    ED.centerFreq_Hz[ED.activeVFO] = 2500000; // 2.5 MHz - between bands

    // Call SelectLPFBand with -1 (out-of-band indicator)
    SelectLPFBand(-1);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;

    // Should select 160M (the lower band between 160M and 80M)
    EXPECT_EQ(bandBits, BAND_160M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandFrequencyBetween80MAnd60M) {
    // Set up a frequency between 80M (3.5-4.0 MHz) and 60M (5.35 MHz)
    SetLPFRegister(0x0000);
    ED.centerFreq_Hz[ED.activeVFO] = 5000000; // 5 MHz - between bands

    // Call SelectLPFBand with -1 (out-of-band indicator)
    SelectLPFBand(-1);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;

    // Should select 80M (the lower band between 80M and 60M)
    EXPECT_EQ(bandBits, BAND_80M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandFrequencyBetween40MAnd30M) {
    // Set up a frequency between 40M (7.0-7.3 MHz) and 30M (10.1-10.15 MHz)
    SetLPFRegister(0x0000);
    ED.centerFreq_Hz[ED.activeVFO] = 8500000; // 8.5 MHz - between bands

    // Call SelectLPFBand with -1 (out-of-band indicator)
    SelectLPFBand(-1);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;

    // Should select 40M (the lower band between 40M and 30M)
    EXPECT_EQ(bandBits, BAND_40M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandFrequencyBetween20MAnd17M) {
    // Set up a frequency between 20M (14.0-14.35 MHz) and 17M (18.068-18.168 MHz)
    SetLPFRegister(0x0000);
    ED.centerFreq_Hz[ED.activeVFO] = 16000000; // 16 MHz - between bands

    // Call SelectLPFBand with -1 (out-of-band indicator)
    SelectLPFBand(-1);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;

    // Should select 20M (the lower band between 20M and 17M)
    EXPECT_EQ(bandBits, BAND_20M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandFrequencyBetween15MAnd12M) {
    // Set up a frequency between 15M (21.0-21.45 MHz) and 12M (24.89-24.99 MHz)
    SetLPFRegister(0x0000);
    ED.centerFreq_Hz[ED.activeVFO] = 23000000; // 23 MHz - between bands

    // Call SelectLPFBand with -1 (out-of-band indicator)
    SelectLPFBand(-1);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;

    // Should select 15M (the lower band between 15M and 12M)
    EXPECT_EQ(bandBits, BAND_15M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandFrequencyBetween10MAnd6M) {
    // Set up a frequency between 10M (28.0-29.7 MHz) and 6M (50.0-54.0 MHz)
    SetLPFRegister(0x0000);
    ED.centerFreq_Hz[ED.activeVFO] = 35000000; // 35 MHz - between bands

    // Call SelectLPFBand with -1 (out-of-band indicator)
    SelectLPFBand(-1);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;

    // Should select 10M (the lower band between 10M and 6M)
    EXPECT_EQ(bandBits, BAND_10M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandFrequencyAboveHighestBand) {
    // Set up a frequency above the highest band (6M ends at 54.0 MHz)
    SetLPFRegister(0x0000);
    ED.centerFreq_Hz[ED.activeVFO] = 70000000; // 70 MHz - above 6M band

    // Call SelectLPFBand with -1 (out-of-band indicator)
    SelectLPFBand(-1);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;

    // Should select no filter (BAND_NF_BCD) for frequencies above highest band
    EXPECT_EQ(bandBits, BAND_NF_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandFrequencyWayAboveHighestBand) {
    // Set up a frequency way above the highest band
    SetLPFRegister(0x0000);
    ED.centerFreq_Hz[ED.activeVFO] = 145000000; // 145 MHz - way above 6M band

    // Call SelectLPFBand with -1 (out-of-band indicator)
    SelectLPFBand(-1);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;

    // Should select no filter (BAND_NF_BCD) for frequencies way above highest band
    EXPECT_EQ(bandBits, BAND_NF_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandBoundaryConditions) {
    SetLPFRegister(0x0000);

    // Test frequency just below 160M band (1.8 MHz)
    ED.centerFreq_Hz[ED.activeVFO] = 1799999; // Just below 160M
    SelectLPFBand(-1);
    uint16_t result = GetLPFRegister();
    EXPECT_EQ(result & 0x0F, BAND_160M_BCD); // Should select 160M

    // Test frequency just above 160M band (2.0 MHz) but below 80M (3.5 MHz)
    ED.centerFreq_Hz[ED.activeVFO] = 2000001; // Just above 160M
    SelectLPFBand(-1);
    result = GetLPFRegister();
    EXPECT_EQ(result & 0x0F, BAND_160M_BCD); // Should select 160M (lower band)

    // Test frequency just above 6M band (54.0 MHz)
    ED.centerFreq_Hz[ED.activeVFO] = 54000001; // Just above 6M
    SelectLPFBand(-1);
    result = GetLPFRegister();
    EXPECT_EQ(result & 0x0F, BAND_6M_BCD); // Should select 5M

    // Test frequency just above 4M band (72.0 MHz)
    ED.centerFreq_Hz[ED.activeVFO] = 72000001; // Just above 4M
    SelectLPFBand(-1);
    result = GetLPFRegister();
    EXPECT_EQ(result & 0x0F, BAND_NF_BCD); // Should select no filter
}

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandEdgeCaseVeryLowFrequency) {
    // Test with very low frequency (below broadcast band)
    SetLPFRegister(0x0000);
    ED.centerFreq_Hz[ED.activeVFO] = 100000; // 100 kHz - very low

    SelectLPFBand(-1);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;

    // Should still select FIRST_BAND (160M)
    EXPECT_EQ(bandBits, BAND_160M_BCD);
}

TEST_F(LPFBoardTest, SelectLPFBandValidBandStillWorks) {
    // Test that valid band selection still works normally
    SetLPFRegister(0xFFFF);

    // Test with valid band (not -1)
    SelectLPFBand(BAND_20M);

    uint16_t result = GetLPFRegister();
    uint16_t bandBits = result & 0x0F;

    // Should select 20M filter normally
    EXPECT_EQ(bandBits, BAND_20M_BCD);

    // Verify other bits are preserved (cleared lower 4 bits, kept upper bits)
    EXPECT_EQ(result & 0xFFF0, 0x03F0);
}

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandCallsUpdateMCPRegisters) {
    // Test that out-of-band selection still calls UpdateMCPRegisters
    SetLPFRegister(0x0000);
    SetLPFMCPAOld(0x00);
    SetLPFMCPBOld(0x00);

    ED.centerFreq_Hz[ED.activeVFO] = 2500000; // Between bands

    SelectLPFBand(-1);

    uint16_t result = GetLPFRegister();

    // Verify that UpdateMCPRegisters was called by checking old values were updated
    uint8_t expectedGPB = result & 0xFF;
    EXPECT_EQ(GetLPFMCPBOld(), expectedGPB);
}

TEST_F(LPFBoardTest, SelectLPFBandOutOfBandSequentialTest) {
    // Test multiple out-of-band frequencies in sequence
    SetLPFRegister(0x0000);

    // Test frequencies going from low to high, between different bands
    struct {
        uint32_t freq;
        uint8_t expectedBand;
    } testCases[] = {
        {1000000, BAND_160M_BCD},   // Below 160M -> 160M
        {2500000, BAND_160M_BCD},   // Between 160M and 80M -> 160M
        {5000000, BAND_80M_BCD},    // Between 80M and 60M -> 80M
        {8500000, BAND_40M_BCD},    // Between 40M and 30M -> 40M
        {16000000, BAND_20M_BCD},   // Between 20M and 17M -> 20M
        {35000000, BAND_10M_BCD},   // Between 10M and 6M -> 10M
        {60000000, BAND_6M_BCD},    // Between 6M and 4M -> 6M
        {75000000, BAND_NF_BCD},    // Above 4M -> No filter
    };

    for (size_t i = 0; i < sizeof(testCases)/sizeof(testCases[0]); i++) {
        ED.centerFreq_Hz[ED.activeVFO] = testCases[i].freq;
        SelectLPFBand(-1);

        uint16_t result = GetLPFRegister();
        uint16_t bandBits = result & 0x0F;

        EXPECT_EQ(bandBits, testCases[i].expectedBand)
            << "Failed for frequency " << testCases[i].freq << " Hz";
    }
}

// ================== AD7991: DISCARDED CONVERSIONS AFTER A CHANNEL SWITCH ==================
// A conversion after a channel switch carries part of the previous channel's
// voltage (radio 1, 2026-11-01), so readADCsingle() converts a newly selected
// channel getDiscardCount() times (default 2), throws those away, and returns
// the next conversion.

#include "../src/PhoenixSketch/LPFBoard_AD7991.h"
#include "Adafruit_I2CDevice.h"

class AD7991Test : public ::testing::Test {
protected:
    AD7991 adc;
    void SetUp() override {
        Adafruit_I2CDevice::resetMockState();
        const uint8_t value[2] = {0x07, 0xD0};      // 2000 counts
        Adafruit_I2CDevice::setMockReadData(value, 2);
        ASSERT_TRUE(adc.begin(0x28));
    }
    void TearDown() override {
        Adafruit_I2CDevice::resetMockState();
    }
};

TEST_F(AD7991Test, TwoDiscardsByDefault) {
    EXPECT_EQ(adc.getDiscardCount(), 2);
}

TEST_F(AD7991Test, FirstReadConvertsThreeTimes) {
    EXPECT_EQ(adc.readADCsingle(0), 2000);
    EXPECT_EQ(Adafruit_I2CDevice::getWriteThenReadCount(), 3);
}

TEST_F(AD7991Test, SameChannelAgainConvertsOnce) {
    adc.readADCsingle(0);
    EXPECT_EQ(adc.readADCsingle(0), 2000);
    EXPECT_EQ(Adafruit_I2CDevice::getWriteThenReadCount(), 4);
}

TEST_F(AD7991Test, AlternatingChannelsConvertThreeTimesEach) {
    // The SWR bridge reads CH0 then CH1 every time: six transactions per pair
    for (int i = 0; i < 3; i++) {
        EXPECT_EQ(adc.readADCsingle(0), 2000);
        EXPECT_EQ(adc.readADCsingle(1), 2000);
    }
    EXPECT_EQ(Adafruit_I2CDevice::getWriteThenReadCount(), 18);
}

TEST_F(AD7991Test, OneDiscardConvertsTwice) {
    adc.setDiscardCount(1);
    adc.readADCsingle(0);
    adc.readADCsingle(1);
    EXPECT_EQ(Adafruit_I2CDevice::getWriteThenReadCount(), 4);
}

TEST_F(AD7991Test, NoDiscardConvertsOnce) {
    adc.setDiscardCount(0);
    EXPECT_EQ(adc.getDiscardCount(), 0);
    adc.readADCsingle(0);
    adc.readADCsingle(1);
    EXPECT_EQ(Adafruit_I2CDevice::getWriteThenReadCount(), 2);
}

TEST_F(AD7991Test, DiscardCountIsCapped) {
    adc.setDiscardCount(200);
    EXPECT_EQ(adc.getDiscardCount(), AD7991_MAX_DISCARDS);
}

TEST_F(AD7991Test, FailedDiscardReadReturnsError) {
    Adafruit_I2CDevice::setFailAfter(1);              // the second transaction fails
    EXPECT_EQ(adc.readADCsingle(0), (uint16_t)-1);
    EXPECT_EQ(Adafruit_I2CDevice::getWriteThenReadCount(), 2);   // stops there
}

TEST_F(AD7991Test, FailureMakesNextReadASwitch) {
    adc.readADCsingle(0);                             // 3 transactions
    Adafruit_I2CDevice::setFailAfter(3);
    EXPECT_EQ(adc.readADCsingle(0), (uint16_t)-1);    // same channel: 1 transaction, fails
    Adafruit_I2CDevice::setFailAfter(-1);
    EXPECT_EQ(adc.readADCsingle(0), 2000);            // selection unknown: converts 3 times
    EXPECT_EQ(Adafruit_I2CDevice::getWriteThenReadCount(), 7);
}

TEST_F(AD7991Test, InvalidChannelDoesNoTransaction) {
    EXPECT_EQ(adc.readADCsingle(3), 0);
    EXPECT_EQ(Adafruit_I2CDevice::getWriteThenReadCount(), 0);
}

TEST_F(AD7991Test, BeginForgetsTheLastChannel) {
    adc.readADCsingle(0);
    ASSERT_TRUE(adc.begin(0x28));
    adc.readADCsingle(0);
    EXPECT_EQ(Adafruit_I2CDevice::getWriteThenReadCount(), 6);
}

// ================== 64-BIT REGISTER PRESERVATION ==================

// The LPF setters must not clear bits 32-63 of hardwareRegister (TXVFOBIT and
// the ATU bits). They used to, because their masks were 32-bit literals.
TEST_F(LPFBoardTest, SettersPreserveUpperRegisterBits) {
    const uint64_t upper = 0x000FFFFF00000000ULL;   // bits 32-51
    hardwareRegister |= upper;

    SelectLPFBand(BAND_40M);
    EXPECT_EQ(hardwareRegister & upper, upper);
    SelectAntenna(2);
    EXPECT_EQ(hardwareRegister & upper, upper);
    TXSelectBPF();
    EXPECT_EQ(hardwareRegister & upper, upper);
    SelectXVTR();
    EXPECT_EQ(hardwareRegister & upper, upper);
    Select100WPA();
    EXPECT_EQ(hardwareRegister & upper, upper);
    SetLPFRegister(0x0155);
    EXPECT_EQ(hardwareRegister & upper, upper);

    hardwareRegister &= ~upper;
}

// ================== SWR BRIDGE: POWERS AVERAGED IN WATTS ==================
// The AD8307 readings are linear in dB. On a modulated signal the mean of the
// readings in dB is not the mean power; the mean in watts is. See
// PerformSWRBridgeReading() and code/tools/power_meter_eval.

#define PAD_ATT_DB_TEST 26.0f       // LPFBoard.cpp PAD_ATTENUATION_DB
#define COUPLER_ATT_DB_TEST 20.0f   // LPFBoard.cpp COUPLER_ATTENUATION_DB
static uint16_t bridgeFwd_mV[2];
static uint16_t bridgeRef_mV[2];
static int bridgePhase = 0;   // which of the two levels the next pair reads

static uint16_t BridgeADC(uint8_t channel){
    return (channel == 0) ? bridgeFwd_mV[bridgePhase] : bridgeRef_mV[bridgePhase];
}

/** mV the forward detector reads for a line power, with no calibration correction */
static uint16_t LineDbmToMV(float32_t dBm){
    return (uint16_t)lroundf(25.0f * (dBm + 84.0f - PAD_ATT_DB_TEST - COUPLER_ATT_DB_TEST));
}

class SWRBridgePowerTest : public ::testing::Test {
protected:
    int32_t band;
    float32_t saved[4];

    void SetUp() override {
        Adafruit_I2CDevice::resetMockState();
        Adafruit_I2CDevice::setMockDevicePresent(true);
        Adafruit_I2CDevice::setMockADCProvider(BridgeADC);
        ASSERT_EQ(InitSWRControl(), ESUCCESS);
        band = ED.currentBand[ED.activeVFO];
        saved[0] = ED.SWR_F_SlopeAdj[band]; saved[1] = ED.SWR_F_Offset[band];
        saved[2] = ED.SWR_R_SlopeAdj[band]; saved[3] = ED.SWR_R_Offset[band];
        ED.SWR_F_SlopeAdj[band] = 0; ED.SWR_F_Offset[band] = 0;
        ED.SWR_R_SlopeAdj[band] = 0; ED.SWR_R_Offset[band] = 0;
        PowerMeterReset();
        bridgePhase = 0;
    }

    void TearDown() override {
        Adafruit_I2CDevice::setMockADCProvider(nullptr);
        Adafruit_I2CDevice::setFailAfter(-1);
        ED.SWR_F_SlopeAdj[band] = saved[0]; ED.SWR_F_Offset[band] = saved[1];
        ED.SWR_R_SlopeAdj[band] = saved[2]; ED.SWR_R_Offset[band] = saved[3];
    }

    /** n bridge readings 16 ms apart, alternating between the two levels */
    void Read(int n){
        for (int i = 0; i < n; i++){
            bridgePhase = i & 1;
            PerformSWRBridgeReading();
            AddMillisTime(16);
        }
    }

    /** Both levels the same: forward at P dBm, reflected rl dB below it */
    void Steady(float32_t P_dBm, float32_t rl_dB){
        bridgeFwd_mV[0] = bridgeFwd_mV[1] = LineDbmToMV(P_dBm);
        bridgeRef_mV[0] = bridgeRef_mV[1] = LineDbmToMV(P_dBm - rl_dB);
    }
};

TEST_F(SWRBridgePowerTest, AD7991_ONLY(SteadyCarrierReadsItsPower)){
    Steady(40.0f, 9.54f);                 // 10 W, SWR 2
    Read(300);
    EXPECT_NEAR(ReadForwardPower(), 10.0f, 0.05f);
    EXPECT_NEAR(ReadSWR(), 2.0f, 0.02f);
}

TEST_F(SWRBridgePowerTest, AD7991_ONLY(ModulatedSignalAveragesInWatts)){
    // Half the readings at 10 W, half at 1 W: the average power is 5.5 W. The
    // mean in dB would be 35 dBm, 3.2 W.
    bridgeFwd_mV[0] = LineDbmToMV(40.0f); bridgeFwd_mV[1] = LineDbmToMV(30.0f);
    bridgeRef_mV[0] = LineDbmToMV(40.0f - 9.54f); bridgeRef_mV[1] = LineDbmToMV(30.0f - 9.54f);
    Read(300);
    EXPECT_NEAR(ReadForwardPower(), 5.5f, 0.3f);
    EXPECT_NEAR(ReadSWR(), 2.0f, 0.02f);
    // The power meter's bridge side: a 1 s mean of the same readings
    EXPECT_NEAR(PowerMeterBridgeAvg_W(millis()), 5.5f, 0.1f);
    EXPECT_NEAR(PowerMeterSWR(millis()), 2.0f, 0.02f);
}

TEST_F(SWRBridgePowerTest, AD7991_ONLY(FailedReadIsLeftOut)){
    Steady(40.0f, 20.0f);
    Read(300);
    // One pair of reads fails: readADCsingle() returns 65535, which in watts
    // would be astronomically large
    Adafruit_I2CDevice::setFailAfter(Adafruit_I2CDevice::getWriteThenReadCount());
    PerformSWRBridgeReading();
    Adafruit_I2CDevice::setFailAfter(-1);
    EXPECT_NEAR(ReadForwardPower(), 10.0f, 0.05f);
    EXPECT_TRUE(std::isfinite(ReadSWR()));
    EXPECT_LT(ReadSWR(), 1.3f);
}

TEST_F(SWRBridgePowerTest, AD7991_ONLY(SWRStaysFiniteWhenReflectedExceedsForward)){
    bridgeFwd_mV[0] = bridgeFwd_mV[1] = LineDbmToMV(30.0f);
    bridgeRef_mV[0] = bridgeRef_mV[1] = LineDbmToMV(31.0f);
    Read(300);
    EXPECT_TRUE(std::isfinite(ReadSWR()));
    EXPECT_GT(ReadSWR(), 100.0f);
}

#ifdef USE_ANALOG_SWR
// ================== ANALOG (DIODE DETECTOR) FRONT END ==================
// Forward detector on pin 26, reflected on pin 27, read by the Teensy's own ADC
// at 12 bits: 3300 mV is 4096 counts.

// Defined in LPFBoard.cpp, declared in no header
float32_t ReadADCFwdRaw(void);
float32_t ReadADCRefRaw(void);

class AnalogBridgeTest : public ::testing::Test {
protected:
    void SetUp() override {
        ResetAnalogRead();
        ASSERT_EQ(InitSWRControl(), ESUCCESS);
        ClearSWRBridgeStats();
        PowerMeterReset();
    }
    void TearDown() override {
        ResetAnalogRead();
    }
    void Pins(int fwdCounts, int refCounts){
        SetAnalogReadValue(26, fwdCounts);
        SetAnalogReadValue(27, refCounts);
    }
};

TEST_F(AnalogBridgeTest, InitSelectsTwelveBitsWithAveraging){
    EXPECT_EQ(GetAnalogReadResolution(), 12u);
    EXPECT_EQ(GetAnalogReadAveraging(), 16u);
    EXPECT_FALSE(bit_results.V12_LPF_AD7991_present);
}

TEST_F(AnalogBridgeTest, SampleReadsBothPinsInMillivolts){
    Pins(2048, 1024);                  // 1650 mV and 825 mV
    SampleSWRBridge();
    SampleSWRBridge();
    SWRBridgeStats st;
    GetSWRBridgeStats(&st);
    EXPECT_EQ(st.n, 2u);
    EXPECT_EQ(st.rejected, 0u);
    EXPECT_NEAR(st.fwdMean_mV, 1650.0f, 0.01f);
    EXPECT_NEAR(st.refMean_mV, 825.0f, 0.01f);
    EXPECT_NEAR(st.fwdSD_mV, 0.0f, 0.01f);
    EXPECT_EQ(GetAnalogReadCount(26), 2u);
    EXPECT_EQ(GetAnalogReadCount(27), 2u);
}

TEST_F(AnalogBridgeTest, TransmitReadingsFeedTheStatisticsAndTheRawAverage){
    Pins(1000, 200);
    for (int i = 0; i < 200; i++){
        PerformSWRBridgeReading();
        AddMillisTime(11);
    }
    SWRBridgeStats st;
    GetSWRBridgeStats(&st);
    EXPECT_EQ(st.n, 200u);
    EXPECT_NEAR(st.fwdMean_mV, 1000.0f * 3300.0f / 4096.0f, 0.01f);
    EXPECT_NEAR(st.refMean_mV, 200.0f * 3300.0f / 4096.0f, 0.01f);
    // The 0.1/0.9 running average of the counts has settled
    EXPECT_NEAR(ReadADCFwdRaw(), 1000.0f, 0.1f);
    EXPECT_NEAR(ReadADCRefRaw(), 200.0f, 0.1f);
    EXPECT_GT(ReadForwardPower(), 0.0f);
    EXPECT_GT(ReadSWR(), 1.0f);
}

TEST_F(AnalogBridgeTest, FullScaleReadingsAreCountedAsClipped){
    Pins(4095, 100);
    SampleSWRBridge();
    Pins(4094, 4095);
    SampleSWRBridge();
    Pins(4000, 100);
    PerformSWRBridgeReading();
    EXPECT_EQ(GetSWRBridgeClipped(), 2u);
    SWRBridgeStats st;
    GetSWRBridgeStats(&st);
    EXPECT_EQ(st.n, 3u) << "a clipped reading is still a reading";
    ClearSWRBridgeStats();
    EXPECT_EQ(GetSWRBridgeClipped(), 0u);
}

TEST_F(AnalogBridgeTest, ZeroIsLearnedFromQuietPinsOnly){
    float32_t f, r;
    EXPECT_FALSE(GetSWRBridgeZero(&f, &r)) << "no zero before the first reading";

    Pins(25, 50);                      // 20.1 mV, 40.3 mV
    SampleSWRBridgeZero();
    ASSERT_TRUE(GetSWRBridgeZero(&f, &r));
    EXPECT_NEAR(f, 25.0f * 3300.0f / 4096.0f, 0.01f);
    EXPECT_NEAR(r, 50.0f * 3300.0f / 4096.0f, 0.01f);

    // RF on a pin: left out
    Pins(25, 500);
    SampleSWRBridgeZero();
    GetSWRBridgeZero(&f, &r);
    EXPECT_NEAR(r, 50.0f * 3300.0f / 4096.0f, 0.01f);

    // A new offset is followed slowly
    Pins(0, 0);
    for (int i = 0; i < 200; i++) SampleSWRBridgeZero();
    GetSWRBridgeZero(&f, &r);
    EXPECT_NEAR(f, 0.0f, 0.01f);
    EXPECT_NEAR(r, 0.0f, 0.01f);

    // The zero does not touch the bridge statistics
    SWRBridgeStats st;
    GetSWRBridgeStats(&st);
    EXPECT_EQ(st.n, 0u);
}

// ---------- Power and SWR from the diode model ----------
#include "../src/PhoenixSketch/SWRDiode.h"

class AnalogBridgePowerTest : public AnalogBridgeTest {
protected:
    int32_t band;
    float32_t coupling[2];
    void SetUp() override {
        AnalogBridgeTest::SetUp();
        band = ED.currentBand[ED.activeVFO];
        ED.currentBand[ED.activeVFO] = BAND_20M;
        coupling[0] = ED.SWRDiode_Coupling_dB[BAND_20M][0];
        coupling[1] = ED.SWRDiode_Coupling_dB[BAND_20M][1];
        // Learn the zero as the radio does while receiving: 2 counts, 1.6 mV
        Pins(2, 2);
        for (int i = 0; i < 20; i++) SampleSWRBridgeZero();
    }
    void TearDown() override {
        ED.SWRDiode_Coupling_dB[BAND_20M][0] = coupling[0];
        ED.SWRDiode_Coupling_dB[BAND_20M][1] = coupling[1];
        ED.currentBand[ED.activeVFO] = band;
        AnalogBridgeTest::TearDown();
    }
    static int Counts(float32_t mV){ return (int)lroundf(mV * 4096.0f / 3300.0f); }
    /** Transmit long enough for the 0.1/0.9 running averages to settle */
    void Transmit(float32_t fwd_mV, float32_t ref_mV){
        Pins(Counts(fwd_mV), Counts(ref_mV));
        for (int i = 0; i < 200; i++){
            PerformSWRBridgeReading();
            AddMillisTime(11);
        }
    }
    static float32_t dBm(float32_t W){ return 10.0f * log10f(1000.0f * W); }
};

TEST_F(AnalogBridgePowerTest, BenchReadingsGiveTheMeterPower){
    // 20 m into 50 Ohm, 2026-11-24: HP363 dBm and the forward pin's mean (CAT BR)
    struct { float32_t meter_dBm, pin_mV; } bench[] = {
        {39.6f, 2268.8f}, {37.3f, 1712.1f}, {33.8f, 1109.3f}, {30.4f, 684.6f}, {27.2f, 415.1f},
    };
    for (auto &b : bench){
        Transmit(b.pin_mV, 1.6f);
        EXPECT_NEAR(dBm(ReadForwardPower()), b.meter_dBm, 0.4f) << "pin " << b.pin_mV << " mV";
        EXPECT_NEAR(ReadReflectedPower(), 0.0f, 1e-3f);
        EXPECT_NEAR(ReadSWR(), 1.0f, 0.01f) << "the dummy load: no reflection above the zero";
    }
}

TEST_F(AnalogBridgePowerTest, ReflectionStandardsReadTheirSWR){
    struct SWRDiodeChannel ch = {ED.SWRDiode_k[0], ED.SWRDiode_IsRL_V[0], ED.SWRDiode_nVt_V[0]};
    float32_t vpF = SWRDiodeVpFromPower(10.0f, 20.0f);
    float32_t zero = 2.0f * 3300.0f / 4096.0f;
    // 25.7 Ohm: |Gamma| 0.321, SWR 1.95; 90.8 Ohm: 0.290, SWR 1.82
    struct { float32_t gamma, swr; } std_[] = {{0.321f, 1.946f}, {0.290f, 1.817f}};
    for (auto &s : std_){
        Transmit(SWRDiodePinFromVp(vpF, zero, &ch), SWRDiodePinFromVp(s.gamma * vpF, zero, &ch));
        EXPECT_NEAR(ReadForwardPower(), 10.0f, 0.1f);
        EXPECT_NEAR(ReadReflectedPower(), 10.0f * s.gamma * s.gamma, 0.03f);
        EXPECT_NEAR(ReadSWR(), s.swr, 0.02f);
    }
}

TEST_F(AnalogBridgePowerTest, TheBandsCouplingScalesThePower){
    Transmit(1712.1f, 1.6f);
    float32_t p20 = ReadForwardPower();
    ED.SWRDiode_Coupling_dB[BAND_20M][0] = 21.0f;
    Transmit(1712.1f, 1.6f);
    EXPECT_NEAR(dBm(ReadForwardPower()) - dBm(p20), 1.0f, 0.02f);
}

TEST_F(AnalogBridgePowerTest, ThePowerMeterGetsTheModelsPower){
    Transmit(2268.8f, 1.6f);
    EXPECT_NEAR(PowerMeterBridgeAvg_W(millis()), ReadForwardPower(), 0.05f);
}
#endif // USE_ANALOG_SWR
