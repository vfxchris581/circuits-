#include "Presets.h"
#include "Panels.h"
using juce::Graphics; using juce::String; using juce::Justification;
// Chain syntax: part of a library name, then control=value pairs. '|' separates the circuits in playing order.
// speaker, box and microphone are positions in the lists of core/Cabinet.cpp.
enum { V30, Green, Cream, G12H, Blue, C12N, EVM, D120, Legend, Ten, Eight }; enum { B1x8 = 0, B1x10, B1x12, B1x12c, B2x10, B2x12, B2x12s, B2x12c, B4x10, B4x12, B4x12o, B4x12v }; enum { M57, M421, M609, R121, R160, C87, C414 };
static float trimOf(const String& n) { static const std::map<String, float> t {
#include "PresetTrims.inc"
    }; auto i = t.find(n); return i == t.end() ? 0.f : i->second; }
const std::vector<Preset>& presets() { static const std::vector<Preset> all = [] { std::vector<Preset> v; auto add = [&](const char* c, const char* n, const char* a, const char* chain, int sp, int bx, int mic, double off, double dist, int mic2 = -1, float gate = -100, bool cab = true) { v.push_back({ c, n, a, chain, sp, bx, mic, off, dist, mic2, gate, trimOf(n), cab }); };
    const char* T = "Templates"; 
    add(T, "Clean amp", "A clean American preamp, a 22 watt power amp and an open 2x12. A good base for pedals.", "blackface|22 W", C12N, B2x12, M57, .35, 4);
    add(T, "Crunch amp", "A British preamp and a 50 watt power amp into a 4x12. From rhythm crunch to classic lead.", "2203|50 W", Green, B4x12, M57, .3, 3);
    add(T, "Metal amp", "An overdrive in front of a high-gain preamp and a tight 100 watt power amp.", "808:Drive=.15,Tone=.6,Level=.85|high-gain|4x 6L6", V30, B4x12o, M57, .3, 3, -1, -66);
    add(T, "Small tube amp", "One simple 5 watt amp in a single circuit. The easiest complete amp to study and change.", "Single-ended 5 W amp (6V6)", Ten, B1x10, M57, .3, 4);
    add(T, "Pedalboard for a real amp", "Drive, chorus and echo with no amp and no cabinet. Run it into the front of your own amp.", "808|chorus|PT2399:Mix=.35", V30, B4x12, M57, .3, 3, -1, -100, false);
    add(T, "Experiment bench", "The tube stage from the first lesson, ready to take apart. It cannot break and every change is heard at once.", "@lesson", Legend, B1x12, M57, .3, 4);
    const char* C = "Clean"; 
    add(C, "Glass Clean", "Bright and open with plenty of headroom.", "blackface:Volume=.33,Treble=.62,Bass=.42|4x 6L6:Volume=.75,Presence=.6", D120, B2x12, C414, .4, 8);
    add(C, "Warm Jazz", "Round and dark for chords and single notes.", "blackface:Volume=.30,Treble=.28,Bass=.55|22 W:Volume=.7", EVM, B1x12c, M421, .7, 5);
    add(C, "Chiming Class A", "Jangly top end that breaks up when you dig in.", "top-boost:Volume=.33,Treble=.65,Bass=.35|4x EL84:Volume=.55,Cut=.4", Blue, B2x12, M57, .35, 5);
    add(C, "Squeezed Funk", "A compressor evens out quick clean picking.", "Dyna:Sensitivity=.55,Level=.7|blackface:Volume=.34,Treble=.65,Bass=.3|22 W", C12N, B2x10, M57, .25, 4);
    add(C, "Chorus Clean", "Wide, watery clean from the eighties.", "blackface:Volume=.34,Treble=.65,Bass=.35|chorus:Rate=.35,Depth=.55|4x 6L6:Volume=.7", D120, B2x12c, C414, .4, 8);
    const char* K = "Crunch"; 
    add(K, "Edge of Breakup", "Clean when you play softly, gritty when you hit it.", "blackface:Volume=.62,Treble=.6,Bass=.35|22 W:Volume=.85", Legend, B2x12, M57, .3, 4);
    add(K, "Classic Crunch", "The British rock rhythm sound.", "2203:Gain=.42,Treble=.6,Middle=.7,Bass=.5,Master=.42|50 W:Volume=.62", Green, B4x12, M57, .3, 3);
    add(K, "Boosted Class A", "A clean boost pushes a chiming amp into singing breakup.", "MOSFET:Gain=.35,Volume=.6|top-boost:Volume=.36,Treble=.5,Bass=.4|4x EL84:Volume=.5", Blue, B2x12, R121, .3, 12);
    add(K, "Loud and Open", "Big, stiff and punchy, for ringing chords.", "hi-fi preamp:Volume=.72,Treble=.55,Middle=.6,Master=.65|hi-fi 100:Volume=.85", G12H, B4x12, M57, .35, 4);
    add(K, "Thick British Crunch", "Woolly low mids and a soft top.", "F.A.C.:Gain=.68,Bass=.5,Treble=.55,Master=.85|120 W:Volume=.8", Cream, B4x12, M57, .35, 3);
    add(K, "Little Amp Turned Up", "Five watts, flat out, into a small speaker.", "Single-ended 5 W amp (6V6):Volume=.92", Eight, B1x8, M57, .3, 5);
    const char* M = "Metal rhythm"; 
    add(M, "Tight Modern Rhythm", "Palm mutes that stop dead, with the low end under control.", "808:Drive=.08,Tone=.62,Level=.9|high-gain:Gain=.62,Bass=.45,Middle=.45,Treble=.58|4x 6L6:Presence=.6", V30, B4x12o, M57, .28, 2, -1, -62);
    add(M, "Eighties Thrash", "A boosted British amp for fast down-picking.", "808:Drive=.2,Tone=.6,Level=.85|2203:Gain=.85,Bass=.5,Middle=.42,Treble=.68,Master=.6|50 W:Presence=.65", G12H, B4x12, M57, .28, 2, -1, -62);
    add(M, "Buzzsaw", "A distortion pedal slammed into a dirty amp. Raw and ugly in a good way.", "Black distortion:Distortion=.62,Filter=.22,Volume=.55|2203:Gain=.5,Bass=.6,Middle=.75,Treble=.62|50 W", V30, B4x12, M57, .25, 2, -1, -58);
    add(M, "Doom Wall", "A huge sustain fuzz for slow riffs in low tunings.", "sustain fuzz:Sustain=.75,Tone=.42,Volume=.75|F.A.C.:Gain=.55,Bass=.6,Treble=.5,Master=.9|120 W:Volume=.8", Cream, B4x12o, M421, .4, 4, -1, -66);
    add(M, "Drop Tuned Chug", "Tight bass and strong upper mids for drop C and lower. Two microphones.", "808:Drive=.05,Tone=.7,Level=.95|high-gain:Gain=.55,Bass=.32,Middle=.55,Treble=.6|120 W:H.F. Drive=.55", V30, B4x12o, M57, .28, 2, R121, -62);
    const char* L = "Lead"; 
    add(L, "Singing Lead", "Smooth high gain with an echo behind it.", "high-gain:Gain=.72,Bass=.5,Middle=.65,Treble=.5|PT2399:Time=.6,Repeats=.35,Mix=.28|4x 6L6", V30, B4x12, M57, .4, 4, -1, -66);
    add(L, "Smooth Boutique Lead", "Vocal midrange that blooms into feedback.", "boutique lead:Volume=.62,Overdrive=.7,Ratio=.55,Middle=.65,Treble=.5,Master=.85|boutique 100", EVM, B1x12c, M57, .4, 5);
    add(L, "Shred Lead", "Saturated and even, with a short plate reverb.", "808:Drive=.25,Tone=.5,Level=.85|2203:Gain=.8,Middle=.7,Treble=.55|50 W", V30, B4x12v, M57, .35, 3, R121, -64);
    add(L, "Vintage Fuzz Lead", "A germanium-style fuzz into a loud amp. Turn down your guitar to clean it up.", "Two-transistor:Fuzz=.8,Volume=.5|2203:Gain=.3,Middle=.6,Treble=.5|50 W", G12H, B4x12, M57, .35, 4);
    add(L, "Octave Fuzz Solo", "Splits single notes an octave up. Best above the 7th fret on the neck pickup.", "Octave-up:Fuzz=.6,Level=.55|2203:Gain=.30,Treble=.5,Master=.45|50 W:Volume=.65", G12H, B4x12, M57, .35, 4);
    const char* A = "Ambient and effects"; 
    add(A, "Big Hall", "A clean amp in a very large hall.", "blackface:Volume=.34,Treble=.55|Digital reverb:Decay=.7,Tone=.5,Mix=.5|22 W", C12N, B2x12, C414, .4, 10);
    add(A, "Slapback", "One quick echo for rockabilly and country.", "blackface:Volume=.48,Treble=.6|PT2399:Time=.12,Repeats=.12,Mix=.4|22 W", C12N, B2x10, M57, .3, 5);
    add(A, "Slow Phase", "A slow four-stage sweep over warm crunch.", "phaser:Rate=.22|2203:Gain=.34,Middle=.6,Master=.42|50 W:Volume=.6", Green, B4x12, M57, .35, 4);
    add(A, "Tremolo Swamp", "Pulsing volume on an amp about to break up.", "blackface:Volume=.52,Treble=.5|tremolo:Depth=.7,Rate=.45|22 W", Legend, B1x12, M57, .35, 5);
    add(A, "Surf Tank", "A tube spring tank in front of a bright clean amp.", "spring reverb unit:Dwell=.6,Reverb=.6|blackface:Volume=.36,Treble=.68|22 W", C12N, B2x12, M57, .3, 5);
    return v; }(); return all; }

