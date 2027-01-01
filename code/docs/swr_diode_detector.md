# SWR bridge with diode detectors (`USE_ANALOG_SWR`)

How the firmware reads power and SWR when the K9HZ LPF board's bridge is built with
diode detectors read by the Teensy's own ADC, instead of the AD8307 log amplifiers and
the AD7991. Everything here is compiled only with `#define USE_ANALOG_SWR` in
`Config.h`; without it the AD7991/AD8307 path is unchanged.

## 1. The hardware

K9HZ LPF control board, option 2, per channel (forward / reflected):

```
coupler ──► 52.3 Ω termination ──► BAS70 ──► 10 nF hold cap ──► 22k pot + 10k
            (R20 / R28)            (D1/D2)   (C149 / C156)       (RV19 / RV27, R26 / R29)
                                                 Vc                    │ wiper
                                                                       ▼
                                              Teensy pin 26 (A12, forward) / 27 (A13, reflected)
```

The AD7991, the REF3440 and the AD8307s are not fitted. A 10 nF capacitor from each
Teensy pin to ground is recommended; it and the 10k series resistor make a 100 µs filter.

The coupler takes about 20 dB off the line. The termination then sees a sine of peak
`Vp`, the diode charges the hold capacitor to `Vc` a little below it, and the pot passes
`k · Vc` to the pin (`k` about 0.8 as built).

## 2. The detector model (`SWRDiode.h`)

For an exponential diode in a peak detector the mean diode current equals the load
current, which gives the exact relation

$$
I_s R_L \left( I_0\!\left(\tfrac{V_p}{nV_t}\right) e^{-V_c/nV_t} - 1 \right) = V_c
$$

with `I0` the modified Bessel function of order 0. Only the product `Is·RL` matters.
Each channel has three numbers: `k`, `Is·RL` and `nVt` (held at 27 mV). At high level
`Vc` is `Vp` less a nearly constant drop of about 0.15 V; at low level `Vc` goes as
`Vp²`, the detectors' dead zone below a few hundred mV of `Vp`.

The firmware solves the equation both ways by bisection in logs (`SWRDiodeVcFromVp`,
`SWRDiodeVpFromVc`). From the pin:

$$
V_c = \frac{V_\text{pin} - V_\text{zero}}{k}, \qquad
P_\text{line} = 10^{C/10}\,\frac{V_p^2}{2 \cdot 52.3}, \qquad
|\Gamma| = \frac{V_{p,r}}{V_{p,f}}\;10^{(C_r - C_f)/20}
$$

with `C_f`, `C_r` the band's forward and reflected couplings.

Bench check, 20 m into 50 Ω with a Taidacent HP363 (2026-11-24): with `k` 0.809 and
`Is·RL` 3.16 mV the model reads every point from 0.5 W to 9 W within 0.3 dB of the meter.

## 3. What the firmware does

| Where | What |
| --- | --- |
| `LPFBoard.cpp` `InitSWRControl` | ADC at 12 bits, 16× hardware averaging |
| `LPFBoard.cpp` `PerformSWRBridgeReading` | every 10 ms while transmitting: both pins, into the bridge statistics (CAT `BR`) and through `DiodeLinePowers()` to forward and reflected power, averaged in watts; SWR from the averages |
| `LPFBoard.cpp` `SampleSWRBridgeZero` | every 100 ms while receiving (`DSP.cpp`): each pin's no-RF voltage, a running average; readings above 100 mV are left out |
| `LPFBoard.cpp` `GetSWRBridgeClipped` | readings at the ADC's 3.3 V full scale since the last clear |
| `ATUTune.cpp` | the tuner's |Γ| through the model; tune power at least 10 W (`ATU_DIODE_MIN_TUNE_POWER_W`), so a reflection of a few percent clears the dead zone; NO CAL only when a parameter is out of range |
| `HardwareSm_PowerAutoCalibration.cpp` | the AUTO calibration on the diode model (Section 4) |
| `MainBoard_Display.cpp` | self-test row "SWR bridge, analog diode" with both pins' no-RF voltage |

Stored per radio (`ED`, saved as JSON): `SWRDiode_k[2]`, `SWRDiode_IsRL_V[2]`,
`SWRDiode_nVt_V[2]` (index 0 forward, 1 reflected); per band
`SWRDiode_Coupling_dB[band][2]`, `SWRDiode_CalFlags` (`SWRDIODE_CAL_FWD`,
`SWRDIODE_CAL_REF`) and `SWRDiode_CalDate`; and `SWRDiode_StdOhms[2]`, the measured
resistance of the two reflection standards. Defaults: the 20 m bench fit, 20 dB
couplings, 25.7 Ω and 90.8 Ω.

## 4. Calibration

