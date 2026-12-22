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


// ---------------------------------------------------------------- calibration

/** Points for a channel at the given line powers, as the radio would read them */
static int MakePoints(struct SWRDiodePoint *pts, const float32_t *watts, int n,
                      const struct SWRDiodeChannel *ch, float32_t coupling_dB, float32_t zero_mV){
    for (int i = 0; i < n; i++){
        pts[i].line_W = watts[i];
        pts[i].pin_mV = SWRDiodePinFromVp(SWRDiodeVpFromPower(watts[i], coupling_dB), zero_mV, ch);
    }
    return n;
}

TEST(SWRDiodeCal, ErrorIsZeroForTheChannelThatMadeThePoints){
    const float32_t W[] = {10, 5, 2, 1, 0.5f};
    struct SWRDiodePoint pts[5];
    MakePoints(pts, W, 5, &BENCH, 20.0f, 1.3f);
    float32_t worst;
    EXPECT_NEAR(SWRDiodeErrorDB(pts, 5, 1.3f, &BENCH, 20.0f, &worst), 0.0f, 1e-3);
    EXPECT_NEAR(worst, 0.0f, 2e-3);
    // One dB more coupling reads one dB high everywhere
    EXPECT_NEAR(SWRDiodeErrorDB(pts, 5, 1.3f, &BENCH, 21.0f, &worst), 1.0f, 1e-3);
}

TEST(SWRDiodeCal, ShapeFitRecoversTheChannel){
    // A channel unlike the default, read from 10 W down to 0.5 W
    const struct SWRDiodeChannel truth = {0.62f, 8.0e-3f, SWRDIODE_NVT_V};
    const float32_t W[] = {10, 7, 5, 3.5f, 2.5f, 1.8f, 1.2f, 0.8f, 0.5f};
    struct SWRDiodePoint pts[9];
    MakePoints(pts, W, 9, &truth, 20.0f, 1.3f);
    struct SWRDiodeFit f = SWRDiodeFitShape(pts, 9, 1.3f, 20.0f, SWRDIODE_NVT_V);
    ASSERT_TRUE(f.valid);
    EXPECT_NEAR(f.k, 0.62f, 0.01f);
    EXPECT_NEAR(log10f(f.isrl_V), log10f(8.0e-3f), 0.15f);
    EXPECT_LT(f.rms_dB, 0.01f);
    EXPECT_LT(f.worst_dB, 0.02f);
}

TEST(SWRDiodeCal, ShapeFitOfTheBenchReadings){
    // 20 m, HP363, 2026-11-24: the fit the defaults came from
    struct SWRDiodePoint pts[] = {
        {2268.8f, 9.1201f}, {1712.1f, 5.3703f}, {1109.3f, 2.3988f}, {684.6f, 1.0965f}, {415.1f, 0.52481f},
    };
    struct SWRDiodeFit f = SWRDiodeFitShape(pts, 5, 1.3f, 20.0f, SWRDIODE_NVT_V);
    ASSERT_TRUE(f.valid);
    EXPECT_NEAR(f.k, 0.809f, 0.02f);
    EXPECT_LT(f.rms_dB, 0.2f);
    EXPECT_LT(f.worst_dB, 0.35f);
}

/**
 * Level 3's wattmeter points on a PA that saturates in CW: radio 1's stored
 * 160 m curve (P_sat 8.1 W, k 12.3, shape 1.53), whose first 8 dB of
 * attenuation hardly change the power. Each reading is entered 0.1 dB off,
 * alternately high and low, as a wattmeter entry can be.
 */
static int Level3Points(struct SWRDiodePoint *pts, const float32_t *atten_dB, int n,
                        const struct SWRDiodeChannel *ch){
    const double Psat_W = 8.101, k = 12.346, s = 1.5326;
    int m = 0;
    for (int i = 0; i < n; i++){
        double z = pow(k * pow(10.0, -atten_dB[i] / 10.0), s);
        float32_t P = (float32_t)(Psat_W * pow(tanh(z), 1.0 / s));
        if (P < 0.4f) continue;                     // AUTO_DIODE_METER_MIN_W
        float32_t entered = P * powf(10.0f, ((i % 2) ? -0.1f : 0.1f) / 10.0f);
        pts[m].pin_mV = SWRDiodePinFromVp(SWRDiodeVpFromPower(P, 20.0f), 1.3f, ch);
        pts[m].line_W = entered;
        m++;
    }
    return m;
}

TEST(SWRDiodeCal, Level3AttenuationsReachTheDetectorFitsRange){
    const struct SWRDiodeChannel truth = {0.62f, 8.0e-3f, SWRDIODE_NVT_V};
    // The level 3 list in HardwareSm_PowerAutoCalibration.cpp, without the drift repeat
    const float32_t atten[] = {0, 4, 8, 11, 14, 17, 20, 22};
    struct SWRDiodePoint pts[8];
    int n = Level3Points(pts, atten, 8, &truth);
    ASSERT_EQ(n, 8);
    float32_t hi = pts[0].line_W, lo = pts[0].line_W;
    for (int i = 1; i < n; i++){
        hi = fmaxf(hi, pts[i].line_W);
        lo = fminf(lo, pts[i].line_W);
    }
    EXPECT_GT(10.0f * log10f(hi / lo), 10.0f) << "the fit needs 6 dB or more";
    struct SWRDiodeFit f = SWRDiodeFitShape(pts, n, 1.3f, 20.0f, SWRDIODE_NVT_V);
    ASSERT_TRUE(f.valid);
    EXPECT_NEAR(f.k, 0.62f, 0.03f);
    EXPECT_LT(f.rms_dB, 0.15f);
    // The model then reads the line within 0.15 dB from 0.5 to 8 W
    struct SWRDiodeChannel fitted = {f.k, f.isrl_V, SWRDIODE_NVT_V};
    for (float32_t P = 0.5f; P <= 8.0f; P *= 1.25f){
        float32_t pin = SWRDiodePinFromVp(SWRDiodeVpFromPower(P, 20.0f), 1.3f, &truth);
        float32_t read = SWRDiodePower_W(SWRDiodeVpFromPin(pin, 1.3f, &fitted), 20.0f);
        EXPECT_NEAR(10.0f * log10f(read / P), 0.0f, 0.15f) << P << " W";
    }
}