bool makeRig(const Preset& p, Rig& out, String* problem) {
    Rig r; auto fail = [&](const String& s) { if (problem) *problem = p.name + ": " + s; return false; };
    for (auto part : juce::StringArray::fromTokens(String(p.chain), "|", "")) { const String who = part.upToFirstOccurrenceOf(":", false, false).trim(); gcl::Circuit c; int found = 0; if (who == "@lesson") { c = gcl::firstLesson(); found = 1; } else for (auto& l : gcl::library()) if (l.name.find(who.toStdString()) != l.name.npos) { c = l.make(); ++found; } if (found != 1) return fail(who + " matches " + String(found) + " circuits");
        for (auto kv : juce::StringArray::fromTokens(part.fromFirstOccurrenceOf(":", false, false), ",", "")) { const String k = kv.upToFirstOccurrenceOf("=", false, false).trim(); bool hit = false; for (auto& q : c.parts) if (String(q.name) == k) { q.params["pos"] = kv.fromFirstOccurrenceOf("=", false, false).getDoubleValue(); hit = true; } if (! hit) return fail(who + " has no control " + k); }
        r.blocks.push_back({ std::move(c), true, -1 }); }
    r.cab.speaker = p.speaker; r.cab.box = p.box; r.cabOn = p.cab; auto& m = r.cab.mic; m[0].model = p.mic; m[0].offCentre = p.off; m[0].distanceCm = p.dist; m[1].on = p.mic2 >= 0; m[1].model = p.mic2 >= 0 ? p.mic2 : 3; m[1].distanceCm = p.mic2 >= 0 ? 6 : 12; m[1].level = .7; m[2].on = false; m[2].model = 5; m[2].distanceCm = 60; r.cab.align = p.mic2 >= 0; r.trim = p.trim; out = std::move(r); return true;
}
bool applyPreset(Processor& p, const Preset& q) { Rig r; if (! makeRig(q, r)) return false; p.applyRig(std::move(r), {}, q.gate); return true; }
juce::File userPresetFolder() { return settings().getFile().getSiblingFile("Presets"); }
bool applyPresetFile(Processor& p, const juce::File& f) {
    const auto t = juce::ValueTree::fromXml(f.loadFileAsString()); Rig r; if (! t.hasType("GuitarCircuitLab") || ! Rig::fromTree(t.getChildWithName("Rig"), r)) return false; std::vector<bool> on; float gate = -100; auto value = [&](const String& id, float d) { for (auto c : t.getChildWithName("Params")) if (c["id"].toString() == id) return (float) c["value"]; return d; };
    for (auto& b : r.blocks) on.push_back(value("block" + String(b.slot + 1), 1) > .5f); gate = value("gate", -100); p.applyRig(std::move(r), on, gate); return true;
}