Menu → Calibration → Power, then Menu+ (button 1) for AUTO, level on the volume encoder. The filter
encoder chooses the bands: all of them (160 m to 6 m, the default each time AUTO opens)
or any one band. (With the log amps it sets the L44 turns; the diode bridge has none.)
Each point is keyed for about 1.5 s (0.5 s settling, 1 s of readings) with 0.5 s off
between points; a band takes about 35 s at level 1. A retry of the failed bands shows as "the N that failed" until the encoder is turned.
With one band and level 3, the detector shapes are fitted on that band. The session
is the log-amp one with the diode model in its fits:

| Step | Connector | What it gives |
| --- | --- | --- |
| Load | 50 Ω load (through the wattmeter at levels 2 and 3) | Levels 1 and 2: an 8-point attenuator sweep (0, 6, 12, 18, 21, 24, 27, 31.5 dB), denser where the PA comes out of saturation. Level 2: each band's forward coupling from readings near 2 W and at full power. Level 3: 8 wattmeter readings at 0, 4, 8, 11, 14, 17, 20 and 22 dB, plus a repeat of 4 dB for drift. The PA is saturated in CW until about 8 dB, so the first three give the PA curve its ceiling and the rest run down to about 0.5 W, 11 to 14 dB of line power for the detector fit (the earlier 0–13 dB list gave only 2–6 dB); readings under 0.4 W are left out of the detector fit; the forward detector's shape (`k`, `Is·RL`) fitted on 20 m (or the first band) with its coupling held at 20 dB, then every band's coupling. All levels: the PA curve and SSB gain. |
| Low standard | the resistor below 50 Ω (25.7 Ω: Γ = −0.321, SWR 1.95) | swept by the SSB tone in 4 steps of 3 dB: about 10, 5, 2.5 and 1.25 W |
| High standard | the resistor above 50 Ω (90.8 Ω: Γ = +0.290, SWR 1.82) | the same |

Any two resistors will do, one below and one above 50 Ohm (5-45 and 55-300 Ohm).
On each resistor's prompt the filter encoder sets its measured resistance (button 15
steps 0.1 / 1 / 10 Ohm); the fits use it, and it is saved with the calibration. The
ATU, if fitted, is bypassed for the whole session, so the loads are on the bridge
itself; leaving puts the band's stored tuning back. Buttons are numbered from 0
(SELECT is 0, ZOOM 3, HOME 17), and the screen gives each button's number.

The standards give each band's reflected coupling and the bridge's leak (its
directivity). With the couplings equal the radio measures `ρ = s·|Γ + d|` on each
standard; one each side of 50 Ω gives

$$
s = \frac{\rho_\text{hi} + \rho_\text{lo}}{\Gamma_\text{hi} - \Gamma_\text{lo}}, \qquad
d = \frac{\rho_\text{hi}}{s} - \Gamma_\text{hi}, \qquad
C_r = C_f - 20\log_{10} s
$$

Level 3 also fits the reflected detector's shape on the reference band. A resistor does
not make the PA oscillate, so the open/short oscillation checks are not run.

A band passes when: its forward fit is within 0.3 dB rms and 0.6 dB worst (level 3), the
repeat within 0.2 dB, the coupling within 3 dB of 20 dB (4 dB above 20 m), each
standard's |Γ| within 0.5 dB rms over its sweep, the reflected coupling within 8 dB of
the forward, the leak below 0.1 (20 dB directivity), the load's SWR below 1.3 (1.5 above
20 MHz), and a PA curve was fitted. Passed bands store their couplings, flags, date and PA
curve; the shapes are stored if the band they were fitted on passed. A failed band keeps
its previous calibration.

### Reading the results table

| Column | Meaning | Good |
| --- | --- | --- |
| Status | `pass`, or the first failure (short name, `+` if more); the right-hand pane lists them all | pass |
| C_f | forward coupling, dB (level 1 keeps the stored one) | 17-23 (16-24 above 20 m) |
| C_r | reflected coupling, dB, from the two resistors | within 8 dB of C_f (it rises with frequency: about 0 dB on 160 m, 7 dB on 6 m on the bench radio) |
| leak | the bridge's own \|Gamma\| (directivity) with a perfect load; sign: in phase or not with the resistors | below 0.1 in size |
| scale | how much bigger the reflected detector reads than it should with C_r = C_f | 0.7-1.4 |
| Psat, k, shp | the PA curve, P = Psat tanh((k x)^shp)^(1/shp) W, x the drive | Psat near the PA's full power |
| S50 | SWR of the 50 Ohm load, read with this band's new calibration | below 1.3 (1.5 above 20 MHz) |

Short failure names: `few rdg` too few readings, `fwd fit` forward fit, `fwd shp`
forward detector shape, `drift`, `coupl` forward coupling far from 20 dB, `no stds`
resistors missing, `ref fit` the resistors' readings scatter, `ref scl` reflected
coupling far from forward, `leak` bridge leak too large, `S50` load SWR too high,
`PA fit` the PA curve, `no load` 50 Ohm load missing, `unstbl` a point's readings swung by
more than 20 %: the PA was unstable into the load, so AUTO unkeyed at once and left the rest
of that band's stage (on the bench: 10 m into resistors on long leads; keep the leads short).

