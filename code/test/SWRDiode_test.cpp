/**
 * Tests of the diode-detector model (SWRDiode.cpp). Analog builds only
 * (USE_ANALOG_SWR); in other builds the file compiles to nothing.
 */

#include <gtest/gtest.h>
#include "SDT.h"

#ifdef USE_ANALOG_SWR
#include "SWRDiode.h"
#include <math.h>

// The forward channel as fitted to the 20 m bench readings, 2026-11-24
static const struct SWRDiodeChannel BENCH = {0.809f, 3.16e-3f, SWRDIODE_NVT_V};

TEST(SWRDiode, LogI0MatchesTabulatedValues){
    EXPECT_NEAR(SWRDiodeLogI0(0.0f), 0.0f, 1e-7);
    EXPECT_NEAR(SWRDiodeLogI0(1.0f), logf(1.2660659f), 1e-6);
    EXPECT_NEAR(SWRDiodeLogI0(2.0f), logf(2.2795853f), 1e-6);
    EXPECT_NEAR(SWRDiodeLogI0(5.0f), logf(27.239872f), 1e-6);
    EXPECT_NEAR(SWRDiodeLogI0(10.0f), logf(2815.7166f), 1e-5);
    // Asymptotic: x - log(2 pi x)/2 + log(1 + 1/(8x) + 9/(128 x^2))
    EXPECT_NEAR(SWRDiodeLogI0(100.0f), 96.779726f, 1e-4);
    EXPECT_NEAR(SWRDiodeLogI0(-2.0f), SWRDiodeLogI0(2.0f), 1e-7) << "I0 is even";
}

TEST(SWRDiode, LogI0IsContinuousWhereTheApproximationsMeet){
    // 3.75 uses one formula and the next float above it the other
    float32_t above = std::nextafter(3.75f, 4.0f);
    EXPECT_NEAR(SWRDiodeLogI0(3.75f), SWRDiodeLogI0(above), 1e-6);
    EXPECT_NEAR(SWRDiodeLogI0(3.75f), logf(9.118945f), 1e-6);
}

TEST(SWRDiode, VcSolvesTheDetectorEquation){
    for (float32_t vp : {0.005f, 0.05f, 0.2f, 0.5f, 1.0f, 3.0f, 4.5f}){
        float32_t vc = SWRDiodeVcFromVp(vp, &BENCH);
        // Is*R_L * (I0(x) exp(-Vc/nVt) - 1) = Vc, compared in logs
        float32_t lhs = SWRDiodeLogI0(vp / BENCH.nvt_V) - vc / BENCH.nvt_V;
        float32_t rhs = log1pf(vc / BENCH.isrl_V);
        EXPECT_NEAR(lhs, rhs, 1e-4) << "Vp " << vp;
        EXPECT_GT(vc, 0.0f);
        EXPECT_LT(vc, vp);
    }
}

TEST(SWRDiode, VpAndVcRoundTrip){
    for (float32_t vp = 0.002f; vp < 6.0f; vp *= 1.3f){
        float32_t vc = SWRDiodeVcFromVp(vp, &BENCH);
        EXPECT_NEAR(SWRDiodeVpFromVc(vc, &BENCH), vp, 1e-4f * vp + 1e-6f) << "Vp " << vp;
    }
}

TEST(SWRDiode, VcRisesWithVp){
    float32_t last = 0.0f;
    for (float32_t vp = 0.001f; vp < 6.0f; vp *= 1.1f){
        float32_t vc = SWRDiodeVcFromVp(vp, &BENCH);
        EXPECT_GT(vc, last) << "Vp " << vp;
        last = vc;
    }
}

TEST(SWRDiode, SmallSignalsAreSquareLaw){
    // For Vp well below nVt: Vc = Is*R_L * x^2/4 / (1 + Is*R_L/nVt), x = Vp/nVt
    float32_t vp = 0.002f;
    float32_t x = vp / BENCH.nvt_V;
    float32_t expected = BENCH.isrl_V * x * x / 4.0f / (1.0f + BENCH.isrl_V / BENCH.nvt_V);
    EXPECT_NEAR(SWRDiodeVcFromVp(vp, &BENCH), expected, 0.01f * expected);
}

TEST(SWRDiode, LargeSignalsLoseANearlyConstantDrop){
    // Above a volt or so Vc follows Vp less a drop that changes only slowly
    float32_t d1 = 1.0f - SWRDiodeVcFromVp(1.0f, &BENCH);
    float32_t d3 = 3.0f - SWRDiodeVcFromVp(3.0f, &BENCH);
    EXPECT_GT(d1, 0.05f);
    EXPECT_LT(d1, 0.4f);
    EXPECT_NEAR(d3, d1, 0.05f);
}