TEST(SWRDiodeCal, Level3EarlierAttenuationsSpanTooLittle){
    // The list before 2026-12-21: 0 to 13 dB stays near saturation
    const struct SWRDiodeChannel truth = {0.62f, 8.0e-3f, SWRDIODE_NVT_V};
    const float32_t atten[] = {0, 2, 4, 6, 8, 10, 13};
    struct SWRDiodePoint pts[7];
    int n = Level3Points(pts, atten, 7, &truth);
    float32_t hi = pts[0].line_W, lo = pts[0].line_W;
    for (int i = 1; i < n; i++){
        hi = fmaxf(hi, pts[i].line_W);
        lo = fminf(lo, pts[i].line_W);
    }
    EXPECT_LT(10.0f * log10f(hi / lo), 3.0f) << "under the 6 dB the fit needs";
}

TEST(SWRDiodeCal, ShapeFitNeedsThreePoints){
    struct SWRDiodePoint pts[] = {{2268.8f, 9.12f}, {1712.1f, 5.37f}};
    EXPECT_FALSE(SWRDiodeFitShape(pts, 2, 1.3f, 20.0f, SWRDIODE_NVT_V).valid);
}

TEST(SWRDiodeCal, CouplingFitFromOneMeterPoint){
    // The coupler on another band takes 21.3 dB
    const float32_t W[] = {10};
    struct SWRDiodePoint pts[1];
    MakePoints(pts, W, 1, &BENCH, 21.3f, 1.3f);
    struct SWRDiodeFit f = SWRDiodeFitCoupling(pts, 1, 1.3f, &BENCH);
    ASSERT_TRUE(f.valid);
    EXPECT_NEAR(f.coupling_dB, 21.3f, 0.01f);
    EXPECT_LT(f.rms_dB, 0.01f);
}

TEST(SWRDiodeCal, CouplingFitAveragesSeveralPointsInDB){
    struct SWRDiodePoint pts[2];
    const float32_t W[] = {10, 2};
    MakePoints(pts, W, 2, &BENCH, 20.0f, 1.3f);
    pts[0].line_W *= powf(10.0f, 0.02f);      // the meter reads 0.2 dB high here
    pts[1].line_W /= powf(10.0f, 0.02f);      // and 0.2 dB low here
    struct SWRDiodeFit f = SWRDiodeFitCoupling(pts, 2, 1.3f, &BENCH);
    EXPECT_NEAR(f.coupling_dB, 20.0f, 0.01f);
    EXPECT_NEAR(f.rms_dB, 0.2f, 0.01f);
}

TEST(SWRDiodeCal, CouplingFitWithNothingAboveTheZero){
    struct SWRDiodePoint pts[] = {{1.0f, 10.0f}};
    EXPECT_FALSE(SWRDiodeFitCoupling(pts, 1, 1.3f, &BENCH).valid);
}

TEST(SWRDiodeCal, ResistorGamma){
    EXPECT_NEAR(SWRDiodeResistorGamma(25.7f), -0.3210f, 1e-4);
    EXPECT_NEAR(SWRDiodeResistorGamma(90.8f), 0.2898f, 1e-4);
    EXPECT_NEAR(SWRDiodeResistorGamma(50.0f), 0.0f, 1e-7);
}

TEST(SWRDiodeCal, StandardsGiveTheScaleAndTheLeak){
    float32_t gLo = SWRDiodeResistorGamma(25.7f), gHi = SWRDiodeResistorGamma(90.8f);
    // A reflected channel reading 8 % high (0.67 dB), and a leak of 0.02 (34 dB directivity)
    float32_t s = 1.08f, d = 0.02f;
    float32_t rhoLo = s * fabsf(gLo + d), rhoHi = s * fabsf(gHi + d);
    float32_t scale, leak;
    ASSERT_TRUE(SWRDiodeStandardsScale(rhoLo, rhoHi, gLo, gHi, &scale, &leak));
    EXPECT_NEAR(scale, s, 1e-4);
    EXPECT_NEAR(leak, d, 1e-4);
    // Without a leak both standards read the same scale
    ASSERT_TRUE(SWRDiodeStandardsScale(s * -gLo, s * gHi, gLo, gHi, &scale, &leak));
    EXPECT_NEAR(scale, s, 1e-4);
    EXPECT_NEAR(leak, 0.0f, 1e-4);
}

TEST(SWRDiodeCal, StandardsMustBeOneEachSideOfFiftyOhms){
    float32_t scale, leak;
    EXPECT_FALSE(SWRDiodeStandardsScale(0.3f, 0.3f, 0.29f, 0.29f, &scale, &leak));
    EXPECT_FALSE(SWRDiodeStandardsScale(0.0f, 0.0f, -0.32f, 0.29f, &scale, &leak));
}

#endif // USE_ANALOG_SWR