### Which level to use

- **First calibration, or after changing a detector part or RV19 / RV27:** level 3 on all
  bands. It fits the detectors' shape as well as each band's couplings.
- **After a change to the PA, filters or coax:** level 2 on the bands affected. It keeps the
  stored shape and refits the couplings, the PA curve and the SSB gain.

**Do not run level 3 without 20 m in the session.** There is one detector shape for the
whole radio, not one per band. Level 3 fits it on 20 m, or on the first band chosen if 20 m
is not included, and storing it replaces the shape that *every* band uses. The bands left
out then keep couplings that were fitted with the old shape. To redo one band, use level 2.

Storing with some bands failed is safe: a failed band keeps its previous calibration. The
exception is the band the shape was fitted on (20 m at level 3). If it fails, discard and
repeat, because the other bands were fitted with a shape that will not be stored.

### Setting RV19 before the first calibration

Set RV19 for about 2.4 V on pin 26 at full power on 40 m, into 50 Ω. With `k` near 0.8 that
leaves the pin clear of its 3.3 V limit up to about 18 W. Set too high, the pin clips and
the top of the detector fit is wrong; too low, more of the range falls in the dead zone.

### Repeatability on the bench

- Two radios, all 11 bands (160 m to 6 m), pass at level 2 (December 2026).
- Forward power read by the radio within about 0.2 dB of the wattmeter on the 7 bands checked,
  on one radio, with the stored calibration.
- Causes of failed bands that were not the firmware: a loose connector on the 25 Ω load,
  an intermittent Teensy socket contact at pin 26, and a poor coax joint between the
  amplifier and the LPF board.

## 5. The SSB power display (PEP and AVG)

On SSB and digital transmit the home screen shows PEP and average power. These come from
the transmit signal in the DSP (`PowerMeter.h`), scaled to watts by the band's SSB
calibration, on diode and log-amp builds alike. The diode bridge supplies:

- the SWR, from the averages of forward and reflected power; and
- a correction of up to ±3 dB per band, learned only from a steady carrier sent through
  the DSP (a single tone, FT8), never from voice. A `*` marks a correction above 1.5 dB.

So on voice the PEP is what the signal asks for, not a measurement at the antenna. It does
not know the PA's limit: overdriven audio with CESSB off can show far more than the PA can
deliver. Read a PEP above the PA's full power as overdrive.

## 6. CAT

| Command | |
| --- | --- |
| `BR0;` `BR1;` `BR;` | clear, sample once, read the bridge statistics: `BR<n>,<fwd mV>,<sd>,<ref mV>,<sd>;` pin voltages |
| `BQ;` | the diode parameters for the current band: `BQ<band>,<kF>,<IsRL F mV>,<nVt F mV>,<kR>,<IsRL R mV>,<nVt R mV>,<C_f>,<C_r>,<flags>;` |
| `BQ<K\|I\|N\|C><F\|R><7 chars>;` | set one: `K` k (0.05–1.5), `I` Is·RL in mV, `N` nVt in mV, `C` the current band's coupling in dB; saved to flash. Example `BQCR020.500;` |

`code/tools/Measure-SWRBridge.ps1` keys a CW carrier over CAT, reads `BR`, asks for the
wattmeter reading in dBm and writes a CSV, for fitting by hand.

## 7. Limits

- Below about 40–90 mW on the line a detector is in its dead zone: a reflection of 2 %
  at 10 W reads as about |Γ| 0.02 (SWR 1.04) whatever it is. That is why the ATU tunes at
  10 W.
- The pin clips at 3.3 V. With `k` 0.81 the forward pin is about 2.45 V at 10 W and
  would clip at about 18 W; for a 20 W PA turn RV19 down to `k` about 0.6.
- Above the standards' range (about 1.3–1.5 V peak on the reflected detector) the model
  extrapolates.
- The model holds `nVt` at 27 mV; `k` and `Is·RL` absorb a different diode.

## 8. Tests

`SWRDiode_test.cpp` (the model and the fits, including the 20 m bench readings),
`LPFBoard_test.cpp` (`AnalogBridgeTest`, `AnalogBridgePowerTest`),
`CAT_test.cpp` (`CATDiodeSWRTest`), `ATUTune_test.cpp` (the ATU tests on a diode plant,
`PlantPin`) and `PowerCalibration_test.cpp` (`PowerCalAutoDiodeTest`). They build only
with `USE_ANALOG_SWR`. Tests written against the AD7991 plant are marked
`AD7991_ONLY` (`SWRTestMode.h`) and are reported as disabled in an analog build.
