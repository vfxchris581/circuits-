# Circuit

Design guitar amplifiers and pedals from individual electronic parts and play through them while you do it. Standalone app and VST3 plugin for Windows 10/11 and macOS 10.15 or later (Intel and Apple Silicon, including 2015 Intel Macs).

Called Guitar Circuit Lab up to version 0.4.0. The plugin ID, session format and settings are unchanged, so existing projects open as before.

There is no distortion algorithm in this project. The schematic you draw is solved as an electrical network at every sample, and the sound is the voltage at the output jack.

**[Read the manual](docs/Circuit-Manual.pdf)** (PDF, also in the app under F1).

## What works now (0.7.1)

- **Circuit solver.** Full nodal analysis with Newton's method, exact elimination of the linear part, trapezoidal integration, DC operating point, small-signal response, harmonic analysis.
- **Parts.** 20 tube types, 20 diodes and rectifiers, bipolar transistors, JFETs, MOSFETs, op-amps (gain-bandwidth, slew rate and supply clipping), resistors, capacitors, pots, switches, chokes, output and power transformers with core saturation, reactive speaker loads, DC supplies with sag, AC mains.
- **41 reference circuits.** Seven preamps, seven power amps, two complete single-ended amps and 25 pedals and effects. Amp families: Marshall, Fender, Vox, Soldano, Hiwatt, Orange and Dumble-style. All are ordinary editable schematics.
- **Reverb.** A reverb DSP chip (plate, room, hall) and a tube-driven spring tank.
- **Delay and modulation chips.** Bucket-brigade lines (MN3007 and others), PT2399, CA3080 and LM13700, photocell optocouplers and CD4013 dividers. LFOs are real oscillator circuits, not hidden generators.
- **Net labels.** Name a net and it joins every label with the same name.
- **Schematic editor.** Drag, wire, rotate, copy, merge circuits, undo and redo, live voltages on every wire.
- **Live editing.** New circuits are built on a background thread and faded in. Pots continue from the charge on every capacitor.
- **Easy mode.** Splits any circuit into numbered stages, explains each stage and part in plain words, and guides you through building a circuit part by part with glowing outlines. The explanations are worked out from the wiring, so they also cover circuits you change or draw.
- **Drag and drop.** Carry a part from the list onto the bench. Everything it can connect to lights up: drop it on a wire to put it in line, on a tube to swap it, on a resistor to put it alongside, or on a pin to connect it.
- **Chain in any order.** Up to ten circuits, a NAM capture and the cabinet stage (three mics, two IR loaders). Drag a card to move it; circuits keep running, so delay and reverb tails survive. Levels between pedals and amp stages are matched automatically, like an effects loop.
- **Fresh page.** The standalone app opens blank, with buttons for templates, presets, drawing, guided builds, files and your last session.
- **Presets.** 26 factory presets in five styles and six templates, all matched in loudness, plus your own.
- **Tuner.** Standard, meter and strobe displays, 20 tunings from chromatic to 8-string and bass, A4 from 420 to 460 Hz. On synthetic guitar strings it reads within 1 cent; the test is in `tests/test_app.cpp`.
- **Gear view.** The chain as real-looking equipment: pedals, amp heads with glowing tubes, and the cabinet you picked, with working knobs, switches and lights. A preamp followed by a power amp shares one head. Ten pedal finishes and five amp finishes. All faces are original designs.
- **Background picture.** Shown behind the whole window; switch it off in the File menu. Light graphics also turns it off.
- **Displays.** Frequency and phase response, harmonics, oscilloscope, spectrum, bias table.
- **64 host parameters** follow the pots in your circuits. Sessions store the whole rig, including IR and NAM files.

## Not built yet

- Pitch shifting by musical intervals. The octave pedals and chorus vibrato are analog; a harmoniser needs a digital chip model.
- Saving your own component models. Part values are editable; tube and transistor curves are not.
- Relay coils (contacts are available as switches).

## How accurate it is

`tests/compare_spice.py` runs the reference circuits in ngspice and compares it with this engine.

| Compared with ngspice | Worst case over 30 circuits |
| --- | --- |
| DC bias voltage | below 0.01 mV |
| Frequency response, 20 Hz to 20 kHz | below 0.0001 dB |
| 1 kHz waveform, including clipping | 0.16 % RMS |

The other circuits contain clocked chips, photocells or free-running oscillators that ngspice has no matching start or part for. `tests/test_core.cpp` checks those by what they do: echo time against the chip formula, sweep depth, LFO stability under loud playing, compression, gating, octave content.

That shows the equations are solved correctly. How closely the equations match real parts is a separate question:

- Tube curves are fitted to datasheet operating points. Plate current and transconductance are within 6 % at those points (`tests/test_core.cpp`). The KT77 bias point and the grid-current constants for tubes other than the 12AX7 are estimates.
- Bucket-brigade clock drivers are idealised: one control voltage sets the clock rate. PT2399 converter noise and clock bleed are not modelled. Photocell curves are representative.
- The reverb chip runs an original algorithm, not a copy of a commercial chip's program. The spring tank is a dispersive delay model with typical tank figures, not a measured tank.
- Hiwatt, Orange and Dumble-style component values are representative, not transcribed from a particular amp.
- Circuits and captures are mono. Anything placed after the cabinet stage therefore plays in mono.
- "Style" pedals follow the layout of the originals with some simplifications, stated in each circuit's notes.
- Semiconductor and op-amp values are typical datasheet figures.
- **Speakers, cabinets and microphones are approximations of published curves, not measurements.** Load a measured IR when you need a specific cabinet.
- Circuits in the chain pass voltage forward only. Loading between two blocks is set by the source resistance of the next input jack. Merge two circuits into one block for full interaction.

## Tutorial and manual

`tools/manual.py` builds the PDF manual, and `tools/tutorial.py` records the video tutorial from the running app (Linux, `-DGCL_FILM=ON`). The guitar in the video is synthetic, from `tests/Guitar.h`; the narration is a synthetic voice.

## Build

Needs CMake 3.22 or later and a C++20 compiler. JUCE and Neural Amp Modeler Core are downloaded automatically.

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --parallel
    ctest --test-dir build -C Release --output-on-failure

GitHub Actions builds the Windows installer and the universal macOS DMG on every push; pushing a tag such as `v0.1.0` publishes a release.

## Layout

| Folder | Contents |
| --- | --- |
| `core/` | Circuit description, component models, solver, reference circuits, cabinet model. No GUI or plugin code. |
| `app/` | JUCE processor and interface |
| `tests/` | Engine tests, full plugin test, ngspice comparison |
| `tools/` | Command-line analyser and the tube curve fitter |
| `installer/` | Inno Setup script and DMG script |

## Older Macs

The solver uses AVX2 when the processor has it (every 2015 Mac does). If you hear dropouts, turn on **Light graphics**, use 1x or 2x oversampling, and raise the audio buffer to 128 or 256 samples. Processor use depends on the number of tubes and transistors; the CPU figure at the top right is live.

## Third-party software

- [JUCE 8](https://juce.com): AGPLv3 or a JUCE licence. **Distributing a closed-source build needs a JUCE licence.**
- [NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore): MIT. Eigen: MPL2. nlohmann/json: MIT.

Product names mentioned in the reference circuits belong to their owners and only identify the classic designs that inspired them.
