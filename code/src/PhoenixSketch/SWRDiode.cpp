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
#include "SDT.h"

#ifdef USE_ANALOG_SWR
#include "SWRDiode.h"

#define SOLVE_ITERATIONS 48   // bisection: 2^-48 of the bracket, below float resolution

float32_t SWRDiodeLogI0(float32_t x){
    if (x < 0.0f) x = -x;
    if (x <= 3.75f){
        // A&S 9.8.1
        float32_t t = x / 3.75f;
        t = t * t;
        float32_t i0 = 1.0f + t*(3.5156229f + t*(3.0899424f + t*(1.2067492f
                     + t*(0.2659732f + t*(0.0360768f + t*0.0045813f)))));
        return logf(i0);
    }
    // A&S 9.8.2: sqrt(x) * exp(-x) * I0(x)
    float32_t t = 3.75f / x;
    float32_t p = 0.39894228f + t*(0.01328592f + t*(0.00225319f + t*(-0.00157565f
                + t*(0.00916281f + t*(-0.02057706f + t*(0.02635537f
                + t*(-0.01647633f + t*0.00392377f)))))));
    return x - 0.5f * logf(x) + logf(p);
}

/**
 * The detector equation in logs, positive while Vc is below its solution:
 *     log I0(Vp/nVt) - Vc/nVt - log(1 + Vc/(Is*R_L))
 */
static float32_t Residual(float32_t logI0x, float32_t vc, const struct SWRDiodeChannel *ch){
    return logI0x - vc / ch->nvt_V - log1pf(vc / ch->isrl_V);
}

static bool ValidChannel(const struct SWRDiodeChannel *ch){
    return ch->nvt_V > 0.0f && ch->isrl_V > 0.0f;
}

float32_t SWRDiodeVcFromVp(float32_t vp_V, const struct SWRDiodeChannel *ch){
    if (vp_V <= 0.0f) return 0.0f;
    if (!ValidChannel(ch)) return vp_V;
    // The residual falls with Vc: positive at 0 (log I0 >= 0), negative at Vp
    // (log I0(x) <= x). Bisect between them.
    float32_t logI0x = SWRDiodeLogI0(vp_V / ch->nvt_V);
    float32_t lo = 0.0f, hi = vp_V;
    for (int i = 0; i < SOLVE_ITERATIONS; i++){
        float32_t mid = 0.5f * (lo + hi);
        if (Residual(logI0x, mid, ch) > 0.0f) lo = mid;
        else hi = mid;
    }
    return 0.5f * (lo + hi);
}

float32_t SWRDiodeVpFromVc(float32_t vc_V, const struct SWRDiodeChannel *ch){
    if (vc_V <= 0.0f) return 0.0f;
    if (!ValidChannel(ch)) return vc_V;
    // log I0(x) = Vc/nVt + log(1 + Vc/(Is*R_L)) = L, for x = Vp/nVt
    float32_t L = vc_V / ch->nvt_V + log1pf(vc_V / ch->isrl_V);
    // log I0(x) <= x, so x >= L; and it is above x - log(2*pi*x)/2, so a bracket
    // a few units above L holds the solution. Widen it if not.
    float32_t lo = L;
    float32_t hi = L + 0.5f * logf(6.2832f * (L + 1.0f)) + 2.0f;
    while (SWRDiodeLogI0(hi) < L) hi *= 2.0f;
    for (int i = 0; i < SOLVE_ITERATIONS; i++){
        float32_t mid = 0.5f * (lo + hi);
        if (SWRDiodeLogI0(mid) < L) lo = mid;
        else hi = mid;
    }
    return 0.5f * (lo + hi) * ch->nvt_V;
}

float32_t SWRDiodeVpFromPin(float32_t pin_mV, float32_t zero_mV, const struct SWRDiodeChannel *ch){
    if (ch->k <= 0.0f) return 0.0f;
    float32_t vc = (pin_mV - zero_mV) / 1000.0f / ch->k;
    return SWRDiodeVpFromVc(vc, ch);
}

float32_t SWRDiodePinFromVp(float32_t vp_V, float32_t zero_mV, const struct SWRDiodeChannel *ch){
    return zero_mV + 1000.0f * ch->k * SWRDiodeVcFromVp(vp_V, ch);
}

