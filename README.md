# This repository

This is a new software approach, called Phoenix, for the T41-EP radio running V12 hardware. It is a ground-up rewrite of the T41 software, which had been authored by dozens of people over the years. I have listed the known authors that left their call signs in the code in the file `code/src/PhoenixSketch/Contributors.txt` -- please let me know if I've missed anyone!

![](images/T41_radio.png)

# T41-EP overview

The T41-EP Software Defined Transceiver (SDT), originally designed by Al Peter-AC8GY and Jack Purdum-W8TEE, is a 20W, HF, 7 band, CW/SSB Software Defined Transceiver (SDT) with features like 192kHz spectrum display bandwidth, ALP CW decoder, Bode Plots. The T41-EP is a self-contain SDT that does not require an external PC, laptop, or tablet to use. Al and Jack wrote a book, available on [Amazon](https://www.amazon.com/Digital-Signal-Processing-Software-Defined/dp/B0F5BDQZW3), describing the theory and operation of the T41-EP. The [project's website](https://t41sdrtransceiver.wordpress.com/) gives an overview of the project and its history.

Some of the features of the T41 V12 hardware running the Phoenix firmware:

* Operation across all amateur radio bands from 160m to 4m, plus a general-coverage tuning range.
* Controllable receive and transmit power levels in 0.5 dB steps.
* Audio gain control via a variety of algorithms.
* Noise reduction via a variety of algorithms.
* Receive and transmit audio equalizers.
* Automated calibration routines for receive IQ balance, transmit IQ balance, transmit carrier nulling, and PA output power.
* Automatic power and SWR calibration of every band from a dummy load, an open and a short, with optional wattmeter readings.
* Selectable sample rate: 192 or 176.4 ksps, chosen at run time and persisted, with the audio filters redesigned on each change so their frequencies do not move.
* Digital mode: bi-directional USB audio for FT8 and the other WSJT-X modes, with no external sound card and no resampling.
* CAT control.

The T41-EP is a fully open-source radio. This repository hosts the transceiver software, licensed under GPLV3 (see LICENSE file). The hardware designs are hosted on Bill-K9HZ's [GitHub repository](https://github.com/DRWJSCHMIDT/T41/tree/main/T41_V012_Files). The primary forum for discussions on the T41-EP radio is on [Groups.io](https://groups.io/g/SoftwareControlledHamRadio/topics).

The EP stands for Experimenter's Platform because the T41-EP is designed around 5 small printed circuit boards (100mm x 100mm) that can be easily swapped for boards of your own design. Because the T41-EP project is completely Open Source, you have complete access to the C/C++ source code that controls the T41-EP as well as the KiCad design files, schematics, and Gerber files. 

The hardware design files for the V12 radio modules can be found at the following links:

* [Main board](https://github.com/DRWJSCHMIDT/T41/tree/main/T41_V012_Files/T41_V012_PCBs/T41_V012_PCBs_KiCad/T41-main-board-V012)
* [RF board](https://github.com/DRWJSCHMIDT/T41/tree/main/T41_V012_Files/T41_V012_PCBs/T41_V012_PCBs_KiCad/T41-RF-board-V012)
* [BPF board](https://github.com/DRWJSCHMIDT/T41/tree/main/T41_V012_Files/T41_V012_PCBs/T41_V012_PCBs_KiCad/T41-BPF-filter-board)
* [Front panel switch board](https://github.com/DRWJSCHMIDT/K9HZ/tree/main/K9HZ_Front_Panel_Boards)
* [Front panel encoder boards](https://github.com/DRWJSCHMIDT/K9HZ/tree/main/K9HZ_Encoder_Boards)
* [LPF module](https://github.com/DRWJSCHMIDT/K9HZ/tree/main/K9HZ_LPF_Module)
* [20W amplifier module](https://github.com/DRWJSCHMIDT/K9HZ/tree/main/K9HZ_20W_PA)
* [Antenna Tuner](https://github.com/DRWJSCHMIDT/K9HZ/tree/main/K9HZ_Antenna_Tuner)

The latest version (V12.6) of the bare PCBs are available for less than $5 each on the [discussion forum](https://groups.io/g/SoftwareControlledHamRadio) by contacting Bill K9HZ. If you prefer a partially-assembled kit,  Justin AI6YM sells them on his [website](https://ai6ym.radio/t41-ep-sdt/).


## Screenshots

The home screen should look familiar to users of previous versions of the code, with some change in the layout.

![](images/Home_window.png)

The menu system has been completely rewritten.

![](images/Menu_window.png)

As have the calibration routines. The receive IQ calibration can now automatically tune across all the bands with a single button press.

![](images/RXIQ_window.png)

A block diagram of the V12 radio hardware is shown below.

![](images/T41_V12_block_diagram.png)

The mapping of the buttons to various functions is defined in `code/src/PhoenixSketch/Config.h`. The default mapping is:

![](images/Home_screen_button_map.png)

# Version History

## V1.7.0 Release Notes

### Improvements

- **The transmit spectrum shows the transmitted signal as it is.** On radios with dual clocks, the spectrum shown during SSB and digital-mode transmit is centred on the carrier at ×8 zoom, which shows the opposite sideband and any splatter. The frequency labels now follow it, and the blue bar shows the receive filter passband against the carrier; before, both were placed for the receive display, so the signal looked up to 8 times wider than it is and the bar was off by the fine tune offset. The trace is lowered by 10 dB and drawn at a fixed 15 dB/div so voice peaks stay on screen, independent of the receive dB/div setting.
- **The transmit spectrum shows the transmitter's opposite sideband, not the receiver's.** The receiver that draws the transmit spectrum was tuned exactly to the carrier, so its own I/Q image of the transmitted signal fell on the transmitter's opposite sideband and swamped it: a whistle showed about 15 dB of opposite-sideband suppression on screen against 43 dB on a spectrum analyzer. The receiver is now tuned a quarter of the sample rate away from the carrier and the carrier shifted back to the centre, which keeps its image out of the display; the two measurements now agree.
- **The waterfall keeps running while transmitting** on radios with dual clocks, drawn from the transmit spectrum. Radios with a single clock still freeze it, as they have no transmit spectrum.
- **A level scale on the spectrum.** Ticks on the right of the spectrum every division, labelled in dB above the bottom of the trace, following the dB/div in use. To make room, the audio spectrum pane moves 5 pixels to the right.
- **Optional spectrum grid.** Display menu → *Spectrum grid* draws lines across the spectrum at the level and frequency ticks. Off by default; saved with the other settings.

### Bug Fixes

- **Transmit spectrum traces piled up on radios with dual clocks.** During SSB transmit each new yellow trace was drawn on top of the previous ones instead of replacing them, filling the spectrum. The trace is now cleared every sweep in transmit, as in receive.

### Under-the-Hood Changes

- **Unit tests** for the transmit spectrum frequency scale, attenuation, dB/div, receiver tuning and image rejection, the level scale, the grid setting and menu entry, and the waterfall in transmit. The test display mock counts waterfall line writes.

## V1.6.2 Release Notes

### Bug Fixes

- **After calibration the radio could not transmit, even after a restart.** The automatic receive IQ calibration steps through every band and finished on GENERAL, while the VFO stayed on the operator's frequency. With the band set to GENERAL, the radio refused PTT, the key, the paddles and ATU tuning until it was retuned, and the band was saved with the configuration, so the fault survived a restart. Calibration now records the operator's band, frequency, fine tune and sideband on the way in and puts them back on every way out, and the configuration is saved after leaving calibration rather than before. At start-up, a VFO whose frequency lies in a ham band other than its stored band is moved to that band (and the change is logged to Serial), which repairs radios already saved in this state; frequencies outside the ham bands keep their stored band. Thanks to Dave Solt for the fix (#38).

### Under-the-Hood Changes

- **Unit tests** for the calibration runs (receive IQ, transmit IQ, carrier null, power), leaving part way through, the saved configuration after each, and the start-up band repair.

## V1.6.1 Release Notes

### Bug Fixes

- **A 20 W power setting gave 0 W output.** The CW and SSB power menus go up to 20 W, which is also the level at which the radio switches in the 100 W amplifier. A setting of exactly 20 W (or CAT `PC020;`) therefore switched in the 100 W amplifier, and radios without one transmitted nothing on any band, while 19.5 W worked normally. The 100 W amplifier now switches in only above 20 W. Thanks to Greg, KM5GT, for the report.
- **The transmit power reading followed neither PEP nor average power on voice.** The SWR pane averaged the power detector's readings before converting them to watts, so it showed the average of the log of the envelope. On the bench, speech read 9.5 dB below its average power and 18 dB below its PEP, and a two-tone 2.5 dB below its average. Each reading is now converted to watts before averaging, failed readings are left out, and the SWR stays finite when the reflected power reaches the forward power.

### Improvements

- **PEP and average power on SSB.** On SSB and digital-mode transmit, the SWR pane shows **PEP** (held for 1.5 s) and **AVG** (over 1 s), worked out from the transmit signal itself, which the SSB power calibration already scales to watts. The power bridge keeps the reading honest: a correction of up to ±3 dB per band and amplifier learns from steady-carrier transmissions, and a **\*** appears when it exceeds 1.5 dB, a sign that the band's power calibration is off. On the bench the readings are within −0.8 to +0.6 dB of a CMU200 on tones and speech at 5 and 10 W. CW, tune and the calibrations still show the bridge power.
- **CAT `PW;`** (not a Kenwood command) reads the power meter: PEP, average and bridge average in mW, the bridge correction in dB and the SWR.

### Under-the-Hood Changes

- **Test tools:**
  - `code/tools/power_meter_eval`: an offline model of the power meter and a bench comparison against a CMU200.
  - `code/tools/cessb_hil`: adjacent-channel power of CESSB on recorded speech, measured with a CMU200 and with a second Phoenix as the receiver (CESSB report section 5.6).
- **Tests:** the unit tests have grown to 1067.

## V1.6.0 Release Notes

### Major New Features

**Controlled Envelope SSB (CESSB)**
An optional speech processor for SSB voice. It holds the transmitted peaks to the power setting and raises the average power, so the voice carries further for the same PEP. It is off by default: enable it from **Menu → Microphone → Enable CESSB**.

- **The SSB power setting becomes a peak limit.** However hard the voice is driven, PEP stays at the setting. On the bench, a 5 W setting gave 5.06 W PEP over 9 dB of overdrive. Without CESSB, loud peaks could exceed the setting.
- **More talk power.** The **CESSB level (dB)** item sets how hard the voice is pushed into the limiter. Measured at the antenna on a voice-like test signal, levels 3, 6 and 9 dB gain +2.7, +4.5 and +5.7 dB of average power at the same PEP. 4–6 dB is the usual choice.
- **Little splatter of its own.** The stage filters what it clips, so its distortion stays inside the channel. In the model, a two-tone at 6 dB of drive leaves −63 dBc in the opposite sideband, against −11 dBc for the zero-IF form used elsewhere. At the antenna the PA's own intermodulation dominates. The one product CESSB adds is 2f₂−f₁ of a two-tone held past the ceiling, just above the channel: −32 dB re PEP at 6 dB of drive, against the PA's −38 dB.
- **A compression meter.** While CESSB runs, the transmit pane's Q bar becomes a **C** bar: the dB by which the voice peaks are being pushed past the limit, 0–12 dB, green to 6, yellow to 9, red beyond.
- **Only SSB voice is affected.** Digital (USB audio) modes, CW, tune and the calibrations bypass it automatically. It adds about 5 ms of transmit latency and 0.7 ms of processing per 11.6 ms audio block.
- **CAT control** with the Kenwood speech-processor commands: `PR` switches it on and off, `PL` sets the level (10 per dB), and `RM2;` then `RM;` read the compression meter (2 dB per dot).

The design, the setup procedure and every bench and RF measurement are in `code/docs/CESSB_Report.html`.

**SSB transmit test tones**
The SSB transmit audio can now come from a built-in 1 kHz tone or a 700 + 1900 Hz two-tone instead of the microphone, for power checks and intermodulation tests without a signal generator. The tones go through the whole transmit chain, CESSB included.

- Choose the source with the **TX src** item in the Microphone menu (Microphone → 1 kHz tone → 2-tone IMD), or over CAT with `TT0;`, `TT1;`, `TT2;`.
- With CESSB off, the single tone comes out at the power setting, and the two-tone's PEP is the power setting.
- The setting is not saved: the radio always starts on the microphone. The settings pane shows the source, in red while a test tone is selected.

**Calibration guide**
`code/docs/CalibrationGuide/Calibration_Guide.html` takes you through calibrating a finished radio, in order: frequency, receive IQ, transmit IQ, power and SWR, and the S-meter. It covers single- and dual-VFO RF boards, with the equipment for each step, button maps and screenshots.

### Improvements

- **Settings pane.** A new row shows the **Mic Gain** and **CESSB** (Off, or the level). Key Type moves down one row.
- **The Microphone menu** now holds everything for the transmit audio: mic gain, the USB levels, the transmit source and the two CESSB items.
- **The automatic carrier null** (button 14, dual-VFO radios with a direct-coupled transmitter) is more reliable.
  - Each band starts from its stored offsets.
  - A pass counts only if its best reading stands at least 3 dB above the rest.
  - The coarse passes wait long enough for the spectrum to settle.
  - A band that finds nothing keeps its old offsets.
- **The Transmit IQ automatic run** calibrates every band from 160 m, like the Receive IQ run, whatever band is on screen. Both transmit calibrations skip general-coverage bands, where transmit is disabled.

### Bug Fixes

- **Negative mic gain gave maximum gain.** The codec's mic gain is unsigned, so a setting below 0 dB (the menu goes to −10, CAT `MG` to −40) wrapped to the maximum. It is now held at 0 dB.
- **Frequency calibration could leave the transmit and CW oscillators off.** Applying the correction resets the Si5351, but only the receive VFO was reprogrammed. The transmit and CW oscillators stayed off until the frequency changed.
- **A failed automatic IQ or carrier calibration corrupted every band.** A sweep pass with no valid reading wrote the previous pass's value (e.g. an amplitude of −0.049), and leaving the screen saved it. A pass that finds nothing now leaves the setting alone.
- **Leaving an IQ calibration with HOME** while keyed, or during an automatic run, left the mode machine keyed or the run stepping. The run kept going and saved a trial setting. HOME now stops the run, restores the band being swept and releases the PTT.
- **Single-VFO Transmit IQ keyed at the wrong attenuation.** The first key-down was at full drive, and later ones at 31.5 dB whatever the screen showed. The screen now opens at 31.5 dB, and every key-down uses the value shown.
- **The carrier null ran on single-VFO radios,** which can't measure the carrier. It now needs a dual-VFO radio.
- **The SAM carrier offset read 5× too high.** It is shown as the frequency calibration's Error and the home screen's Err, and now reads in Hz.
- **The Receive IQ screen kept the previous band's name** when the bands had identical settings.
- **ATU:** a band or antenna change during a tune (possible over CAT) now ends the tune instead of storing its result under the wrong band. A stopped retune of a bypassed antenna keeps its stored setting. Clearing an antenna's memory while transmitting takes effect on return to receive.
- **CAT `PS1;` switched the radio off.** Kenwood's power-on command (used by Hamlib) shut the radio down like `PS0;`. It now does nothing.

### Under-the-Hood Changes

- **CAT commands** checked against the Kenwood TS-480 specification; the table now has 43.
  - Renamed so they no longer clash with Kenwood commands: the sample rate is now `XS` (Kenwood `SR` is a reset), and the hardware-register dump is now `HR` (Kenwood `PR` is the speech processor).
  - New: `PR`, `PL` and `RM` for CESSB, and `TT` for the transmit test tones.
- **New stored settings:** CESSB on/off and level.
- **Test tools:**
  - `code/tools/cessb_model`: an offline model of the transmit chain, built from the firmware's own filter coefficients.
  - `code/tools/cessb_hil`: bench suites that drive the microphone input from an Analog Discovery 2 and measure the exciter, or the antenna connector through a CMU200, plus the two-tone splatter matrix.
  - The radio simulator now provides the test signals and power bridge for every calibration, and `cal_walkthrough` plays through all of them.
- **Tests:** the unit tests have grown to 1037.

## V1.5.1 Release Notes

### Major New Features

**Support for the K9HZ Automatic Antenna Tuner**
Phoenix now drives the K9HZ ATU board: an L-network of 8 switched inductors and 8 switched capacitors, which can sit on either side of the inductors, with a bypass and a 4:1 balun output. Support is off by default. Enable it by defining `ATU_PRESENT` in `code/src/PhoenixSketch/Config.h`. The tuner's two I/O expanders appear on the BIT screen.

- **Automatic tuning with no calibration.** The tuner needs no characterisation of the board, no VNA measurements and no model of the network. Hand-wound coils that differ from build to build don't matter.
  - It transmits a low-power carrier (2 W by default) and ranks relay settings by the SWR the radio's bridge measures.
  - It first finds, for each inductor, the capacitor that matches best. That traces the narrow valley of good settings across the L/C grid.
  - It then fine-tunes from the lowest point of the valley.
  - It stops at SWR 1.2 or better, or after 120 readings. It leaves the best setting it read, and an antenna that is already 1.3 or better stays bypassed.
- **Bench results.** On the prototype, 100 Ω and 200 Ω loads tuned to SWR 1.05–1.41 on 80–10 m in 3–6 s.
- **Memory per band and per antenna.** Each tune is stored for the band and the antenna in use (RF Options → Antenna). Selecting a band or an antenna puts its stored setting on the relays, so a setting tuned for one antenna is never used on another. Relays never switch while transmitting.
- **Button 16 tunes.** Button 16, previously unassigned, starts a fresh tune of the current band and antenna and stores the result. Pressing any button stops a tune and puts the previous setting back.
- **The home screen shows the tuner.** Two lines to the right of SWR and PWR show:

  | When | Shown | Colour |
  |---|---|---|
  | Network in line | Topology and nominal inductance and capacitance, e.g. `CL 0.82uH` / `157pF` | White |
  | Network bypassed | `ATU BYP` | White |
  | ATU bypassed on this antenna | `ATU OFF` | White |
  | Tuning | `TUNING` and the reading count | Yellow |
  | For 3 s after the tuner refuses or fails | `TUNE` and the reason, e.g. `MODE` or `NO CAL` | Red |

- **A simple ATU menu.** All six items act on the current antenna:

  | Item | Does |
  |---|---|
  | **Bypass ATU** / **Enable ATU** | Bypasses or enables the ATU on this antenna. Tuning re-enables it. |
  | **Tuning status table** | Opens a page showing what is stored on each band. |
  | **Clear memory, ant N** | Clears the stored settings. Needs a second press to confirm. |
  | **Tune** | Starts a tune, the same as button 16. |
  | **Tune power (W)** | Sets the carrier power for tuning. |
  | **Output: coax** / **Output: balun** | Chooses which ATU output this antenna is on. |

- **CAT control.** The Kenwood `AC` command bypasses or enables the tuner and starts or stops a tune. A radio built without the ATU answers `AC000;`, as a radio with no tuner does.

The tuner starts only from SSB or CW receive, on a band where transmit is allowed and the SWR bridge is calibrated. The balun output, reactive loads and 100 W have not yet been tested. See the wiki pages `firmware/atu-control.md` and `roadmap/atu-auto-tuning.md`.

### Bug Fixes

- **The display could freeze the radio.** The LPSPI that drives the display ran from a 240 MHz clock and occasionally lost a received byte. The main loop then waited forever inside a display call, while USB kept running, so CAT went silent with no reboot. It now runs from 132 MHz, and display writes run at 18.9 MHz instead of 20 MHz. Over 10 minutes the old clock hung 8 times and the new one never did.
- **Reboot loop with some Optimize settings.** The zoom FFT and the IQ phase correction put 24 KB of scratch buffers on the stack. Builds whose code fills more of the Teensy's fast memory left too little room for that, and -O2 LTO rebooted 8 s after every start. The buffers now live in OCRAM, and peak stack use fell from 17.5 KB to 3.6 KB.
- **CAT `FA;`, `FB;` and `IF;` replies were garbled on the radio.** The Teensy's `printf` doesn't support `%lld`, so `FA;` answered `FA0000000000ld;`. The same bug showed "ld" on screen for the fine tune step and the power calibration frequency.
- **Every band, antenna or attenuator change cleared the upper 32 bits of the hardware register.** That reset the transmit VFO bit in the register record. It would also have reset the ATU relays, which live in those bits.
- **One click of an encoder could jump several menu items.** The encoder decoder counted a step each time the second contact read closed, and stayed armed while steps kept coming. A contact that chatters as it closes then counted once per chatter: one clockwise click of the Filter knob on the KI3P prototype counted +19, while the other direction was clean. The decoder now counts a step only after the full sequence of contact states, so chatter can't add steps; on the same knob every click counts exactly one. Each encoder also keeps its own decoder state, which the four encoders used to share.
- **Two GCC 15 warnings (Teensyduino 1.62).**
  - The Si5351 driver freed an array with `delete` instead of `delete[]`. It now uses a local array, which also removes a heap allocation from every PLL change.
  - The zoom label's buffer was one byte too short.

### Under-the-Hood Changes

- **New CAT commands**, bringing the table to 39:
  - `AC`: Kenwood antenna tuner control.
  - `AT`: set or read every ATU relay, for bench work.
  - `AX`: tuner diagnostics (tune, abort, last result, forget one band).
  - `AY`: the tuner's readings, 12 per page.
- **New stored settings:** the ATU memory (setting, frequency and SWR per band and antenna), the tune power, and per antenna the ATU enable and output.
- **A new UI state, `ATU_STATUS`,** for the tuning status table. `UISm` was regenerated with StateSmith 0.20.
- **Tests:** the unit tests have grown to 969. `all_ATU_tests` is built with `ATU_PRESENT` and runs the tuner against a circuit model of the board, fitted from VNA measurements. The model is used only in the tests, never in the firmware. The tests tune 15 loads on each of 80–10 m on simulated builds whose coils and capacitors are 5 % and 12 % off, and check the result against the best each build can reach. `code/tools/atu_vna/search_sim.py` runs the same search offline.

## V1.5.0 Release Notes

### Major New Features

**Automatic Power and SWR Calibration**
A single session now calibrates the PA power curve, the SSB gain and the SWR bridge on every band from 160 m to 6 m. Fit a 50 Ω load, then leave the connector open, then fit a short. The radio keys itself, steps the drive and measures every band on each standard in turn. A review screen then shows each band's result before anything is stored. There are three levels:

| Level | Equipment | Wattmeter readings | Power display accuracy |
|---|---|---|---|
| 1 | 50 Ω dummy load, short | none | within about ±1.5 dB |
| 2 (recommended) | wattmeter with its 50 Ω load, short | 2 per band | about ±0.3 dB, worst ±0.8 dB |
| 3 | wattmeter with its 50 Ω load, short | 8 per band | about ±0.2 dB |

The SWR reading is almost equally good at every level, because the reflected line is fitted from the open and the short against the forward line. Start it from the power calibration screen with button 1. The automatic calibration runs with the 20 W PA only. It has been run and validated on multiple radios. See [the operator's guide](code/docs/PowerCalibration/AutoCalibration.md) and, for developers, [the design](code/docs/PowerCalibration/AutoCalibrationDesign.md).

The session protects the PA:
- The open and short are measured with short bursts of SSB tone, with the radio in true receive between bursts.
- A PA oscillating into the open or the short is detected, and that sweep is abandoned.
- A missing or loose load fails the band instead of corrupting its PA curve.
- ZOOM stops transmitting at once.

**Accurate SWR Readings**
SWR used to read 30–90 % high, and the cause was the radio's AD7991 ADC rather than the bridge: its sampling capacitor still held 15–19 % of the previous channel's voltage, which pulled the forward and reflected readings toward each other. The firmware now discards two conversions after each channel switch. After calibration, a bench radio reads a 2:1 load as 1.97–2.04 and a 4:1 load as 3.96–4.22 on 160 m to 20 m. A bridge reading now takes about 3 ms, while transmitting only.

**More Accurate PA Power Curve**
The PA's output is now modelled as P = P_sat·tanh((k·x)^s)^(1/s), where the new shape exponent s sets how sharp the knee is. The curve is fitted in dB by Levenberg–Marquardt in double precision. On measured sweeps the curve's rms miss fell from 0.69 dB (worst band 1.64 dB) to 0.16 dB (worst band 0.50 dB). A configuration saved by an earlier version loads with s = 1, its old curve. The manual power calibration, with only three points, still fits the plain tanh.

**Measured Defaults for an Uncalibrated Radio**
A radio with no saved configuration now starts on 160–6 m from a measured bridge calibration and PA curve, instead of zeros and one generic curve. Before this, an uncalibrated radio's power display read about 4 dB high. Radios with a saved configuration keep their own values.

### Bug Fixes

- **No SSB output after a CW transmit on the same frequency** (dual-VFO boards). The CW output and the SSB transmit outputs share the Si5351's PLLB, and setting the CW frequency retunes it. The SSB transmit VFO skipped what it thought was a repeated write and was left at the wrong frequency. This showed up as no output at step 4 of the manual power calibration.
- **The manual power calibration's SSB step stored the wrong correction.** It ignored the DSP gain applied during the measurement, so with SSB power at 3 W the radio transmitted about 5 W.
- **The power calibration screen's Transmit indicator always read Off.**
- **Serial time sync with the Serial + MIDI + Audio USB type.** CAT and the time sync share the one serial port in this build. The CAT reader swallowed the time packet, so the clock was never set, and the next CAT command was answered `?;`. Newline-terminated input is now recognised as not being CAT. This also fixes CAT clients that end their commands with CRLF.
- **The CW decoder text grew large** if the fine tune encoder was turned in CW mode with the decoder on *(reported by Rick Price, KN4AIE)*.

### Under-the-Hood Changes

- **New CAT commands**, bringing the table to 35, for taking bench measurements of the SWR bridge: `BR` (statistics of the raw bridge readings), `XA` (CW transmit attenuation override) and `DD` (USB drive level). `PC` now reads all three digits and sets the SSB power in DIGITAL mode. `BR` is refused while the automatic calibration runs.
- **New stored settings:** the PA curve shape per band and PA, and per band the SWR calibration level and date, plus the number of turns on the coupler L44.
- **Diagnostics → Print stored data** prints every stored setting over Serial, with the calibrations to 3 decimals.
- **Cross-platform scripts** set the radio's clock from a PC: `code/tools/set_radio_time.py` (Python) and `code/tools/Set-RadioTime.ps1` (Windows PowerShell).
- **Tests:** the unit tests have grown to 904. They include an end-to-end suite that runs the firmware's real timer and main loop against a simulated bench, operated only through the buttons and encoders. A monitor checks after every pass that the radio never transmits outside a measurement and never changes band while keyed.
- **The wiki** has a new page on the automatic calibration and covers the other changes above.

## V1.4.1 Release Notes

### Improvements

**Faster, Glitch-Free Fine Tune Oscillator**
The fine tune frequency shift in the receive chain now uses `FreqShiftPhasor`, a rotating-phasor oscillator that needs one `cosf`/`sinf` pair per block instead of one per sample. On a Teensy 4.1 at 600 MHz it takes about 125 µs per block, against about 1300 µs for `FreqShiftF` at any non-zero shift. Because its phase carries on continuously, it also removes two artifacts of the old oscillator: a 180° phase jump once per second at fractional-Hz shifts, and a phase jump every time the fine tune frequency changed. The phasor's magnitude is corrected once per block, which keeps its spurious sidebands below -105 dBc *(the benchmarking method and the once-per-block correction were suggested by Terrance Robertson, KN6ZDE)*.

### Under-the-Hood Changes

- The deprecated `FreqShiftF2` has been removed.
- New unit tests cover the oscillator's frequency translation, image rejection, phase continuity across blocks, and the old oscillator's once-per-second glitch. The results feed a new "Fine tune NCO comparison" section in `analyze_receive_filter_chain.ipynb`.

## V1.4.0 Release Notes

### Major New Features

**Digital Mode: USB Audio for FT8 and the Other WSJT-X Modes**
A third operating mode alongside SSB and CW. In receive the demodulated audio is streamed to the PC over USB audio (and still to the speaker); in transmit the audio source is the PC instead of the microphone. Enter it by cycling the mode button (SSB → CW → DIGITAL) or with the new `DG` CAT command; WSJT-X keys the radio over CAT in the normal way.

No resampler and no modified Teensy core file are needed, because at 176.4 ksps the receive chain's Fs/4 audio tap *is* 44,100 Hz — the fixed rate of the Teensy USB audio endpoint — and the audio library's graph clock is exactly 4× the USB block rate. Entering digital mode therefore forces 176.4 ksps and leaving restores the previous rate. `USBAudio.cpp` keeps the stock `AudioInputUSB`/`AudioOutputUSB` objects but drives them from a 4:1 pacer rather than from the I²S-clocked audio graph.

This mode requires the **Serial + MIDI + Audio** USB type (see the Arduino build settings below). In a build without a USB audio interface the firmware compiles and runs exactly as before, with the DIGITAL leg simply absent from the mode cycle.

**Selectable Sample Rate (192 or 176.4 ksps)**
The radio's sample rate can now be changed while it is running, from the menu or over CAT with the new `SR` command, and the choice is persisted across power cycles. `ChangeSampleRate()` reconfigures the I²S clock and rebuilds the entire DSP chain.

**Audio Filters Designed at Run Time**
This change makes a switchable sample rate possible. In prior versions several audio-rate filters shipped as coefficient tables designed offline for one audio rate (24 ksps, i.e. 192 ksps decimated by 8). Changing the sample rate without changing the filters would lead to unwanted changes in these filter edges. 

The CW audio filters, the 14 equaliser cells, the CW decoder input filter, and the two transmit stages either side of the Hilbert transform are now generated from an analog design specification on every rate change. The filter families are unchanged and the original tables are kept as test fixtures so that the generator code's output filters can be checked against them. Filters whose corners are specified as a fraction of the sample rate — the decimation, interpolation, Hilbert and zoom-FFT stages — are unchanged.

**Rapid-Tune Audio Mute and Spectrum Freeze**
Spinning the Center Tune or Fine Tune encoder quickly reprograms the VFO on every pass of the main loop, producing audible glitches and a jerky spectrum. With `MUTE_ON_RAPID_TUNE` enabled (the default), rapid tuning is detected and the audio is muted and the spectrum/waterfall redraw paused until tuning stops. Comment out the `#define` in `Config.h` to restore the old behaviour.

**CAT Control of the DSP Settings and Digital Mode**
Seven new commands, bringing the table to 32. Four control the DSP: `SR` (sample rate), `CF` (CW audio filter index), `EQ` (receive equaliser cell) and `FL` (DSP filter low cut — the mirror of the existing `FW` high cut); these were added so the filters could be measured on real hardware using a script. Three serve digital mode: `DG` (enter/leave), `DR` (USB receive level) and `DS` (read-only transmit-path counters). None of the seven is a standard CAT keyword.

**Hardware-in-the-Loop Filter Test Suites**
`code/tools/filter_hil/` is an automated measurement suite for the receive DSP filters on the actual radio, at every sample rate, using an Analog Discovery 2 to inject a quadrature tone into the I/Q inputs and read the demodulated audio off the speaker.

`code/tools/tx_filter_hil/` is the transmit counterpart, capturing both exciter I/Q outputs synchronously so that the audio passband and the opposite-sideband suppression come from one sweep. 

**LLM-Maintained Knowledge Wiki**
A new `wiki/` directory holds an interlinked reference covering the firmware modules, the DSP theory behind them, the hardware platform, and the development roadmap. Start at `wiki/index.md`.

### Bug Fixes

- **Sideband selection was inverted on bands whose default is the other sideband.** `SetModulation()` wrote `bands[].mode` as well as `ED.modulation[]`, but `bands[].mode` is the band *default* against which `InitFilterMask()` measures its passband mirroring. Making the default agree with the request switched the mirroring off, so on 40 m selecting USB actually tuned the radio LSB while the display went on saying USB. `MD_read`/`IF_read` read the same field and so reported the band default rather than the mode in use. This is the other half of the `MD` fix listed below: the earlier fix made `MD` write `ED.modulation[]`, this one stops it from also writing the band default that the mirroring is measured against. The front-panel DEMODULATION button was never affected — it only ever wrote `ED.modulation[]`.
- **`TX;` without a parameter.** The TS-480 spec makes P1 optional, and Hamlib picks between `TX;`, `TX0;` and `TX1;` according to the configured PTT type, so the radio keyed for some clients and silently refused for others. All forms of `TX` and `RX` are now accepted.
- **Digital-mode audio buffering** (found on the bench). The USB play queue was never prefilled, giving 147 dropouts per 12 s of receive; and the transmit record queue was started for all of digital mode but drained only while transmitting, so it sat at its 209-block ceiling and held roughly 418 of the 500 audio blocks. Bounding it improved transmit spurs by 47 dB — and, because it had been starving the shared audio pool, improved receive second-harmonic distortion by 17.5 dB and the receive noise floor by 16 dB.
- **Three long-standing CAT bugs.** `MD` set the band's mode but never `ED.modulation[]`, and because `InitFilterMask()` compares the two and treats a difference as deliberate, `MD` did not change the demodulator but mirrored the receive passband. `MD1`/`MD2` could not escape CW mode, so a CAT client could enter CW and never leave. `FW;` was unreadable because the command declared equal set and read lengths, which makes the read handler unreachable. `MD4` now selects AM, which was previously unreachable.
- **NaN values leaking out of uninitialised DMAMEM.** `ResetDSP()` existed but was never actually called during signal-processing initialisation, so the DMAMEM arrays could be read before being zeroed.
- **The blue filter bar** on the spectrum display and the band edges on the audio display are drawn in the correct places (reported by Wolfgang Fiebig).
- **Sidetone volume** can be adjusted again (reported by Wolfgang Fiebig).
- **The AM DC blocker's filter state** was a file-scope static shared across all three `ReceiveFilterConfig` instances; it is now per-instance.
- **`ApplyEQBandFilter` scrubbed** the receive equaliser's filter state even when running on the transmit path.

### Under-the-Hood Changes

- Frequency units renamed throughout from dHz to **cHz** (centi-Hz, Hz × 100), which is what the code always actually used.
- Faster encoder handling, and spectrum artifacts while tuning fixed.
- `BuildInfo.h` is stamped automatically by a pre-commit hook, which is itself versioned in the repository so every clone gets it.
- Unit tests grown from 699 to 779, including a suite that checks each generated filter against the reference table it replaced and that every corner holds across a rate change, and a suite covering the digital-mode state transitions and CAT commands.
- Two new persisted settings, `digitalDriveLevel` and `digitalRxLevel`, with menu entries under Microphone options ("USB drive", "USB RX level").

## V1.3 Release Notes

### New Features

**General Coverage Receive Band** 
A receive-only "GEN" band covering 200 kHz to 80.8 MHz *(contributed by Michael, dj2mg)*. The band table gained a `BandType` (`HAM_BAND` / `MISC_BAND`), and `IsTxAllowed()` now guards all four transmit entry transitions in the mode state machine, so the radio cannot be keyed outside an amateur band. Low-pass filter selection is handled appropriately for non-ham bands.

**Faster Spectrum and Waterfall**
More efficient waterfall operation *(contributed by tmr4)*, and the spectrum trace is drawn in `NCHUNKS` column groups, one group per pass of the main loop. Reducing `NCHUNKS` from 8 to 6 raised the spectrum refresh rate from roughly 11.7 to 15.6 fps. The audio spectrum and the waterfall are each updated every second spectrum frame, phase-offset from one another, to keep the per-loop cost inside the budget.

**Serial Time Sync**
Send `T` followed by a 10-digit Unix UTC timestamp and a newline to the debug serial port (115200) to set both the Teensy's coin-cell-backed hardware RTC and the TimeLib clock. WSJT-X requires the clock to be within ±1 second of UTC.

**Filter Band Edge Control**
The Filter button on the front panel now toggles which band edge the Filter encoder adjusts, in addition to the existing behaviour using the Filter encoder's own button. The blue band indicator is drawn in the right place, and adjusting a band edge now catches and prevents invalid conditions.

### Bug Fixes

- **Noise reduction dropped audio after a cold power cycle**, caused by uninitialised DMAMEM.
- **The BIT screen misreported dual VFO presence.**

### Under-the-Hood Changes

- A GitHub Actions workflow compiles the firmware on every pull request.
- GPL headers added to all source files.
- `BUFFER_SIZE` renamed to `USB_BUFFER_SIZE` to avoid a namespace conflict with other libraries.
- Rotary encoder tuning tweaks *(contributed by Tom Metty, AJ8X)*.
- ArduinoJson documented as a build dependency *(contributed by AnttiVL)*.
- `Contributors.txt` moved to `code/src/PhoenixSketch/`.

## V1.2 Release Notes

### New Features

**Optional Analog SWR Measurement**
A new compile-time option `USE_ANALOG_SWR` enables SWR measurement using Teensy ADC pins 26 (forward) and 27 (reverse) instead of the AD7991 digital ADC. This provides an alternative for builders who prefer analog measurement or don't have the AD7991 chip. Enable this option by uncommenting `#define USE_ANALOG_SWR` in `Config.h`.

**SWR/Power Display Pane**
A new home screen pane displays real-time SWR and forward power during transmit:
- Shows SWR value (1.0-10.0) and forward power in watts
- Updates at 4 Hz during transmit
- Text displays in red during active transmit, white during receive
- Automatically detects transmit activity based on SWR measurement timing

### Under-the-Hood Changes

- Hardware register expanded from 32 to 64 bits to support TXVFOBIT for dual VFO tracking
- Display code optimized to skip spectrum/waterfall updates during SSB transmit mode
- Added `SI5351_DUAL_VFO_ADDR` constant (0x61) for dual VFO hardware configuration
- New `ReadSWRLastUpdateMs()` API function for tracking SWR measurement timing
- Added `DIRECT_COUPLED_TX` compile-time option (disabled by default)
- Added spare button mapping slot in Config.h
- Spectrum draw faster: `ShowSpectrum()` now back-buffers the yellow trace on LAYER2 and publishes the whole spectrum rect to LAYER1 in a single hardware `BTE_move` per sweep instead of erasing and redrawing every bin individually. Median `DrawSpectrumPane` cost drops from ~5 ms to ~2 ms per chunk; total CPU share falls from ~51% to ~45%, freeing budget for signal processing. Trace is clipped to leave the top 20 rows free for the bandwidth/scale labels. Baseline + Phase 1 measurements and plots are in `code/docs/DrawDisplay_Timing_Baseline.md`.

## V1.1 Release Notes

### Major New Features

**Dual VFO Architecture**
The radio now supports separate RX and TX VFOs using independent Si5351 clock outputs. This enables monitoring the transmit signal on the receiver during SSB transmission - you can now see your own transmitted spectrum on the display in real-time. The system auto-detects whether dual VFO hardware is present and adjusts operation accordingly.

**Automatic Calibration System**
Three new state machine-driven auto-calibration routines have been added:
- **RX IQ Calibration** - Automatically optimizes receive IQ balance to minimize opposite sideband leakage
- **TX IQ Calibration** - Auto-tunes transmit IQ parameters for optimal sideband suppression
- **TX Carrier Nulling** - Automatically minimizes carrier leakthrough using DC offset correction

All three use a gradient-based optimization algorithm that searches for optimal settings without requiring external test equipment. The calibration values are stored per-band.

**Desktop Radio Simulator**
A new SDL-based simulator (`radio_simulator`) allows testing the complete radio firmware on a desktop PC. Features include:
- Full 800x480 display emulation
- Keyboard mappings for all front panel buttons and encoders
- Selectable audio sources: computer input, two-tone test, single-tone, or RX IQ test signals
- Real-time DSP processing with audio output to computer speakers
- Configuration file read/write to persistent storage

### Under-the-Hood Changes

- Hardware register expanded from 32 to 64 bits to accommodate dual VFO state tracking
- VFO API renamed from `SetSSBVFOFrequency()` to `SetRXVFOFrequency()`/`SetTXVFOFrequency()`
- New hardware states added: `RFCalTransmitIQSingleVFO`, `RFCalTransmitIQDualVFO`, `RFCalTransmitCarrier`
- Improved test infrastructure with expanded mocks for OpenAudio, LittleFS, and ArduinoJson
- Added transmit chain unit tests
- Buffer print diagnostic added for debugging hardware register state

# File Organization

## Source Code Locations

The main Arduino sketch and all accompanying source files are located here:

* **Teensy Source Code**: `code/src/PhoenixSketch/`

The comprehensive unit tests, mocking functions, and their build files are located here:

* **Unit tests**: `code/test`

The same directory also builds the **desktop radio simulator** (`RadioSimulator_main.cpp` → the
`radio_simulator` target), which runs the firmware on a PC with an SDL-emulated display. A
simulated bench supplies the test signals and the power bridge every calibration needs; run it
with `--single` for single-VFO hardware. The `cal_walkthrough` target plays an operator through
every calibration in the simulator and checks the results (`CalWalkthrough_main.cpp`).

The step-by-step guide to calibrating a finished radio (frequency, receive and transmit IQ, power
and SWR, S-meter; single- and dual-VFO RF boards) is here:

* **Calibration guide**: `code/docs/CalibrationGuide/Calibration_Guide.html`

How CESSB works, how to set it up, and the bench and RF measurements behind it:

* **CESSB report**: `code/docs/CESSB_Report.html`

Useful sketches for testing the boards as you build them are here:

* **Board tests**: `code/src/BoardTest`

The sketch for the ATTiny85 in the main board power control block is here:

* **ATTiny85 power control**: `code/src/ATTiny85_On_Off`

Host-side Python tooling for measuring the radio on the bench — mostly hardware-in-the-loop test
suites driven over CAT with an Analog Discovery 2 — is here, each subdirectory with its own README:

* **Bench tools**: `code/tools` (including `filter_hil/` and `tx_filter_hil/`, which measure the
  receive and transmit DSP filters on the real radio at both sample rates)

An LLM-maintained knowledge base covering the firmware, the DSP theory behind it, the hardware
platform, and the development roadmap is here:

* **Knowledge wiki**: `wiki/` — start at `wiki/index.md`

## Useful Diagrams (.drawio files)

These diagrams can be edited with draw.io. Some are used to generate state machine code with StateSmith:

* **code/src/PhoenixSketch/ModeSm.drawio**: StateSmith radio mode state machine - controls transmit/receive states, mode selection (SSB/CW), and hardware transitions
* **code/src/PhoenixSketch/UISm.drawio**: StateSmith user interface state machine - manages display states, menu navigation, and screen layouts
* **images/state_machine_architecture.drawio**: High-level state machine architecture diagram showing how the state machines interact
* **code/docs/window_panes.drawio**: UI window pane layout designs and screen organization, button functions
* **code/docs/HAL_diagrams/T41_V12_board_api.drawio**: Hardware abstraction layer API documentation for the T41 V12 board interfaces

# Architecture overview

Phoenix SDR is built around a state machine-driven architecture that ensures deterministic hardware control. Events like button presses, CAT commands, or encoder turns are placed in an interrupt buffer and handled at a predictable point in the code, preventing state corruption. The code implements hardware abstraction for testability and modularity.

1. **Separation of Concerns**: Hardware control, signal processing, and display are isolated into separate modules with clear interfaces. Hardware interfaces (RFBoard, LPFBoard, BPFBoard) provide clean APIs, allowing mocking for unit tests.
2. **State Machine Control**: All hardware state changes flow through state machines (ModeSm, UISm, HardwareSm) ensuring deterministic, predictable behavior.
3. **Separated Display**: Display code is separated from the rest of code and reads the global state but never modifies it. As a demonstration of the display code separation, it can be disabled by commenting out a single line in `loop()` and the radio can operate without the display.
4. **Testing and Debugging**: An extensive set of unit tests ensure that changes to the code don't cause unexpected subtle bugs. The test framework enables you to use software debuggers to exercise the radio code, greatly speeding up the process of finding and fixing most bugs.

## State machines

The behavior of the radio is controlled by a set of state machines. Hardware interrupts, like button presses, are handled by the main loop and used to dispatch events to the Mode and UI state machines, as well as update the shared global configuration settings. The Mode State Machine drives the hardware state machine (`HardwareSm.cpp`), which is hand-written rather than generated; it both configures the hardware and owns the VFO frequency state (`HandleTuneState`). It in turn drives the four generated calibration state machines. The architecture of the state machines is shown in the diagram below.

![](images/state_machine_architecture.png)

The state of the radio hardware is controlled by a radio mode state machine. Using a state machine to control the hardware ensures that all hardware is always in a known configuration state. The state machine UML diagram is found in the file `code/src/PhoenixSketch/ModeSm.drawio`, and is shown below.

![The state machine that controls the radio operating mode](images/RadioModeSm-design.png)

Similarly, we use a state machine to control the user display. This helps to logically separate the display from the rest of the radio operation, making it more portable and extensible.

![The state machine that controls the radio operating mode](images/UISm-design.png)

State machines can be written entirely in C code, but it's easier to understand how the state machine operates through a drawing. We draw the state machines in a graphical environment and then generate the C code that implements the state machine using [StateSmith](https://github.com/StateSmith/StateSmith). The state machines shown above are examples of this.

## Control flow

The software runs in a loop as shown in the diagram below. It performs three major functions:

1. Handle interrupt events: if an interrupt was registered by, for example, a button being pressed, then pass the appropriate event on to the state machines.
2. Perform the appropriate signal processing, based on the current radio mode.
3. Update the display, based on the current UI state.

Then go back to step 1 and repeat. This loop should take at most 10ms to execute in order to avoid buffer overflows in the audio processing software.

![Program flow diagram](images/Program_flow_v1.png)

### Handling button presses

We don't want button presses to change the hardware state at random, unspecified times. In order to control the timing of when we respond to button presses, we attach the buttons to interrupts that set an interrupt event register. This register is checked and cleared only once in the main loop. 

## Remote control

Built with the **Dual Serial** USB type, the radio provides two serial interfaces over USB. The first, at a baud rate of 115200, prints debug messages. The second, at a baud rate of 38400, implements CAT control with a partial implementation of the Kenwood TS-480 CAT Interface.

Built with **Serial + MIDI + Audio** — the USB type digital mode needs — Teensyduino offers only one CDC port, so CAT moves to that first (and only) port and the debug output is compiled out to keep it from corrupting the CAT stream. Point your CAT client at the first port in that configuration.


# Build environment

## Arduino

This code has been tested with the Arduino IDE version 2.3.6. Configure your Arduino IDE to use the Teensyduino library following the instructions [here](https://www.pjrc.com/teensy/td_download.html). 

Install the following libraries via the Arduino Library Manager:

* Adafruit MCP23017 Arduino Library, by Adafruit (v2.3.2) (note: install with dependencies)
* ArduinoJson, by Benoit Blanchon (v7.4.3)

Some libraries need to be installed manually. The manual process is:

1. Go to the provided GitHub link for the library and download the library as a zip by clicking Code -> Download ZIP.
2. Import it into the Arduino 2 IDE by clicking Sketch -> Include Library -> Add .ZIP library, and then selecting the file you just downloaded.

The libraries to install using this process are:

* OpenAudio: [https://github.com/chipaudette/OpenAudio_ArduinoLibrary](https://github.com/chipaudette/OpenAudio_ArduinoLibrary)

Configure the Arduino IDE to compile with the following settings:

* USB type: **Serial + MIDI + Audio** if you want digital mode (FT8 etc.), otherwise **Dual Serial**. See the note under Remote control above — the choice determines which port carries CAT.
* 600 MHz
* Fast with LTO

You should see memory usage in the region of the figures below when compilation is complete. They
are indicative rather than exact — they move with every release, and with your `Config.h` options:
```
Memory Usage on Teensy 4.1:
  FLASH: code:302828, data:78444, headers:8868   free for files:7736324
   RAM1: variables:139744, code:299672, padding:28008   free for local variables:56864
   RAM2: variables:302528  free for malloc/new:221760
```

## StateSmith

[StateSmith](https://github.com/StateSmith/StateSmith) is used to generate state machine code from UML diagrams. The diagrams are drawn in draw.io, a graphical diagram editor. draw.io is available in an online version and a desktop version; use the Desktop version which you can download [here](https://www.drawio.com/).

You only need to install the StateSmith binary if you want to update the state machines. The code will compile without StateSmith installed.

Install the StateSmith binary using [these](https://github.com/StateSmith/StateSmith/wiki/CLI:-Download-or-Install) instructions. For simplicity, we recommend using the pre-built binaries rather than building it from source.

## Google Test

The test framework isn't needed to compile and run the code. If you want to modify the code, using the test framework is highly recommended as it will help you discover when your changes break the code.

The Test Driven Development framework we use is [Google Test](https://google.github.io/googletest/). You don't need to install it -- it is downloaded as part of the make process. You need to have [cmake](https://cmake.org/download/) installed. 

The first time you run the unit tests, start in the Phoenix directory and run the following command to create a build directory:

```bash
mkdir code/test/build
```

Then, to build and run the unit tests, do the following:

```bash
cd code/test/build
cmake ../ && make
ctest --output-on-failure
```

This will compile and run the unit test programs. You should see an output that looks something like this:

```bash
...
        Start 903: BenchRadios/PowerAutoCalE2E.Level1AbortRetryAndAccept/Radio1
903/904 Test #903: BenchRadios/PowerAutoCalE2E.Level1AbortRetryAndAccept/Radio1 ......   Passed   35.35 sec
        Start 904: BenchRadios/PowerAutoCalE2E.Level1AbortRetryAndAccept/Radio2
904/904 Test #904: BenchRadios/PowerAutoCalE2E.Level1AbortRetryAndAccept/Radio2 ......   Passed   33.60 sec

100% tests passed, 0 tests failed out of 904

Total Test time (real) = 251.89 sec
```