// ---------------------------------------------------------------- fresh page
StartPage::StartPage(Processor& p) : proc(p) { for (auto* b : { &templates, &factory, &blank, &guided, &open, &last, &manual }) addAndMakeVisible(b); templates.setColour(juce::TextButton::buttonColourId, look::copper.darker(.45f)); }
juce::Rectangle<int> StartPage::page() const { return getLocalBounds().withSizeKeepingCentre(std::min(getWidth() - 40, 620), 378); }
void StartPage::sync() { last.setVisible(proc.hasLastSession()); resized(); }
void StartPage::paint(Graphics& g) { look::benchBack(g, *this); auto r = page(); auto top = r.removeFromTop(112); g.setColour(look::bench.withAlpha(.72f)); g.fillRoundedRectangle(page().toFloat().expanded(16), 14); g.setColour(look::ink); g.setFont(look::font(30, true)); g.drawText("A fresh page", top.removeFromTop(62), Justification::centredBottom); g.setColour(look::dim); g.setFont(look::font(15)); g.drawText("Your guitar passes straight through until you add something.", top, Justification::centredTop); }
void StartPage::resized() { auto r = page(); r.removeFromTop(112); const int w = (r.getWidth() - 12) / 2; auto row = [&](juce::Component& a, juce::Component& b) { auto q = r.removeFromTop(64); a.setBounds(q.removeFromLeft(w)); b.setBounds(q.removeFromRight(w)); r.removeFromTop(12); }; row(templates, factory); row(blank, guided); if (last.isVisible()) row(open, last); else { open.setBounds(r.removeFromTop(64).withSizeKeepingCentre(w, 64)); r.removeFromTop(12); } manual.setBounds(r.removeFromTop(34).withSizeKeepingCentre(170, 34)); }

