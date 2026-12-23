// The tutorial, scene by scene. Every say() line is both the caption and the narration (tools/tutorial.py makes the voice from it).
using Scene = std::function<void(Film&)>;
inline Rc buildSpot(Film& f) { auto* b = f.ed->view.build(); auto* p = b ? b->target.find(b->next) : nullptr; if (! p) { fprintf(stderr, "%s: nothing left to build\n", f.name.toRawUTF8()); return {}; } const auto r = f.ed->view.bounds(*p); return f.area(f.ed->view, Rc(f.ed->view.toScreen(r.getTopLeft()), f.ed->view.toScreen(r.getBottomRight())).toNearestInt()); }
inline void dropNext(Film& f, double s) { auto& l = f.ed->palette; int row = 1; for (int i = 0; i < (int) l.shown.size(); ++i) if (l.shown[(size_t) i].type == Palette::part) { row = i; break; } f.to(f.listRow(l.list, row).getCentre().translated(-40, 0), s * .45); f.drag(buildSpot(f).getCentre(), s, .2); f.wait(.25); }
inline Rc ringOf(Film& f, int page) { for (auto& b : f.ed->gear.boxes) if (page >= 100 ? b->page() == page : ! b->spec.blocks.empty() && b->spec.blocks[0] == page) return f.area(*b); fprintf(stderr, "no gear box\n"); return {}; }
inline Rc gearKnob(Film& f, int page, const String& n) { for (auto& b : f.ed->gear.boxes) for (auto& c : b->controls) if (c.block == page && c.name == n) return f.area(*c.c); fprintf(stderr, "no gear knob %s\n", n.toRawUTF8()); return {}; }
inline Rc view(Film& f) { return f.area(f.ed->view); }
inline juce::Image shotFile(const String& n) { return juce::ImageFileFormat::loadFrom(juce::File("/home/claude/film").getChildFile(n)); }

