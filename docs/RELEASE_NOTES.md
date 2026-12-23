First build of Guitar Circuit Lab.

- **Windows 10/11 (64-bit):** run the Setup file. It installs the standalone app and the VST3 plugin.
- **macOS 10.15 or later (Intel and Apple Silicon):** open the DMG, drag the app to Applications and the plugin to VST3 Plug-Ins.

These builds are not signed with a paid developer certificate, so Windows SmartScreen and macOS will warn on first launch. On a Mac, open Privacy and Security settings and choose Open Anyway.

See the README for what is included, what is not built yet, and how accuracy was checked.

## 0.2.0

- 17 new pedals: Klon, Bluesbreaker and DS-1-style drives, compressor, noise gate, buffer, five-band EQ, wah, phaser, flanger, chorus, tremolo, analog delay, digital echo, reverb, octave up, sub-octave.
- New parts: bucket-brigade delays, PT2399, transconductance amps, optocouplers, flip-flop dividers, net labels.
- The solver handles oscillators and trigger circuits.

## 0.3.0

- Hiwatt, Orange and Dumble-style preamps and power amps.
- Drag any circuit, the NAM capture or the cabinet to any place in the chain; up to ten circuits.
- New digital reverb (plate, room, hall) and tube spring reverb. They replace the earlier three-chip reverb, which sounded like separate echoes.
- Time effects are now added after the preamp instead of in front of it, and bypass follows its circuit when moved.

## 0.4.0

- Parts list: rows light up under the mouse, the part you are holding stays marked, and headings fold their group.
- Drag a part straight onto the bench. Landing spots glow, and a bar at the top says what will happen when you let go. Parts wire themselves up.
- Easy mode: numbered stages, plain-language explanations, a shorter parts list, and step-by-step builds of a first tube stage or any library circuit. An unfinished build lets the sound pass by.
- Parts with no wires are ringed in red in Easy mode.
- Light graphics has moved to the File menu.

## 0.5.0

- New name and icon: Guitar Circuit Lab is now called Circuit. Projects, saved rigs and settings carry over.
- On Windows the installer removes the old-named version. On a Mac, delete the old app and plugin yourself.
- New background picture. File, Background picture turns it off.

## 0.6.0

- Gear view: your whole chain as pedals, amp heads and a speaker cabinet with working controls. The button is at the right of the chain.
- Double-click a piece of gear to open its circuit. Right-click to choose a finish; it is saved with the rig.

## 0.7.0

- Tuner with standard, meter and strobe displays, 20 tunings, adjustable reference pitch and mute. Press Tuner or T.
- The app opens on a fresh page. "Continue where I left off" brings back the last session. In a recording program, your project opens as before.
- 26 factory presets and six templates, matched in loudness. Save your own under My presets.
- PDF manual, in the app (F1), in the installer and in the DMG.
- File, New clears the rig; undo brings it back. The last circuit in the chain can now be removed.
- Fixed: the panel on the right drew two texts on top of each other when a new part was picked up while another was selected.
- The Bias display fits on one line, and tooltips are easier to read.

## 0.7.1

- Fixed: the finished app and plugin refused every NAM capture with "No config parser registered for architecture". The finished app is now checked with real captures on every build.