// ---------------------------------------------------------------- preset browser
Browser::Browser(Processor& p) : proc(p) { catList.setRowHeight(38); items.setRowHeight(62); for (auto* l : { &catList, &items }) { l->setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack); l->setMouseCursor(juce::MouseCursor::PointingHandCursor); addAndMakeVisible(l); } catList.setTitle("Categories"); items.setTitle("Presets"); addAndMakeVisible(save); addAndMakeVisible(close); close.onClick = [this] { if (onClose) onClose(); }; setWantsKeyboardFocus(true);
    save.onClick = [this] { auto* w = new juce::AlertWindow("Save my rig as a preset", "Give it a name. It appears under My presets.", juce::MessageBoxIconType::NoIcon, this); w->addTextEditor("n", "My preset"); w->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey)); w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey)); w->enterModalState(true, juce::ModalCallbackFunction::create([this, w](int k) { const auto n = juce::File::createLegalFileName(w->getTextEditorContents("n").trim()); if (k != 1 || n.isEmpty()) return; auto d = userPresetFolder(); d.createDirectory(); auto f = d.getChildFile(n + ".gclrig"); if (f.existsAsFile()) f = f.getNonexistentSibling(); const bool ok = f.replaceWithText(proc.saveState().toXmlString()); if (onLoaded) onLoaded(ok ? "Saved " + f.getFileNameWithoutExtension() : String("The preset could not be written")); openAt("My presets"); }), true); };
    openAt("Templates"); }
