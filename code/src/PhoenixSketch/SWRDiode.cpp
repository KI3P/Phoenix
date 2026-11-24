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

#endif // USE_ANALOG_SWR