float32_t SWRDiodePower_W(float32_t vp_V, float32_t coupling_dB){
    return powf(10.0f, coupling_dB / 10.0f) * vp_V * vp_V / (2.0f * SWRDIODE_TERM_OHMS);
}

float32_t SWRDiodeVpFromPower(float32_t P_W, float32_t coupling_dB){
    if (P_W <= 0.0f) return 0.0f;
    return sqrtf(2.0f * SWRDIODE_TERM_OHMS * P_W / powf(10.0f, coupling_dB / 10.0f));
}

float32_t SWRDiodeGamma(float32_t vpF_V, float32_t vpR_V, float32_t cF_dB, float32_t cR_dB){
    if (vpF_V <= 0.0f) return 0.0f;
    if (vpR_V <= 0.0f) return 0.0f;
    return (vpR_V / vpF_V) * powf(10.0f, (cR_dB - cF_dB) / 20.0f);
}

float32_t SWRDiodeSWR(float32_t gamma){
    if (gamma < 0.0f) gamma = 0.0f;
    if (gamma > SWRDIODE_MAX_GAMMA) gamma = SWRDIODE_MAX_GAMMA;
    return (1.0f + gamma) / (1.0f - gamma);
}

// ---------------------------------------------------------------- calibration

#define FIT_MISS_DB 99.0f          // the error counted for a point the model cannot reach
#define FIT_K_MIN   0.05f
#define FIT_K_MAX   1.5f
#define FIT_LOG_ISRL_MIN -6.0f     // 1 uV
#define FIT_LOG_ISRL_MAX  0.0f     // 1 V
#define FIT_LOG_ISRL_STEP 0.5f
#define FIT_GOLDEN_ITERATIONS 30
static const float32_t GOLDEN = 0.6180340f;

float32_t SWRDiodeErrorDB(const struct SWRDiodePoint *pts, int n, float32_t zero_mV,
                          const struct SWRDiodeChannel *ch, float32_t coupling_dB,
                          float32_t *worst_dB){
    float32_t sum = 0.0f, worst = 0.0f;
    for (int i = 0; i < n; i++){
        float32_t vp = SWRDiodeVpFromPin(pts[i].pin_mV, zero_mV, ch);
        float32_t e = FIT_MISS_DB;
        if ((vp > 0.0f) && (pts[i].line_W > 0.0f))
            e = 10.0f * log10f(SWRDiodePower_W(vp, coupling_dB) / pts[i].line_W);
        sum += e * e;
        if (fabsf(e) > worst) worst = fabsf(e);
    }
    if (worst_dB) *worst_dB = worst;
    return (n > 0) ? sqrtf(sum / n) : 0.0f;
}

/** PRIVATE: the shape fit's objective, rms dB for one k and log10(Is*R_L) */
struct ShapeProblem {
    const struct SWRDiodePoint *pts;
    int n;
    float32_t zero_mV, coupling_dB, nvt_V;
};

static float32_t ShapeError(const ShapeProblem *p, float32_t k, float32_t logIsrl){
    struct SWRDiodeChannel ch = {k, powf(10.0f, logIsrl), p->nvt_V};
    return SWRDiodeErrorDB(p->pts, p->n, p->zero_mV, &ch, p->coupling_dB, NULL);
}

/** PRIVATE: the best k for one Is*R_L, by golden-section search; error in *err */
static float32_t BestK(const ShapeProblem *p, float32_t logIsrl, float32_t *err){
    float32_t a = FIT_K_MIN, b = FIT_K_MAX;
    float32_t x1 = b - GOLDEN * (b - a), x2 = a + GOLDEN * (b - a);
    float32_t f1 = ShapeError(p, x1, logIsrl), f2 = ShapeError(p, x2, logIsrl);
    for (int i = 0; i < FIT_GOLDEN_ITERATIONS; i++){
        if (f1 < f2){
            b = x2; x2 = x1; f2 = f1;
            x1 = b - GOLDEN * (b - a); f1 = ShapeError(p, x1, logIsrl);
        } else {
            a = x1; x1 = x2; f1 = f2;
            x2 = a + GOLDEN * (b - a); f2 = ShapeError(p, x2, logIsrl);
        }
    }
    float32_t k = 0.5f * (a + b);
    *err = ShapeError(p, k, logIsrl);
    return k;
}