void Browser::openAt(const String& c) { cats.clear(); for (auto& p : presets()) cats.addIfNotAlreadyThere(p.category); cats.add("My presets"); cat = c; catList.updateContent(); catList.selectRow(std::max(0, cats.indexOf(c)), false, true); refresh(); }
void Browser::refresh() { list.clear(); for (auto& p : presets()) if (p.category == cat) list.push_back({ p.name, p.about, &p, {} }); if (cat == "My presets") for (auto& f : userPresetFolder().findChildFiles(juce::File::findFiles, false, "*.gclrig")) list.push_back({ f.getFileNameWithoutExtension(), "Saved " + f.getLastModificationTime().toString(true, true, false, true), nullptr, f }); if (cat == "My presets") std::sort(list.begin(), list.end(), [](auto& a, auto& b) { return a.name.compareNatural(b.name) < 0; }); items.updateContent(); items.deselectAllRows(); for (int i = 0; i < rows(); ++i) if (list[(size_t) i].name == current) items.selectRow(i, true, true); items.repaint(); repaint(); }
void Browser::load(int i) { if (i < 0 || i >= rows()) return; const auto e = list[(size_t) i]; const bool ok = e.p ? applyPreset(proc, *e.p) : applyPresetFile(proc, e.f); if (ok) current = e.name; items.repaint(); if (onLoaded) onLoaded(ok ? String() : String("That preset could not be opened")); }
bool Browser::keyPressed(const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; } return false; }
void Browser::Cats::paintListBoxItem(int i, Graphics& g, int w, int h, bool sel) { if (i >= b.cats.size()) return; if (sel) { g.setColour(look::copper.withAlpha(.28f)); g.fillRoundedRectangle(4, 2, (float) w - 8, (float) h - 4, 6); } g.setColour(sel ? look::glow : look::ink); g.setFont(look::font(15, sel)); g.drawText(b.cats[i], 16, 0, w - 20, h, Justification::centredLeft); }
void Browser::Items::paintListBoxItem(int i, Graphics& g, int w, int h, bool sel) { if (i >= b.rows()) return; auto& e = b.list[(size_t) i]; const bool cur = e.name == b.current; auto r = juce::Rectangle<float>(4, 3, (float) w - 10, (float) h - 6); g.setColour(cur ? look::copper.withAlpha(.26f) : look::raised.withAlpha(sel ? .95f : .72f)); g.fillRoundedRectangle(r, 7); if (cur) { g.setColour(look::copper); g.drawRoundedRectangle(r.reduced(.7f), 7, 1.5f); } g.setColour(look::ink); g.setFont(look::font(16, true)); g.drawText(e.name, 20, 8, w - 40, 22, Justification::centredLeft); g.setColour(look::dim); g.setFont(look::font(13.5f)); g.drawFittedText(e.about, 20, 30, w - 40, 22, Justification::centredLeft, 1, .8f); }
void Browser::Items::listBoxItemClicked(int i, const juce::MouseEvent& e) {
    if (! e.mods.isPopupMenu()) { b.load(i); return; } if (i >= b.rows() || b.list[(size_t) i].p) return; const auto f = b.list[(size_t) i].f; juce::PopupMenu m; m.addItem(1, "Move to the trash"); juce::Component::SafePointer<Browser> me(&b); m.showMenuAsync(juce::PopupMenu::Options().withMousePosition(), [me, f](int c) { if (me && c == 1) { f.moveToTrash(); me->refresh(); } }); }
void Browser::paint(Graphics& g) { look::panelBack(g, *this); g.setColour(look::ink); g.setFont(look::font(22, true)); g.drawText(cat == "Templates" ? "Templates" : cat == "My presets" ? "My presets" : "Factory presets: " + cat, 226, 14, getWidth() - 520, 32, Justification::centredLeft); g.setColour(look::dim); g.setFont(look::font(13)); g.drawText("Click to hear it, then press Done. Undo brings your old rig back.", 18, getHeight() - 30, getWidth() - 36, 22, Justification::centredLeft); if (rows() == 0) { g.setFont(look::font(15)); g.drawText("Nothing here yet. Build a sound, then press Save my rig as a preset.", 226, 70, getWidth() - 250, 30, Justification::centredLeft); } }
void Browser::resized() { auto r = getLocalBounds().reduced(14, 12); auto t = r.removeFromTop(36); close.setBounds(t.removeFromRight(80)); t.removeFromRight(8); save.setBounds(t.removeFromRight(190)); r.removeFromTop(10); r.removeFromBottom(24); catList.setBounds(r.removeFromLeft(200)); r.removeFromLeft(12); items.setBounds(r); }