TEST(SWRDiode, NoSignalReadsZero){
    EXPECT_EQ(SWRDiodeVcFromVp(0.0f, &BENCH), 0.0f);
    EXPECT_EQ(SWRDiodeVpFromVc(0.0f, &BENCH), 0.0f);
    EXPECT_EQ(SWRDiodeVpFromVc(-0.01f, &BENCH), 0.0f);
    EXPECT_EQ(SWRDiodeVpFromPin(1.0f, 1.3f, &BENCH), 0.0f) << "a pin below its zero";
}

TEST(SWRDiode, PinAndVpRoundTrip){
    for (float32_t vp : {0.3f, 1.0f, 3.2f}){
        float32_t pin = SWRDiodePinFromVp(vp, 1.3f, &BENCH);
        EXPECT_NEAR(SWRDiodeVpFromPin(pin, 1.3f, &BENCH), vp, 1e-4f * vp);
    }
}

TEST(SWRDiode, PowerAndVoltageAtTheTermination){
    // 10 W on the line, 20 dB coupler: 0.1 W into 52.3 Ohm, 3.234 V peak
    EXPECT_NEAR(SWRDiodeVpFromPower(10.0f, 20.0f), 3.2342f, 1e-3);
    EXPECT_NEAR(SWRDiodePower_W(3.2342f, 20.0f), 10.0f, 0.01f);
    // One dB more coupling is one dB more line power for the same voltage
    EXPECT_NEAR(SWRDiodePower_W(3.2342f, 21.0f), 10.0f * powf(10.0f, 0.1f), 0.01f);
    EXPECT_EQ(SWRDiodeVpFromPower(0.0f, 20.0f), 0.0f);
}

TEST(SWRDiode, ReproducesTheBenchReadings){
    // 20 m into 50 Ohm, Taidacent HP363 in dBm, forward pin mean from CAT BR.
    // The fit was within 0.3 dB of the meter at every point.
    struct { float32_t meter_dBm, pin_mV; } bench[] = {
        {39.6f, 2268.8f}, {37.3f, 1712.1f}, {33.8f, 1109.3f}, {30.4f, 684.6f}, {27.2f, 415.1f},
    };
    const float32_t zero_mV = 1.3f;
    for (auto &b : bench){
        float32_t vp = SWRDiodeVpFromPin(b.pin_mV, zero_mV, &BENCH);
        float32_t P = SWRDiodePower_W(vp, SWRDIODE_COUPLING_DB);
        float32_t P_dBm = 10.0f * log10f(1000.0f * P);
        EXPECT_NEAR(P_dBm, b.meter_dBm, 0.35f) << "pin " << b.pin_mV << " mV";
    }
}

TEST(SWRDiode, GammaOfTheReflectionStandards){
    // 25.7 Ohm: |Gamma| = 24.3/75.7 = 0.321, SWR 1.95; 90.8 Ohm: 0.290, SWR 1.82
    float32_t vpF = 3.0f;
    EXPECT_NEAR(SWRDiodeGamma(vpF, 0.321f * vpF, 20.0f, 20.0f), 0.321f, 1e-5);
    EXPECT_NEAR(SWRDiodeSWR(0.321f), 1.946f, 1e-3);
    EXPECT_NEAR(SWRDiodeSWR(0.290f), 1.817f, 1e-3);
    // A reflected coupler 1 dB looser reads 1 dB low: Gamma corrects it
    float32_t vpR = 0.321f * vpF / powf(10.0f, 1.0f / 20.0f);
    EXPECT_NEAR(SWRDiodeGamma(vpF, vpR, 20.0f, 21.0f), 0.321f, 1e-5);
}

TEST(SWRDiode, SWRStaysFiniteAndSane){
    EXPECT_EQ(SWRDiodeGamma(0.0f, 1.0f, 20.0f, 20.0f), 0.0f) << "no forward voltage";
    EXPECT_FLOAT_EQ(SWRDiodeSWR(0.0f), 1.0f);
    EXPECT_FLOAT_EQ(SWRDiodeSWR(-0.1f), 1.0f);
    EXPECT_TRUE(std::isfinite(SWRDiodeSWR(1.5f)));
    EXPECT_GT(SWRDiodeSWR(1.5f), 100.0f);
}

#endif // USE_ANALOG_SWR
