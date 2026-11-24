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
#ifndef SWRDIODE_H
#define SWRDIODE_H

#ifdef USE_ANALOG_SWR

/**
 * The diode-detector SWR bridge (USE_ANALOG_SWR): a model of each detector, from
 * the pin voltage the Teensy reads back to the power on the line. Pure functions:
 * no hardware and no globals.
 *
 * The circuit, per channel (K9HZ LPF board, option 2):
 *
 *   coupler -> 52.3 Ohm termination -> BAS70 -> hold capacitor (10 nF) -> load
 *              (R20 / R28)                       Vc                  (pot + 10k)
 *                                                 pot wiper -> Teensy pin = k * Vc
 *
 * The termination sees a sine of peak Vp. The diode charges the capacitor to Vc,
 * a little below Vp; how far below is set by the diode's current against the
 * load's. For an ideal exponential diode in a peak detector the average diode
 * current equals the load current Vc/R_L, which gives the exact relation
 *
 *     Is * R_L * ( I0(Vp/nVt) * exp(-Vc/nVt) - 1 ) = Vc
 *
 * with I0 the modified Bessel function of order 0, Is the diode's saturation
 * current and nVt its ideality factor times the thermal voltage. Only the product
 * Is * R_L matters. At high level Vc is Vp less a nearly constant drop (about
 * 0.15 V on the bench); at low level Vc goes as Vp squared, which is the dead
 * zone below a few hundred mV.
 *
 * Each channel has three numbers: k (the pot's ratio), Is * R_L and nVt.
 * nVt is held at SWRDIODE_NVT_V; the bench fit (20 m, 0.5 to 9 W, HP363) gave
 * k = 0.81 and Is * R_L = 3.2 mV with that value, within 0.3 dB everywhere.
 *
 * The coupler takes C dB off the line, so the line power is
 *
 *     P = 10^(C/10) * Vp^2 / (2 * 52.3)
 *
 * and the reflection coefficient from the two channels' peak voltages is
 *
 *     |Gamma| = (Vp_r / Vp_f) * 10^((C_r - C_f) / 20)
 */

#define SWRDIODE_NVT_V          0.027f   // n * kT/q for the BAS70, volts
#define SWRDIODE_TERM_OHMS      52.3f    // the coupler's termination, R20 / R28
#define SWRDIODE_COUPLING_DB    20.0f    // nominal coupler loss, line to termination
#define SWRDIODE_MAX_GAMMA      0.999f   // |Gamma| is held below this for the SWR

// ED.SWRDiode_CalFlags[band] bits
#define SWRDIODE_CAL_FWD        0x01     // forward coupling measured on this band (a wattmeter)
#define SWRDIODE_CAL_REF        0x02     // reflected coupling measured on this band (the standards)

/** One detector channel */
struct SWRDiodeChannel {
    float32_t k;        // pin volts per hold-capacitor volt (the pot's ratio)
    float32_t isrl_V;   // diode saturation current times load resistance, volts
    float32_t nvt_V;    // diode ideality factor times thermal voltage, volts
};

/**
 * @brief Natural log of I0(x), the modified Bessel function of order 0
 * @param x Argument, x >= 0 (negative x is treated as -x; I0 is even)
 * @note Abramowitz and Stegun 9.8.1 and 9.8.2, relative error below 2e-7.
 *       In logs, so x of a few hundred does not overflow.
 */
float32_t SWRDiodeLogI0(float32_t x);

/**
 * @brief Hold-capacitor voltage for a peak RF voltage at the diode
 * @param vp_V Peak voltage across the termination, volts
 * @return Vc in volts; 0 for vp_V <= 0
 */
float32_t SWRDiodeVcFromVp(float32_t vp_V, const struct SWRDiodeChannel *ch);

/**
 * @brief Peak RF voltage at the diode for a hold-capacitor voltage
 * @param vc_V Hold-capacitor voltage, volts
 * @return Vp in volts; 0 for vc_V <= 0
 */
float32_t SWRDiodeVpFromVc(float32_t vc_V, const struct SWRDiodeChannel *ch);

/**
 * @brief Peak RF voltage at the diode from the Teensy pin's reading
 * @param pin_mV Pin voltage, mV
 * @param zero_mV Pin voltage with no RF, mV
 * @return Vp in volts; 0 at or below the zero
 */
float32_t SWRDiodeVpFromPin(float32_t pin_mV, float32_t zero_mV, const struct SWRDiodeChannel *ch);

/**
 * @brief The pin voltage the model predicts for a peak RF voltage
 * @return Pin voltage in mV, including the zero
 */
float32_t SWRDiodePinFromVp(float32_t vp_V, float32_t zero_mV, const struct SWRDiodeChannel *ch);

/**
 * @brief Power on the line for a peak voltage at the termination
 * @param coupling_dB The coupler's loss from the line to the termination
 * @return Watts
 */
float32_t SWRDiodePower_W(float32_t vp_V, float32_t coupling_dB);

/**
 * @brief Peak voltage at the termination for a power on the line
 * @return Volts; 0 for P_W <= 0
 */
float32_t SWRDiodeVpFromPower(float32_t P_W, float32_t coupling_dB);

/**
 * @brief Magnitude of the reflection coefficient from the two channels
 * @param vpF_V, vpR_V Peak voltages at the forward and reflected terminations
 * @param cF_dB, cR_dB The forward and reflected couplings
 * @return |Gamma|, not limited to 1 (measurement error can take it over); 0 with
 *         no forward voltage
 */
float32_t SWRDiodeGamma(float32_t vpF_V, float32_t vpR_V, float32_t cF_dB, float32_t cR_dB);

/**
 * @brief SWR from |Gamma|, with |Gamma| held to 0..SWRDIODE_MAX_GAMMA
 */
float32_t SWRDiodeSWR(float32_t gamma);

#endif // USE_ANALOG_SWR
#endif // SWRDIODE_H
