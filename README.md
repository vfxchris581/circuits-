# Guitar Circuit Lab

Design guitar amplifiers and pedals from individual electronic parts and play through them while you do it. Standalone app and VST3 plugin for Windows 10/11 and macOS 10.15 or later (Intel and Apple Silicon, including 2015 Intel Macs).

There is no distortion algorithm in this project. The schematic you draw is solved as an electrical network at every sample, and the sound is the voltage at the output jack.

## What works now (0.1.0)

- **Circuit solver.** Full nodal analysis with Newton's method, exact elimination of the linear part, trapezoidal integration, DC operating point, small-signal response, harmonic analysis.
- **Parts.** 20 tube types, 20 diodes and rectifiers, bipolar transistors, JFETs, MOSFETs, op-amps (gain-bandwidth, slew rate and supply clipping), resistors, capacitors, pots, switches, chokes, output and power transformers with core saturation, reactive speaker loads, DC supplies with sag, AC mains.
- **17 reference circuits.** Four preamps, four power amps, two complete single-ended amps (one with a 5Y3 mains supply) and seven pedals. All are ordinary editable schematics.
- **Schematic editor.** Drag, wire, rotate, copy, merge circuits, undo and redo, live voltages on every wire.
- **Live editing.** New circuits are built on a background thread and faded in. Pots continue from the charge on every capacitor.
- **Chain.** Up to six circuits, a NAM capture slot, a designed cabinet with three microphones, two IR loaders.
- **Displays.** Frequency and phase response, harmonics, oscilloscope, spectrum, bias table.
- **32 host parameters** follow the pots in your circuits. Sessions store the whole rig, including IR and NAM files.

## Not built yet

- Delay, reverb, chorus, flanger, phaser, pitch, octave, wah and compressor reference circuits. Some need parts that do not exist here yet: bucket-brigade and digital delay chips, light-dependent resistors.
- Realistic chassis and pedal enclosure graphics.
- Saving your own component models. Part values are editable; tube and transistor curves are not.
- Relay coils (contacts are available as switches).

## How accurate it is

`tests/compare_spice.py` runs every reference circuit in ngspice and compares it with this engine.

| Compared with ngspice | Worst case over 16 circuits |
| --- | --- |
| DC bias voltage | below 0.01 mV |
| Frequency response, 20 Hz to 20 kHz | below 0.0001 dB |
| 1 kHz waveform, including clipping | 0.16 % RMS |

That shows the equations are solved correctly. How closely the equations match real parts is a separate question:

- Tube curves are fitted to datasheet operating points. Plate current and transconductance are within 6 % at those points (`tests/test_core.cpp`). The KT77 bias point and the grid-current constants for tubes other than the 12AX7 are estimates.
- Semiconductor and op-amp values are typical datasheet figures.
- **Speakers, cabinets and microphones are approximations of published curves, not measurements.** Load a measured IR when you need a specific cabinet.
- Circuits in the chain pass voltage forward only. Loading between two blocks is set by the source resistance of the next input jack. Merge two circuits into one block for full interaction.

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