inline const std::map<String, Scene>& scenes() { static const std::map<String, Scene> s {
{ "s00", [](Film& f) { f.cursorA = 0; f.preset("Classic Crunch"); f.ed->setGear(true); f.title(0, "Circuit", "Video tutorial for version 0.7"); f.wantStill = true; f.stillA = 1; f.wait(.8);
    f.say("Welcome to Circuit, a workbench for guitar amps and pedals."); f.sync(.2); f.wantStill = false; f.play(1, 4.2); f.listen(.5);
    f.say("Every sound here comes from the circuit itself. The app works out the voltage at every part, thousands of times a second."); f.at(1.2); f.ed->setGear(false); f.at(2.5); f.zoom(f.part("V1").getUnion(f.part("V2")).expanded(160, 200), 2.2); f.sync();
    f.wide(); f.say("In this video you will set up your sound, tune, play the presets, and then change circuits and build one of your own."); f.at(2); f.ed->setEasy(true); f.at(3); f.sync(.5); } },

{ "s01", [](Film& f) { f.cursorA = 0; f.chapter = "Set up your sound"; const auto a = shotFile("standalone.png"), b = shotFile("standalone_settings.png"); f.picture(a); f.title(1, "Set up your sound", "For the standalone app"); f.wantStill = true; f.stillA = 1; f.wait(1.7);
    f.picture(a); f.say("The first time you open the app, a yellow bar says that the audio input is muted. That is on purpose, so an open microphone cannot howl through your speakers."); f.sync();
    f.picture(b); f.say("Plug in your guitar, turn your speakers down or use headphones, and press Settings on that bar."); f.sync(); f.say("Choose your audio interface for input and output, then untick Mute audio input."); f.sync();
    f.say("If you feel a delay when you play, pick a smaller buffer size in the same window. 128 samples is a good place to start. If the sound crackles, go one step larger."); f.sync();
    f.say("In a recording program you can skip all this. Put the Circuit plugin on a guitar track and the program takes care of the audio."); f.sync(.5); } },

{ "s02", [](Film& f) { f.chapterCard(2, "The fresh page", "Where everything starts"); f.mouse = { 1500, 860 };
    f.say("The app always opens on a fresh page. There is nothing in the way yet, so your guitar passes straight through."); f.sync();
    f.say("From here you can start from a template, or browse the factory presets."); f.at(.6); f.to(f.btn("Start from a template").getCentre(), 1); f.at(1.2); f.to(f.btn("Browse factory presets").getCentre(), .9); f.sync();
    f.say("You can draw your own circuit from nothing, or let the app guide you through building one step by step."); f.at(.4); f.to(f.btn("Draw my own circuit").getCentre(), .9); f.at(1.6); f.to(f.btn("Build one step by step").getCentre(), .8); f.sync();
    f.say("Open a file brings back a rig you saved. After your first session you also get a button called Continue where I left off."); f.at(.2); f.to(f.btn("Open a file").getCentre(), .8); f.sync();
    f.say("The manual is here as well. For a new fresh page at any time, open the File menu and choose New."); f.at(.2); f.to(f.btn("Read the manual").getCentre(), .7); f.at(1.6); f.press("File", .9); f.to(f.menuItem("New (fresh page)").getCentre(), .5); f.sync(.4); f.key("Escape"); } },

{ "s03", [](Film& f) { f.preset("Clean amp"); f.chapterCard(3, "The tuner", "Standard, meter and strobe"); f.mouse = { 1300, 700 }; f.wait(.3);
    f.say("Tune first. Press the Tuner button, or the T key."); f.at(.5); f.press("Tuner", .9); f.sync();
    f.say("In Standard mode, play one string and read the big note. Lights on the left mean too low, lights on the right mean too high."); f.at(3); f.pluck(39.82, 5.5); f.sync(.1); f.listen(.1);
    f.say("When the middle light turns green, you are in tune."); f.pluck(40.0, 3.4); f.sync(.1); f.listen(.1);
    f.say("Meter mode shows the same reading as a needle. Each mark is a few cents. A hundred cents make one fret."); f.at(.2); f.press("Meter", .8); f.pluck(44.86, 6); f.sync(.1); f.pluck(45.0, 2.6); f.listen(.1);
    f.say("Strobe is the most exact. The disc is driven by the string itself. If it turns left you are low, if it turns right you are high."); f.press("Strobe", .8); f.pluck(49.93, 4); f.listen(0); f.pluck(50.06, 3.6); f.sync(.1); f.listen(0);
    f.say("When it stands still, the note is right. Use it to set the intonation of your bridge."); f.pluck(50.0, 5); f.sync(.1); f.listen(.1);
    f.say("Pick your tuning here: standard, drop tunings, seven and eight strings, and bass. The tuner then listens for those strings only."); f.at(.4); f.to(f.area(f.ed->tuner.tuning).getCentre(), .8); f.click(); f.wait(.4); f.at(1.6); f.menu("Drop C"); f.pluck(36.0, 3.6); f.sync(.1); f.listen(0);
    f.say("Mute is on, so nobody hears you tune. Press Close, and the sound comes back."); f.at(.2); f.to(f.area(f.ed->tuner.mute).getCentre(), .8); f.at(1.6); f.press("Close", .8); f.sync(.4); } },

{ "s04", [](Film& f) { f.chapterCard(4, "Templates and presets", "Ready to play"); f.mouse = { 1400, 800 };
    f.say("Templates are simple starting points: a clean amp, a crunch amp, a metal amp, a small tube amp, a pedalboard for your real amp, and an experiment bench."); f.at(.3); f.press("Start from a template", .9); f.sync();
    f.say("One click loads one."); f.to(f.listRow(f.ed->browser.items, 1).getCentre().translated(-300, 0), .8); f.click(); f.sync(.5); f.play(1, 4.3); f.listen(.6);
    f.say("The factory presets are finished sounds, sorted by style. They are all set to the same loudness, so you compare the tone and not the volume."); f.at(1); f.to(f.listRow(f.ed->browser.catList, 1).getCentre(), .9); f.click(); f.sync();
    auto hear = [&](int cat, int row, int kind, double secs, double drop = 0) { f.to(f.listRow(f.ed->browser.catList, cat).getCentre(), .6); f.click(); f.to(f.listRow(f.ed->browser.items, row).getCentre().translated(-300, 0), .6); f.click(); f.wait(.45); f.caption(f.ed->browser.nameOf(row)); f.play(kind, secs, drop); f.listen(.7); };
    hear(1, 0, 0, 4.9); hear(3, 0, 2, 4.6); hear(4, 0, 3, 6.4); hear(5, 0, 4, 5.4);
    f.say("When you find one you like, press Done. Undo brings back what you had before."); f.at(.2); f.press("Done", .9); f.sync(.4); } },

{ "s05", [](Film& f) { f.preset("Tight Modern Rhythm"); f.chapterCard(5, "Around the window", "The chain, the knobs, the levels"); f.mouse = { 1200, 600 };
    const auto o = f.proc.rig().chain(); f.say("This row is your signal chain. The guitar goes in on the left, and the sound comes out on the right."); f.box(f.card(0).getUnion(f.card((int) o.size() - 1))); f.sync(); f.nobox();
    f.say("Click a card to see its circuit. Click the light on a card to switch it off and on."); f.at(.2); f.to(f.card(1).getCentre(), .8); f.click(); f.at(.9); f.to({ f.card(0).getX() + 25, f.card(0).getCentreY() }, .7); f.click(); f.at(.5); f.click(); f.sync();
    f.say("In the middle is the circuit you are hearing. The colour of a wire shows its voltage."); f.at(.3); f.zoom(view(f).withTrimmedRight(500), 1); f.sync(.5); f.wide(.8);
    f.say("The controls of that circuit are down here. Drag a knob up or down. The sound follows at once."); f.play(1, 9.5); f.at(1); f.turn("Gain", -55, 1.4); f.at(.6); f.turn("Gain", 60, 1.6); f.sync(); f.listen(.4);
    f.say("At the top, Input matches the level of your guitar, and Output sets how loud the app is. The gate cuts hum between notes."); f.at(.6); f.box(f.area(f.ed->in)); f.at(2.8); f.box(f.area(f.ed->out)); f.at(2.2); f.box(f.area(f.ed->gate)); f.sync(); f.nobox();
    f.say("Watch the input meter. Turn Input down if it turns red."); f.at(.2); f.play(1, 2.4); f.to({ f.area(f.ed->in).getRight() + 9, 33 }, .8); f.sync(); f.listen(.2);
    f.say("The box on the right is oversampling. Two times suits most sounds. If the CPU figure gets high, choose one times.", ""); f.at(.2); f.to(f.area(f.ed->quality).getCentre(), .8); f.sync(.4); } },

{ "s06", [](Film& f) { f.preset("Tight Modern Rhythm"); f.chapterCard(6, "Gear view", "The same rig as real equipment"); f.mouse = { 1200, 600 };
    f.say("If you would rather look at pedals and amps than at diagrams, press Gear view."); f.at(1); f.press("Gear view", .9); f.sync();
    f.say("This is the same rig. These knobs are the same knobs, and the footswitch turns the pedal off and on."); f.at(.6); { auto k = gearKnob(f, 0, "Drive"); f.to(k.getCentre(), .8); f.drag(f.mouse.translated(0, -70), 1); f.drag(f.mouse.translated(0, 70), .8); } { auto r = f.area(f.ed->gear.boxes[0]->stomp); f.to(r.getCentre(), .7); f.click(); f.wait(.5); f.click(); } f.sync();
    f.say("Right-click a pedal or amp to change its finish."); f.at(.3); { auto r = ringOf(f, 0); f.to({ r.getX() + r.getWidth() * .24f, r.getY() + r.getHeight() * .62f }, .7); f.click(3); f.wait(.3); f.menu("Finish", true); f.menu(GearBox::finishes(GearBox::pedal)[1]); } f.sync(); f.play(2, 4.2); f.listen(.5);
    f.say("Double-click it, and you are back inside its circuit."); f.at(.6); { auto r = ringOf(f, 0); f.to({ r.getX() + r.getWidth() * .3f, r.getY() + r.getHeight() * .64f }, .7); f.dbl(); } f.sync(.6); } },

{ "s07", [](Film& f) { f.preset("Clean amp"); f.chapterCard(7, "Add pedals, in any order", "Building your own rig"); f.mouse = { 1200, 600 };
    f.say("Press Add circuit to bring in another pedal or amp. There are forty-one circuits to choose from."); f.at(.5); f.to(f.card(4).getCentre(), .9); f.click(); f.wait(.3); f.menu("Add to the chain", true); { String c, want; for (auto& l : gcl::library()) if (l.name.find("PT2399") != l.name.npos) { c = l.category; want = l.name; } f.menu(c, true); f.menu(want); } f.sync();
    f.say("An echo. It goes to its usual place by itself, after the preamp."); f.sync(); f.play(4, 5); f.listen(1.2);
    f.say("But you decide. Drag a card, and drop it anywhere in the chain. Here the echo goes in front of the amp."); f.at(1.6); { const int e = [&] { for (int i = 0; i < (int) f.proc.rig().blocks.size(); ++i) if (String(f.proc.rig().blocks[(size_t) i].circuit.name).contains("PT2399")) return i; return 0; }(); f.to(f.card(f.chainPos(e)).getCentre(), .8); f.drag({ f.card(0).getX() + 40, f.card(0).getCentreY() }, 1.4, .4); } f.sync(.5);
    f.say("Any effect can go in front of or behind any other, even after the cabinet. Right-click a card to rename it or remove it."); f.at(3.6); f.to(f.card(0).getCentre(), .5); f.click(3); f.wait(.3); f.to(f.menuItem("Remove from the chain").getCentre(), .6); f.sync(.4); f.key("Escape"); } },

{ "s08", [](Film& f) { f.preset("Crunch amp"); f.chapterCard(8, "Cabinet, microphones, captures", "The last part of the sound"); f.mouse = { 1200, 600 };
    f.say("Click the cabinet card. You choose the speaker and the box, and put up to three microphones in front of it."); f.at(.2); f.to(f.card(f.chainPos(101)).getCentre(), .8); f.click(); f.at(1.2); f.box(f.area(f.ed->cab.speaker).getUnion(f.area(f.ed->cab.box))); f.sync(); f.nobox();
    auto micAt = [&] { int c, w; auto b = f.ed->cab.boxArea(c, w); const float s = b.getWidth() / ((float) c + .25f), rad = s * .43f; auto& q = f.proc.rig().cab.mic[0]; const Pt p(b.getX() + s * (.625f + (float) (q.driver % c)) + (float) q.offCentre * rad * .9f, b.getY() + s * (.625f + (float) (q.driver / c)) + (float) q.heightCm / 15 * rad); return std::make_pair(f.ed->getLocalPoint(&f.ed->cab, p) * S, rad * S); };
    f.say("Drag the numbered microphone. Near the middle of the speaker is bright. Near the edge is darker."); f.play(1, 8.6); f.at(.8); { auto m = micAt(); f.to(m.first, .7); const auto& q = f.proc.rig().cab.mic[0]; const Pt mid = m.first.translated(-(float) q.offCentre * m.second * .9f, 0); f.drag(mid, 1); f.at(.8); f.wait(.3); f.drag(mid.translated(m.second * .82f, 0), 1.4); } f.sync(); f.listen(.4);
    f.say("If you own impulse responses, load up to two of them here. Untick Designed cabinet to hear only those."); f.at(.2); f.box(f.area(f.ed->cab.ir[0].on).getUnion(f.area(f.ed->cab.ir[1].load))); f.at(3); f.box(f.area(f.ed->cab.on)); f.sync(); f.nobox();
    f.say("The NAM card plays Neural Amp Modeler captures. Load a capture file and use it like an amp, with your own pedals in front of it.", ""); f.at(.2); f.to(f.card(f.chainPos(100)).getCentre(), .8); f.click(); f.at(1.4); f.to(f.btn("Load .nam file").getCentre(), .9); f.sync(.5); } },

{ "s09", [](Film& f) { f.preset("Small tube amp"); f.chapterCard(9, "Easy mode", "What is this circuit doing?"); f.mouse = { 1200, 600 };
    f.say("Circuits look complicated at first. Press Easy mode, and the app explains them in plain words."); f.at(1.6); f.press("Easy mode", .9); f.sync();
    f.say("Every circuit is a row of stages. They are numbered here in the order your guitar signal passes through them."); f.at(.5); f.box(view(f)); f.sync(); f.nobox();
    f.say("Press Start to walk through them. On the right you read what each stage does."); f.at(.4); f.press("Start", .9); f.at(1.4); f.box(f.area(f.ed->coach)); f.sync(); f.nobox();
    f.say("Next takes you further along: the first tube, the volume control, the power tube, and the transformer that drives the speaker."); for (int i = 0; i < 4; ++i) { f.at(1.2); f.press("Next", i ? .2 : .6); } f.sync();
    f.say("Click any single part, and you learn what that part is for."); f.at(.8); f.to(f.part("C4").getCentre(), .9); f.click(); f.sync(1.2); } },

{ "s10", [](Film& f) { f.chapterCard(10, "Build your first tube stage", "Step by step, eleven parts"); f.ed->setEasy(false); f.mouse = { 1300, 850 };
    f.say("Now build one yourself. On the fresh page, press Build one step by step, and choose My first tube stage."); f.at(1.4); f.press("Build one step by step", .9); f.at(.9); f.menu("My first tube stage (start here)"); f.sync(); f.ed->view.zoomToFit(); f.wait(.3);
    const int total = (int) f.ed->view.build()->steps.size(); f.say("The next part is always at the top of the list on the left. Drag it onto the glowing outline and let go."); f.at(2.2); dropNext(f, 1.6); f.sync();
    f.say("It wires itself up. The guide on the right tells you why the part is there."); f.at(1.2); dropNext(f, 1.2); f.at(.3); f.box(f.area(f.ed->coach)); f.sync(); f.nobox();
    f.say("Do the same with the rest: resistors, a tube, a few capacitors, the volume control and the output jack."); for (int i = 2; i < total - 1; ++i) dropNext(f, .75); f.sync();
    f.say("The power supply comes last. As soon as it is in, the tube wakes up and you hear the circuit."); f.at(1.2); dropNext(f, 1.3); f.sync(.4); f.play(1, 4.4); f.listen(.6);
    f.say("That is a real gain stage, the same building block that every tube preamp is made of."); f.sync(.5); } },

{ "s11", [](Film& f) { f.ed->setEasy(false); f.preset("Classic Crunch"); f.chapterCard(11, "Change a circuit", "Swap parts and hear the difference"); f.mouse = { 1200, 600 };
    f.say("Now the fun part. You can change anything while you play, and nothing can break."); f.sync(.1); f.play(1, 4.3); f.listen(.4);
    f.say("Drag a different tube from the list and drop it on the second tube. The bar at the top tells you what will happen."); f.at(.3); f.zoom({ 0, 150, 1290, 645 }, 1); f.to(f.paletteRow("12AU7").getCentre().translated(-30, 0), 1); f.at(.4); f.drag(f.part("V2").getCentre(), 2, .9); f.sync(.4); f.caption("12AU7 in the second stage: less gain, cleaner"); f.play(1, 4.3); f.listen(.4);
    f.wide(.7); f.say("Less gain, and a cleaner sound. Undo puts the old tube back."); f.at(1.6); f.press("Undo", .9); f.sync();
    f.say("Click a part to change its value. This capacitor decides how much bass goes on to the next tube."); f.zoom(f.part("C3").expanded(420, 210), .9); f.to(f.part("C3").getCentre(), .7); f.click(); f.at(1); f.zoom(f.area(f.ed->inspector).expanded(300, 0), 1.1); f.sync();
    f.say("Type a smaller value, one nanofarad, and press Enter."); f.at(.2); if (! f.ed->inspector.rows.empty()) f.to(f.area(*f.ed->inspector.rows[0].edit).getCentre().translated(-40, 0), .8); f.click(); f.wait(.1); f.ed->inspector.rows[0].edit->selectAll(); f.type("1n"); f.wait(.3); f.key("Return"); f.sync(.3); f.wide(.7); f.caption("Coupling capacitor 1 nF: thin and tight"); f.play(1, 4.3); f.listen(.4);
    f.say("Thin and tight. You just changed the amp the same way an amp builder does, with one part."); f.sync();
    f.say("To add a part, drop it on a wire and it goes in line. Drop it on a pin and it connects there. The green marks show every place it fits."); f.zoom({ 0, 150, 1290, 645 }, .8); f.to(f.paletteRow("Metal film").getCentre().translated(-30, 0), .9); { auto a = f.part("C3"), b = f.part("Gain"); f.ripple = 0; f.button(true); f.wait(.15); f.to({ (a.getX() + a.getRight()) / 2 + 60, view(f).getCentreY() - 80 }, 1.6); f.at(1.2); f.to({ a.getRight() + 14, a.getCentreY() }, .8); f.sync(.3); f.to(f.paletteRow("Metal film").getCentre(), .9); f.button(false); f.wait(.3); f.key("Escape"); f.to({ 1050, 560 }, .5); f.wide(.7); juce::ignoreUnused(b); }
    f.say("To wire by hand, drag from one pin to another. R rotates a part, Delete removes it, and F fits the drawing to the window."); f.sync(.5); } },

{ "s12", [](Film& f) { f.preset("Classic Crunch"); f.chapterCard(12, "See the sound", "Response, harmonics, scope, bias"); f.mouse = { 1200, 600 }; auto tab = [&](const char* t) { f.press(t, .7); }; const auto pane = f.area(f.ed->analyser);
    f.say("The panel at the bottom right measures the circuit you are looking at."); f.at(.5); f.zoom(pane, 1.3); f.sync();
    f.say("Response shows how loud bass, mids and treble come through. Turn a tone control and watch the line move."); f.at(2.4); f.wide(.7); f.turn("Treble", 60, 1); f.turn("Bass", 60, 1); f.sync(.6);
    f.say("Harmonics shows the overtones that the circuit adds. More bars means more distortion."); f.at(.2); tab("Harmonics"); f.zoom(pane, .8); f.sync(); f.wide(.6);
    f.say("The scope draws the sound wave while you play. A flat top is clipping, and that is what you hear as distortion."); f.at(.1); tab("Scope"); f.play(3, 8); f.zoom(pane, .8); f.sync(); f.listen(.2); f.wide(.6);
    f.say("Bias lists the resting voltage and current of every tube and transistor, and a tube turns red when it runs too hot."); f.at(.1); tab("Bias"); f.zoom(pane, .8); f.sync(.5); f.wide(.7); } },

{ "shotstest", [](Film& f) { f.preset("Clean amp"); f.press("Tuner"); f.to(f.area(f.ed->tuner.tuning).getCentre(), .8); f.click(); f.wait(.4); f.menu("Drop C"); for (int i = 0; i < 4; ++i) { f.pump(300); printf("%d windows, open menus: %d, tuning %s\n", juce::Desktop::getInstance().getNumComponents(), (int) juce::PopupMenu::dismissAllActiveMenus() , f.ed->tuner.tuning.getText().toRawUTF8()); } f.snap("test"); } },
{ "s13", [](Film& f) { f.preset("Singing Lead"); f.chapterCard(13, "Save your work", "And a few last tips"); f.mouse = { 1200, 600 };
    f.say("To keep a sound, open Presets and press Save my rig as a preset. Give it a name, and it appears under My presets."); f.at(.8); f.press("Presets", .8); f.at(.5); f.press("Save my rig as a preset", .8); f.wait(.7); f.sync(.4); f.key("Return"); f.wait(1);
    f.say("The File menu saves the whole rig as a file, so you can back it up or send it to a friend. It can also save a single circuit."); f.at(.2); f.press("Done", .7); f.press("File", .7); f.to(f.menuItem("Save rig...").getCentre(), .5); f.sync(.4);
    f.say("On an older computer, choose Light graphics in the same menu. It leaves more power for the sound."); f.at(.3); f.to({ f.mouse.x, f.menuItem("Light graphics (for older computers)").getCentreY() }, .7); f.sync(.4); f.key("Escape"); f.to({ 1150, 640 }, .6);
    f.say("In a recording program, the whole rig is saved with your song, and the knobs can be automated."); f.sync();
    f.say("The manual covers every screen in detail. Press F1 to open it."); f.sync(.4); f.say("That is Circuit. Now plug in, change one part, and listen."); f.sync(.2); f.cursorA = 0; f.play(3, 6.6); f.wait(3.2); f.title(0, "Circuit", "github.com/vfxchris581/circuits-"); f.wantStill = true; f.chapter = {}; f.caption({}); f.listen(2.2); } },

// ---- pictures for the manual
{ "shotsgear", [](Film& f) { f.preset("Tight Modern Rhythm"); f.to({ 1200, 900 }); f.ed->setGear(true); f.pump(900); f.snap("gear"); } },
{ "shots", [](Film& f) { auto part = [&](const char* n, Rc r) { f.snap(n, r); }; auto stage = [&] { f.pump(500); f.wait(.3); };
    stage(); f.snap("start"); f.preset("Clean amp"); f.to({ 1200, 700 }); stage(); f.ed->showTuner(true); auto& t = f.ed->tuner; auto listen = [&](double m) { f.pluck(m, 2.2); for (int i = 0; i < 48; ++i) { for (int b = 0; b < 5; ++b) { f.ab.clear(); for (int k = 0; k < 320 && f.inPos < f.in.size(); ++k) f.ab.setSample(0, k, f.in[f.inPos++]); f.proc.processBlock(f.ab, f.mb); } t.tick(); } f.pump(60); }; const Rc tr = f.area(t, t.panel()); listen(39.86); part("tuner_standard", tr); t.setMode(1); listen(45.09); part("tuner_meter", tr); t.setMode(2); listen(50); part("tuner_strobe", tr); f.ed->showTuner(false);
    f.press("Presets"); f.ed->browser.openAt("Metal rhythm"); f.ed->browser.load(0); f.pump(600); f.snap("browser"); f.ed->browser.openAt("Templates"); f.pump(200); f.snap("templates"); f.ed->hideBrowser();
    f.preset("Classic Crunch"); f.to({ 1200, 700 }); f.pump(900); f.snap("main"); f.snap("chain", { 0, 66, W, 92 }); f.press("Library"); f.to(f.menuItem("Add to the chain").getCentre()); f.click(); f.pump(300); f.to(f.menuItem("Pedals: drive and fuzz").getCentre()); f.click(); f.pump(400); f.snap("library"); f.key("Escape"); f.key("Escape"); f.key("Escape");
    
    f.preset("Drop Tuned Chug"); f.ed->show(101); f.to({ 1890, 940 }); f.pump(900); f.snap("cabinet", { 0, 160, W, AH - 160 }); f.ed->show(100); f.pump(400); f.snap("nam", { 0, 160, W, AH - 160 }); f.ed->show(0);
    f.preset("Small tube amp"); f.ed->setEasy(true); f.press("Start"); f.press("Next"); f.to({ 900, 940 }); f.pump(500); f.snap("easy"); f.ed->setEasy(false);
    f.proc.newRig(); f.ed->structure = {}; f.ed->show(0); f.ed->startBuild(gcl::firstLesson().name, "Pedals: drive"); f.pump(500); f.ed->view.zoomToFit(); for (int i = 0; i < 4; ++i) f.ed->view.placeNext(); f.pump(700); f.snap("build"); f.ed->setEasy(false);
    f.preset("Classic Crunch"); f.to(f.paletteRow("12AU7").getCentre()); f.button(true); f.wait(.2); for (int i = 0; i < 8; ++i) f.to(f.mouse + (f.part("V2").getCentre() - f.mouse) * .4f); f.to(f.part("V2").getCentre()); f.pump(300); f.snap("drag"); f.to(f.paletteRow("12AU7").getCentre()); f.button(false); f.wait(.3); f.key("Escape");
    f.to(f.part("C3").getCentre()); f.click(); f.pump(300); f.snap("inspector", { W - 640, 160, 640, 560 }); f.ed->view.selection.clear(); f.ed->syncAll(); const Rc pane = f.area(f.ed->analyser); for (auto n : { "Response", "Harmonics", "Bias" }) { f.press(n); f.pump(900); f.to({ 900, 560 }); f.pump(300); part((String("an_") + n).toRawUTF8(), pane); } f.press("Scope"); f.play(3, 2.2); for (int i = 0; i < 40; ++i) f.frame(); part("an_Scope", pane); f.press("Spectrum"); f.play(1, 3); for (int i = 0; i < 40; ++i) f.frame(); part("an_Spectrum", pane);
    f.press("File"); f.pump(200); f.snap("filemenu", { 0, 0, 640, 420 }); f.key("Escape"); } },
}; return s; }