struct SWRDiodeFit SWRDiodeFitShape(const struct SWRDiodePoint *pts, int n, float32_t zero_mV,
                                    float32_t coupling_dB, float32_t nvt_V){
    struct SWRDiodeFit fit = {false, 0, 0, coupling_dB, 0, 0};
    if ((n < 3) || (n > SWRDIODE_FIT_MAX_POINTS) || (nvt_V <= 0.0f)) return fit;
    ShapeProblem p = {pts, n, zero_mV, coupling_dB, nvt_V};

    // Coarse: every half decade of Is*R_L
    float32_t bestU = FIT_LOG_ISRL_MIN, bestErr = 1e30f;
    for (float32_t u = FIT_LOG_ISRL_MIN; u <= FIT_LOG_ISRL_MAX + 1e-3f; u += FIT_LOG_ISRL_STEP){
        float32_t e;
        BestK(&p, u, &e);
        if (e < bestErr){ bestErr = e; bestU = u; }
    }
    // Fine: golden-section search on log10(Is*R_L) around the best
    float32_t a = fmaxf(bestU - FIT_LOG_ISRL_STEP, FIT_LOG_ISRL_MIN);
    float32_t b = fminf(bestU + FIT_LOG_ISRL_STEP, FIT_LOG_ISRL_MAX);
    float32_t x1 = b - GOLDEN * (b - a), x2 = a + GOLDEN * (b - a), f1, f2;
    BestK(&p, x1, &f1);
    BestK(&p, x2, &f2);
    for (int i = 0; i < FIT_GOLDEN_ITERATIONS; i++){
        if (f1 < f2){
            b = x2; x2 = x1; f2 = f1;
            x1 = b - GOLDEN * (b - a); BestK(&p, x1, &f1);
        } else {
            a = x1; x1 = x2; f1 = f2;
            x2 = a + GOLDEN * (b - a); BestK(&p, x2, &f2);
        }
    }
    float32_t u = 0.5f * (a + b), err;
    fit.k = BestK(&p, u, &err);
    fit.isrl_V = powf(10.0f, u);
    struct SWRDiodeChannel ch = {fit.k, fit.isrl_V, nvt_V};
    fit.rms_dB = SWRDiodeErrorDB(pts, n, zero_mV, &ch, coupling_dB, &fit.worst_dB);
    fit.valid = fit.rms_dB < FIT_MISS_DB / 2;
    return fit;
}

struct SWRDiodeFit SWRDiodeFitCoupling(const struct SWRDiodePoint *pts, int n, float32_t zero_mV,
                                       const struct SWRDiodeChannel *ch){
    struct SWRDiodeFit fit = {false, ch->k, ch->isrl_V, 0, 0, 0};
    float32_t sum = 0.0f;
    int used = 0;
    for (int i = 0; i < n; i++){
        float32_t vp = SWRDiodeVpFromPin(pts[i].pin_mV, zero_mV, ch);
        if ((vp <= 0.0f) || (pts[i].line_W <= 0.0f)) continue;
        sum += 10.0f * log10f(pts[i].line_W * 2.0f * SWRDIODE_TERM_OHMS / (vp * vp));
        used++;
    }
    if (used == 0) return fit;
    fit.coupling_dB = sum / used;
    fit.rms_dB = SWRDiodeErrorDB(pts, n, zero_mV, ch, fit.coupling_dB, &fit.worst_dB);
    fit.valid = true;
    return fit;
}

float32_t SWRDiodeResistorGamma(float32_t ohms){
    return (ohms - 50.0f) / (ohms + 50.0f);
}

bool SWRDiodeStandardsScale(float32_t rhoLo, float32_t rhoHi, float32_t gammaLo, float32_t gammaHi,
                            float32_t *scale, float32_t *leak){
    if (!(gammaLo < 0.0f) || !(gammaHi > 0.0f)) return false;
    float32_t s = (rhoHi + rhoLo) / (gammaHi - gammaLo);
    if (!(s > 0.0f)) return false;
    *scale = s;
    *leak = rhoHi / s - gammaHi;
    return true;
}

#endif // USE_ANALOG_SWR
