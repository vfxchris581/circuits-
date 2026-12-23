#include "Processor.h"
#include "Guide.h"
#include "Editor.h"
#include "NAM/dsp.h"
#include "NAM/get_dsp.h"
#include "NAM/model_config.h"
#include <cstdio>
#include <cstdlib>
#include "Resampler.h"

using juce::String; using juce::ValueTree;
namespace {
String knobId(int i) { return "knob" + String(i + 1); }
juce::AudioProcessorValueTreeState::ParameterLayout layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l; using F = juce::AudioParameterFloat; auto P = [](const String& s) { return juce::ParameterID(s, 1); };
    l.add(std::make_unique<F>(P("input"), "Input level", juce::NormalisableRange<float>(-24, 24, .1f), 0.f, juce::AudioParameterFloatAttributes().withLabel("dB")));
    l.add(std::make_unique<F>(P("output"), "Output level", juce::NormalisableRange<float>(-40, 24, .1f), -6.f, juce::AudioParameterFloatAttributes().withLabel("dB")));
    l.add(std::make_unique<F>(P("gate"), "Noise gate", juce::NormalisableRange<float>(-100, -20, .5f), -100.f, juce::AudioParameterFloatAttributes().withLabel("dB")));
    l.add(std::make_unique<juce::AudioParameterChoice>(P("quality"), "Oversampling", juce::StringArray { "1x", "2x", "4x", "8x" }, 1));
    for (int i = 0; i < kMaxBlocks; ++i) l.add(std::make_unique<juce::AudioParameterBool>(P("block" + String(i + 1)), "Block " + String(i + 1) + " on", true));
    for (int i = 0; i < kKnobs; ++i) l.add(std::make_unique<F>(P(knobId(i)), "Control " + String(i + 1), juce::NormalisableRange<float>(0, 1), .5f));
    return l;
}
void setMem(ValueTree& t, const char* id, const juce::MemoryBlock& m) { if (m.getSize() > 0) t.setProperty(id, juce::var(m), nullptr); }
juce::MemoryBlock getMem(const ValueTree& t, const char* id) { auto v = t[id]; if (auto* b = v.getBinaryData()) return *b; juce::MemoryBlock m; if (v.isString()) m.fromBase64Encoding(v.toString()); return m; }
} // namespace

// ---------------------------------------------------------------- playing order
std::vector<int> Rig::chain() const {
    const int n = (int) blocks.size(), a = std::clamp(namAt, 0, n), c = std::clamp(cabAt, 0, n); std::vector<int> o;
    for (int i = 0; i <= n; ++i) { if (a == i && ! (c == i && cabFirst)) o.push_back(kNamItem); if (c == i) o.push_back(kCabItem); if (a == i && c == i && cabFirst) o.push_back(kNamItem); if (i < n) o.push_back(i); }
    return o;
}
void Rig::place(const std::vector<int>& o) {
    const int n = (int) blocks.size(); int k = 0; bool cab = false; cabFirst = false;
    for (int e : o) { if (e == kNamItem) { namAt = k == n ? 99 : k; cabFirst = cab; } else if (e == kCabItem) { cabAt = k == n ? 99 : k; cab = true; } else ++k; }
}
void Rig::setChain(const std::vector<int>& o) {
    std::vector<Block> b; for (int e : o) if (e < (int) blocks.size()) b.push_back(blocks[(size_t) e]);
    if (b.size() != blocks.size() || std::count(o.begin(), o.end(), kNamItem) != 1 || std::count(o.begin(), o.end(), kCabItem) != 1) return;
    blocks = std::move(b); place(o);
}
int Rig::insert(Block b, int pos) {
    auto o = chain(); const int id = (int) blocks.size(); blocks.push_back(std::move(b)); pos = std::clamp(pos, 0, (int) o.size()); o.insert(o.begin() + pos, id); setChain(o);
    return (int) std::count_if(o.begin(), o.begin() + pos, [](int e) { return e < 100; });
}
void Rig::remove(int i) { if (i < 0 || i >= (int) blocks.size()) return; auto o = chain(); std::erase(o, i); blocks.erase(blocks.begin() + i); place(o); }

// ---------------------------------------------------------------- saved form
ValueTree Rig::toTree() const {
    ValueTree t("Rig"); t.setProperty("version", 2, nullptr); t.setProperty("namAt", namAt, nullptr); t.setProperty("cabAt", cabAt, nullptr); t.setProperty("cabFirst", cabFirst, nullptr); t.setProperty("trim", trim, nullptr);
    for (auto& b : blocks) { ValueTree c("Block"); c.setProperty("on", b.on, nullptr); c.setProperty("slot", b.slot, nullptr); if (b.finish >= 0) c.setProperty("finish", b.finish, nullptr); if (b.guide.isNotEmpty()) { c.setProperty("guide", b.guide, nullptr); c.setProperty("pending", b.pending, nullptr); } c.setProperty("circuit", String::fromUTF8(b.circuit.save().c_str()), nullptr); t.appendChild(c, nullptr); }
    ValueTree k("Cabinet"); k.setProperty("on", cabOn, nullptr); k.setProperty("speaker", cab.speaker, nullptr); k.setProperty("box", cab.box, nullptr); k.setProperty("back", cab.back, nullptr); k.setProperty("room", cab.room, nullptr); k.setProperty("roomSize", cab.roomSize, nullptr); k.setProperty("align", cab.align, nullptr); k.setProperty("cone", coneDrive, nullptr);
    for (auto& m : cab.mic) { ValueTree q("Mic"); q.setProperty("on", m.on, nullptr); q.setProperty("model", m.model, nullptr); q.setProperty("driver", m.driver, nullptr); q.setProperty("off", m.offCentre, nullptr); q.setProperty("dist", m.distanceCm, nullptr); q.setProperty("height", m.heightCm, nullptr); q.setProperty("angle", m.angleDeg, nullptr); q.setProperty("level", m.level, nullptr); q.setProperty("pan", m.pan, nullptr); q.setProperty("invert", m.invert, nullptr); k.appendChild(q, nullptr); }
    t.appendChild(k, nullptr);
    for (auto& s : ir) { ValueTree q("Ir"); q.setProperty("on", s.on, nullptr); q.setProperty("name", s.name, nullptr); q.setProperty("invert", s.invert, nullptr); q.setProperty("level", s.level, nullptr); q.setProperty("pan", s.pan, nullptr); q.setProperty("delay", s.delayMs, nullptr); q.setProperty("low", s.lowCut, nullptr); q.setProperty("high", s.highCut, nullptr); setMem(q, "wav", s.wav); t.appendChild(q, nullptr); }
    ValueTree n("Nam"); n.setProperty("on", namOn, nullptr); n.setProperty("name", namName, nullptr); n.setProperty("in", namIn, nullptr); n.setProperty("out", namOut, nullptr); setMem(n, "file", namFile); t.appendChild(n, nullptr);
    return t;
}
bool Rig::fromTree(const ValueTree& t, Rig& out) {
    if (! t.hasType("Rig")) return false;
    Rig r; int slot = 0; auto num = [](const ValueTree& q, const char* id, double d) { const double v = (double) q.getProperty(id, d); return std::isfinite(v) ? v : d; };
    r.namAt = juce::jlimit(0, 99, (int) num(t, "namAt", 99)); r.cabAt = juce::jlimit(0, 99, (int) num(t, "cabAt", 99)); r.cabFirst = t.getProperty("cabFirst", false); r.trim = (float) juce::jlimit(-40., 40., num(t, "trim", 0));
    for (auto c : t) {
        if (c.hasType("Block") && r.blocks.size() < (size_t) kMaxBlocks) { Block b; std::string e; b.on = c.getProperty("on", true); b.slot = c.getProperty("slot", (int) r.blocks.size()); b.finish = juce::jlimit(-1, 99, (int) num(c, "finish", -1)); b.guide = c["guide"].toString(); b.pending = c.getProperty("pending", false); if (! gcl::Circuit::load(c["circuit"].toString().toStdString(), b.circuit, e)) return false; if (b.guide.isNotEmpty()) b.circuit.uidFloor = gcl::kGuideIds; r.blocks.push_back(std::move(b)); }
        else if (c.hasType("Cabinet")) {
            r.cabOn = c.getProperty("on", true); r.cab.speaker = juce::jlimit(0, (int) gcl::speakers().size() - 1, (int) num(c, "speaker", 0)); r.cab.box = juce::jlimit(0, (int) gcl::boxes().size() - 1, (int) num(c, "box", 9)); r.cab.back = num(c, "back", -1); r.cab.room = num(c, "room", .1); r.cab.roomSize = num(c, "roomSize", .4); r.cab.align = c.getProperty("align", false); r.coneDrive = (float) num(c, "cone", .5);
            int i = 0; for (auto q : c) if (i < 3) { auto& m = r.cab.mic[i++]; m.on = q["on"]; m.model = juce::jlimit(0, (int) gcl::mics().size() - 1, (int) num(q, "model", 0)); m.driver = (int) num(q, "driver", 0); m.offCentre = num(q, "off", .3); m.distanceCm = num(q, "dist", 3); m.heightCm = num(q, "height", 0); m.angleDeg = num(q, "angle", 0); m.level = num(q, "level", 1); m.pan = num(q, "pan", 0); m.invert = q["invert"]; } }
        else if (c.hasType("Ir") && slot < 2) { auto& s = r.ir[slot++]; s.on = c["on"]; s.name = c["name"]; s.invert = c["invert"]; s.level = (float) num(c, "level", 0); s.pan = (float) num(c, "pan", 0); s.delayMs = (float) num(c, "delay", 0); s.lowCut = (float) num(c, "low", 20); s.highCut = (float) num(c, "high", 20000); s.wav = getMem(c, "wav"); }
        else if (c.hasType("Nam")) { r.namOn = c["on"]; r.namName = c["name"]; r.namIn = (float) num(c, "in", 0); r.namOut = (float) num(c, "out", 0); r.namFile = getMem(c, "file"); }
    }
    out = std::move(r); return true;
}

// ---------------------------------------------------------------- audio-side helpers
struct Processor::NamSlot { std::unique_ptr<nam::DSP> dsp; gcl::RateBridge res; bool resample = false; double gain = 1; NamSlot* next = nullptr; std::vector<double> in, out;
    void process(double* x, int n) { std::copy(x, x + n, in.begin()); auto run = [this](double* i, double* o, int m) { double *a[1] { i }, *b[1] { o }; dsp->process(a, b, m); }; if (resample) res.process(in.data(), out.data(), n, run); else run(in.data(), out.data(), n); for (int k = 0; k < n; ++k) x[k] = out[(size_t) k] * gain; } };
struct Processor::Tone { juce::dsp::IIR::Filter<float> lo[2][2], hi[2][2]; juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delay[2] { juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>(4096), juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>(4096) }; float loNow[2] { 0, 0 }, hiNow[2] { 0, 0 }, dNow[2] { 0, 0 }, gL[2] { 0, 0 }, gR[2] { 0, 0 }; };

static void checkCaptures(Processor&);
Processor::Processor() : AudioProcessor(BusesProperties().withInput("Guitar", juce::AudioChannelSet::mono()).withOutput("Output", juce::AudioChannelSet::stereo())), juce::Thread("Circuit builder"), params(*this, nullptr, "Params", layout()), tone(std::make_unique<Tone>()) {
    pIn = params.getRawParameterValue("input"); pOut = params.getRawParameterValue("output"); pGate = params.getRawParameterValue("gate"); pOs = params.getRawParameterValue("quality");
    for (int i = 0; i < kMaxBlocks; ++i) { blockOn[(size_t) i] = params.getRawParameterValue("block" + String(i + 1)); volts[(size_t) i] = std::vector<std::atomic<float>>(kMaxNets); refVolts[(size_t) i] = 1; }
    for (int i = 0; i < kKnobs; ++i) knob[(size_t) i] = params.getParameter(knobId(i));
    for (int i = 0; i < 2; ++i) { irL[i] = irR[i] = 0; irDelay[i] = 0; irLo[i] = 20; irHi[i] = 20000; }
    model.cab.mic[1].on = false; model.cab.mic[1].model = 3; model.cab.mic[1].distanceCm = 12; model.cab.mic[2].on = false; model.cab.mic[2].model = 5; model.cab.mic[2].distanceCm = 60;
    model.cabOn = false;                                     // a fresh page: the guitar passes straight through
    assignSlots(model); assignKnobs(model, true); commit(); startThread(juce::Thread::Priority::normal);
    if (wrapperType == wrapperType_Standalone) checkCaptures(*this);
}
void Processor::reportLatency() { setLatencySamples((int) std::lround(segments.load() * over[0][(size_t) wantOs.load()].latency()) + (namOn ? namLatency.load() : 0)); }
Processor::~Processor() { cancelPendingUpdate(); signalThreadShouldExit(); notify(); stopThread(10000); delete namPending.exchange(nullptr); delete namCur; auto* s = namRetired.exchange(nullptr); while (s) { auto* n = s->next; delete s; s = n; } }

// ---------------------------------------------------------------- editing
juce::RangedAudioParameter* Processor::knobFor(const gcl::Component& c) const { const int k = (int) c.get("knob"); return c.kind == gcl::Kind::Pot && k >= 1 && k <= kKnobs ? knob[(size_t) k - 1] : nullptr; }
double Processor::knobValue(const gcl::Component& c) const { auto* p = knobFor(c); return p ? p->getValue() : c.get("pos"); }
void Processor::assignKnobs(Rig& r, bool push) {
    // Each pot keeps its own host parameter for life, so automation stays attached while the circuit changes.
    std::array<bool, kKnobs + 1> used {};
    for (auto& b : r.blocks) for (auto& p : b.circuit.parts) if (p.kind == gcl::Kind::Pot) { const int k = (int) p.get("knob"); if (k >= 1 && k <= kKnobs && ! used[(size_t) k]) used[(size_t) k] = true; else p.params["knob"] = 0; }
    for (auto& b : r.blocks) for (auto& p : b.circuit.parts) if (p.kind == gcl::Kind::Pot) {
        const bool fresh = p.get("knob") < 1; if (fresh) for (int k = 1; k <= kKnobs; ++k) if (! used[(size_t) k]) { used[(size_t) k] = true; p.params["knob"] = k; break; }
        if (auto* q = knobFor(p); q && (fresh || push)) q->setValueNotifyingHost((float) p.get("pos")); }
}
void Processor::assignSlots(Rig& r) {
    std::array<bool, kMaxBlocks> used {}; for (auto& b : r.blocks) if (b.slot >= 0 && b.slot < kMaxBlocks && ! used[(size_t) b.slot]) used[(size_t) b.slot] = true; else b.slot = -1;
    for (auto& b : r.blocks) if (b.slot < 0) for (int k = 0; k < kMaxBlocks; ++k) if (! used[(size_t) k]) { used[(size_t) k] = true; b.slot = k; params.getParameter("block" + String(k + 1))->setValueNotifyingHost(1); break; }
}
juce::RangedAudioParameter* Processor::onParam(int b) const { return params.getParameter("block" + String(slotOf(b) + 1)); }
void Processor::moveItem(int from, int to) { auto o = model.chain(); if (from < 0 || from >= (int) o.size()) return; const int e = o[(size_t) from]; o.erase(o.begin() + from); o.insert(o.begin() + juce::jlimit(0, (int) o.size(), to), e); edit([&](Rig& r) { r.setChain(o); }); }
// A pedal-type circuit runs on 40 V or less; an amp's output stage is recognised by its speaker.
static bool isLow(const gcl::Circuit& c) { double v = 0; for (auto& p : c.parts) if (p.kind == gcl::Kind::Supply || p.kind == gcl::Kind::AcSource) v = std::max(v, std::abs(p.get("value"))); return v <= 40; }
static bool hasSpeaker(const gcl::Circuit& c) { for (auto& p : c.parts) if (p.kind == gcl::Kind::Speaker) return true; return false; }
int Processor::addCircuit(gcl::Circuit c, const std::string& category, const String& guide) {
    if (model.blocks.size() >= (size_t) kMaxBlocks) return -1;
    for (auto& p : c.parts) if (p.kind == gcl::Kind::Pot) p.params["knob"] = 0;
    const auto o = model.chain(); int firstAmp = -1, firstPower = -1, lastCircuit = -1, cabPos = 0; for (int i = 0; i < (int) o.size(); ++i) { if (o[(size_t) i] == kCabItem) cabPos = i; if (o[(size_t) i] >= 100) continue; auto& q = model.blocks[(size_t) o[(size_t) i]].circuit; lastCircuit = i; if (! isLow(q) && firstAmp < 0) firstAmp = i; if (hasSpeaker(q) && firstPower < 0) firstPower = i; }
    const bool time = category.find("delay") != std::string::npos || category.find("modulation") != std::string::npos; int at = lastCircuit + 1;
    if (category.rfind("Pedals", 0) == 0) at = ! time ? (firstAmp >= 0 ? firstAmp : lastCircuit + 1) : firstPower > firstAmp ? firstPower : firstAmp >= 0 && firstPower >= 0 ? cabPos + 1 : lastCircuit + 1;   // drives in front, time effects between preamp and power amp or after the cabinet
    else if (category == "Preamps" && firstPower >= 0) at = firstPower;
    const bool firstRealAmp = category.rfind("Pedals", 0) != 0 && firstAmp < 0 && ! model.cabOn && ! model.ir[0].on && ! model.ir[1].on;
    int id = -1; edit([&](Rig& r) { if (firstRealAmp) r.cabOn = true; /* an amp needs a speaker */ id = r.insert({ std::move(c), true, -1, guide, guide.isNotEmpty() }, at); }); return id;
}
void Processor::commit() { { const juce::ScopedLock l(lock); shared = model; ++sharedVersion; ++analysisWanted; } notify(); }
String Processor::circuitsText() const { auto r = model; for (auto& b : r.blocks) for (auto& p : b.circuit.parts) if (p.kind == gcl::Kind::Pot) p.params["pos"] = knobValue(p); for (auto& s : r.ir) s.wav.reset(); r.namFile.reset(); return r.toTree().toXmlString(juce::XmlElement::TextFormat().singleLine()); }
void Processor::restoreText(const String& t) { Rig r; if (! Rig::fromTree(ValueTree::fromXml(t), r)) return; for (int i = 0; i < 2; ++i) if (r.ir[i].name == model.ir[i].name) r.ir[i].wav = model.ir[i].wav; else { r.ir[i].name = model.ir[i].name; r.ir[i].wav = model.ir[i].wav; } r.namFile = model.namFile; r.namName = model.namName; model = std::move(r); assignSlots(model); assignKnobs(model, true); commit(); updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true)); }
void Processor::edit(const std::function<void(Rig&)>& f, bool undoable, const String& key) {
    const auto now = juce::Time::getMillisecondCounter();
    if (undoable && (key.isEmpty() || key != lastMerge || now - lastEditMs > 1200)) { undoStack.push_back(circuitsText()); if (undoStack.size() > 200) undoStack.erase(undoStack.begin()); redoStack.clear(); }
    lastMerge = key; lastEditMs = now; f(model); if (model.blocks.size() > (size_t) kMaxBlocks) model.blocks.resize(kMaxBlocks); assignSlots(model); assignKnobs(model, false); commit(); updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
}
bool Processor::undo() { if (undoStack.empty()) return false; redoStack.push_back(circuitsText()); auto t = undoStack.back(); undoStack.pop_back(); lastMerge.clear(); restoreText(t); return true; }
bool Processor::redo() { if (redoStack.empty()) return false; undoStack.push_back(circuitsText()); auto t = redoStack.back(); redoStack.pop_back(); lastMerge.clear(); restoreText(t); return true; }
void Processor::loadCircuit(int b, gcl::Circuit c) {
    for (auto& p : c.parts) if (p.kind == gcl::Kind::Pot) p.params["knob"] = 0;
    edit([&](Rig& r) { if (b >= (int) r.blocks.size()) { if (r.blocks.size() < (size_t) kMaxBlocks) r.blocks.push_back({ std::move(c), true, -1 }); } else { r.blocks[(size_t) b].circuit = std::move(c); r.blocks[(size_t) b].guide.clear(); r.blocks[(size_t) b].pending = false; } });
}
void Processor::setKnob(int b, int uid, double pos) {
    if (b < 0 || b >= (int) model.blocks.size()) return;
    auto* c = model.blocks[(size_t) b].circuit.find(uid); if (! c) return;
    if (auto* p = knobFor(*c)) p->setValueNotifyingHost((float) juce::jlimit(0.0, 1.0, pos)); else edit([&](Rig& r) { r.blocks[(size_t) b].circuit.find(uid)->params["pos"] = pos; }, true, "pos" + String(uid));
    notify();
}
void Processor::applyRig(Rig n, const std::vector<bool>& on, float gate) {
    edit([&](Rig& r) { for (int i = 0; i < 2; ++i) if (n.ir[i].wav.isEmpty()) { n.ir[i] = r.ir[i]; n.ir[i].on = false; } if (n.namFile.isEmpty()) { n.namFile = r.namFile; n.namName = r.namName; n.namIn = r.namIn; n.namOut = r.namOut; n.namOn = false; }
        for (auto& b : n.blocks) { b.slot = -1; for (auto& p : b.circuit.parts) if (p.kind == gcl::Kind::Pot) p.params["knob"] = 0; } r = std::move(n); });
    for (size_t i = 0; i < on.size() && i < model.blocks.size(); ++i) if (! on[i]) onParam((int) i)->setValueNotifyingHost(0);
    auto* g = params.getParameter("gate"); g->setValueNotifyingHost(g->convertTo0to1(gate));
}
void Processor::newRig() { edit([](Rig& r) { Rig n; n.cab.mic[1].on = n.cab.mic[2].on = false; n.cab.mic[1].model = 3; n.cab.mic[1].distanceCm = 12; n.cab.mic[2].model = 5; n.cab.mic[2].distanceCm = 60; n.cabOn = false; for (int i = 0; i < 2; ++i) { n.ir[i] = r.ir[i]; n.ir[i].on = false; } n.namFile = r.namFile; n.namName = r.namName; r = std::move(n); }); auto* g = params.getParameter("gate"); g->setValueNotifyingHost(g->convertTo0to1(-100)); }
bool Processor::continueLast() { const auto t = ValueTree::readFromData(lastSession.getData(), lastSession.getSize()); if (! loadState(t)) return false; lastSession.reset(); return true; }
static std::unique_ptr<nam::DSP> parseNam(const juce::MemoryBlock& m) {
    auto j = nlohmann::json::parse(std::string((const char*) m.getData(), m.getSize())); nam::DspLoadOptions o; o.prewarm = false; return nam::get_dsp(j, o);
}
// Circuit --check-captures <files>: loads captures in the finished app and reports, then quits. The linker may drop a capture
// format from the app while the tests, which are linked differently, still have it. Only the shipped program can tell.
static void checkCaptures(Processor& p) {
    if (juce::JUCEApplicationBase::getInstance() == nullptr) return; const auto args = juce::JUCEApplicationBase::getCommandLineParameterArray(); if (args.isEmpty() || args[0] != "--check-captures") return; int bad = 0;
    for (const char* n : { "WaveNet", "LSTM", "ConvNet", "Linear", "Sequential", "SlimmableContainer" }) { const bool ok = nam::ConfigParserRegistry::instance().has(n); bad += ! ok; std::printf("%s format %s\n", ok ? "ok     " : "MISSING", n); }
    for (int i = 1; i < args.size(); ++i) { const juce::File f(juce::File::getCurrentWorkingDirectory().getChildFile(args[i])); const auto e = p.loadNam(f); bad += e.isNotEmpty(); std::printf("%s %s %s\n", e.isEmpty() ? "ok     " : "FAILED ", f.getFileName().toRawUTF8(), e.toRawUTF8()); }
    std::fflush(stdout); std::_Exit(bad != 0);
}
String Processor::loadNam(const juce::File& f) {
    juce::MemoryBlock m; if (! f.loadFileAsData(m) || m.getSize() == 0) return "That file could not be read."; if (m.getSize() > 64 * 1024 * 1024) return "That file is too large to be a NAM capture.";
    try { auto d = parseNam(m); if (! d) return "That is not a NAM capture this version can play."; if (d->NumInputChannels() != 1 || d->NumOutputChannels() != 1) return "Only mono NAM captures are supported."; } catch (const std::exception& e) { return "That NAM file could not be loaded: " + String(e.what()); }
    edit([&](Rig& r) { r.namFile = m; r.namName = f.getFileNameWithoutExtension(); r.namOn = true; }); return {};
}
static bool readWav(const juce::MemoryBlock& m, juce::AudioBuffer<float>& b, double& rate) {
    juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatReader> r(w.createReaderFor(new juce::MemoryInputStream(m, false), true)); if (! r || r->lengthInSamples < 8 || r->numChannels < 1) return false;
    const int n = (int) std::min<juce::int64>(r->lengthInSamples, (juce::int64) (r->sampleRate * 3)); b.setSize((int) std::min(2u, r->numChannels), n); rate = r->sampleRate; return r->read(&b, 0, n, 0, true, true) && b.getMagnitude(0, n) > 1e-6f;
}
String Processor::loadIr(int i, const juce::File& f) {
    juce::MemoryBlock m; if (f.getSize() > 64 * 1024 * 1024) return "That file is too long to be an impulse response."; if (! f.loadFileAsData(m)) return "That file could not be read."; juce::AudioBuffer<float> b; double r; if (! readWav(m, b, r)) return "That is not a usable WAV impulse response.";
    edit([&](Rig& g) { auto& s = g.ir[i]; s.wav = m; s.name = f.getFileNameWithoutExtension(); s.on = true; }); return {};
}
ValueTree Processor::saveState() {
    ValueTree t("GuitarCircuitLab"); t.setProperty("app", GCL_VERSION, nullptr); t.setProperty("lite", liteGraphics, nullptr); t.setProperty("w", uiW, nullptr); t.setProperty("h", uiH, nullptr);
    Rig r; { const juce::ScopedLock l(lock); r = shared; } for (auto& b : r.blocks) for (auto& p : b.circuit.parts) if (p.kind == gcl::Kind::Pot) p.params["pos"] = knobValue(p);
    t.appendChild(r.toTree(), nullptr); t.appendChild(params.copyState(), nullptr); return t;
}
bool Processor::loadState(const ValueTree& t) {
    if (! t.hasType("GuitarCircuitLab")) return false; Rig r; if (! Rig::fromTree(t.getChildWithName("Rig"), r)) return false;
    liteGraphics = t["lite"]; uiW = juce::jlimit(1000, 4000, (int) t.getProperty("w", 1280)); uiH = juce::jlimit(640, 3000, (int) t.getProperty("h", 820));
    if (auto p = t.getChildWithName("Params"); p.isValid()) params.replaceState(p);
    model = std::move(r); assignKnobs(model, true); undoStack.clear(); redoStack.clear(); commit(); return true;
}
void Processor::getStateInformation(juce::MemoryBlock& m) { if (! lastSession.isEmpty() && model.blocks.empty()) { m = lastSession; return; }      // closed again without touching anything: the previous session is still the last one
    juce::MemoryOutputStream o(m, false); saveState().writeToStream(o); }
void Processor::setStateInformation(const void* d, int n) {
    if ((wrapperType == wrapperType_Standalone || pretendStandalone) && ! opened) { const auto t = ValueTree::readFromData(d, (size_t) n); if (t.hasType("GuitarCircuitLab")) { liteGraphics = t["lite"]; uiW = juce::jlimit(1000, 4000, (int) t.getProperty("w", 1280)); uiH = juce::jlimit(640, 3000, (int) t.getProperty("h", 820)); bool any = false; for (auto c : t.getChildWithName("Rig")) any |= c.hasType("Block"); if (any) lastSession.replaceAll(d, (size_t) n); } return; }
    loadState(ValueTree::readFromData(d, (size_t) n)); }

// ---------------------------------------------------------------- builder thread
void Processor::run() { while (! threadShouldExit()) { rebuild(); if (analysisDone != analysisWanted) analyse(); wait(8); } }
void Processor::waitForBuilds() { rebuild(); }
void Processor::rebuild() {
    const juce::ScopedLock bl(buildLock); const double host = hostRate; if (host <= 0) return;
    Rig r; bool fresh; { const juce::ScopedLock l(lock); fresh = seenVersion != sharedVersion; if (fresh) seenVersion = sharedVersion; r.blocks = shared.blocks; if (fresh) { r = shared; } }
    const int os = juce::jlimit(0, 3, (int) pOs->load()); const double rate = host * (1 << os);
    std::array<Block*, kMaxBlocks> home {}; for (auto& b : r.blocks) if (b.slot >= 0 && b.slot < kMaxBlocks) home[(size_t) b.slot] = &b;
    auto listed = [](juce::uint64 o, int e) { for (int k = 0; k < 16; ++k) if (((o >> (4 * k)) & 15) == (juce::uint64) e) return true; return false; };
    for (int i = 0; i < kMaxBlocks; ++i) {
        auto& b = built[(size_t) i]; live[(size_t) i].collect();
        if (! home[(size_t) i]) { if (! listed(orderUsed, i)) active[(size_t) i] = false; b = {}; continue; }      // a removed circuit plays on until the audio thread has let go of it
        if (home[(size_t) i]->pending) { BlockStatus s; s.nets = gcl::findNets(home[(size_t) i]->circuit); active[(size_t) i] = false; b = {}; const juce::ScopedLock l(lock); stat[(size_t) i] = std::move(s); continue; }
        auto& c = home[(size_t) i]->circuit; std::vector<double> k; for (auto& p : c.parts) if (p.kind == gcl::Kind::Pot) { p.params["pos"] = knobValue(p); k.push_back(p.params["pos"]); }
        if (! fresh && b.rate == rate && b.knobs == k) continue;
        auto bare = c; for (auto& p : bare.parts) { p.params["pos"] = p.kind == gcl::Kind::Pot ? 0 : p.get("pos"); p.x = p.y = p.rot = 0; p.name.clear(); } const auto text = bare.save();
        const bool same = b.text == text && b.rate == rate; if (same && b.knobs == k) continue;
        building = true; std::string err; auto e = gcl::Engine::build(c, rate, err);
        BlockStatus s; s.error = String::fromUTF8(err.c_str()); s.nets = gcl::findNets(c);
        if (e) { for (auto& w : e->netlist().warnings) s.warnings.add(String::fromUTF8(w.c_str())); s.bias = e->readings(c); s.ports = e->numPorts(); refVolts[(size_t) i] = (float) e->fullScale(); lowVolt[(size_t) i] = isLow(c); speakerLevel[(size_t) i] = hasSpeaker(c); live[(size_t) i].submit(std::move(e), same); active[(size_t) i] = true; ++buildCount; }
        // On an error the last working circuit keeps playing and the editor explains what is wrong.
        { const juce::ScopedLock l(lock); stat[(size_t) i] = std::move(s); ++analysisWanted; } b = { text, k, rate }; building = false;
    }
    bool relay = wantOs.exchange(os) != os;
    if (fresh) { refreshImpulses(r, host); juce::uint64 o = ~0ull; int k = 0, runs = 0; bool in = false;      // published last: every circuit in it is ready
        for (int e : r.chain()) { if (e == kNamItem && r.namFile.isEmpty()) continue; const bool circ = e < 100; if (circ && ! in) ++runs; in = circ; const juce::uint64 v = circ ? (juce::uint64) r.blocks[(size_t) e].slot : e == kNamItem ? 10u : 11u; o = (o & ~(15ull << (4 * k))) | (v << (4 * k)); ++k; }
        order = o; relay |= segments.exchange(runs) != runs; }
    if (relay) triggerAsyncUpdate();
}
void Processor::refreshImpulses(const Rig& r, double rate) {
    auto db = [](float x) { return juce::Decibels::decibelsToGain(x); };
    trimG = db(r.trim); cone = r.coneDrive; speakerIdx = r.cab.speaker; cabOn = r.cabOn;
    { Rig k; k.cab = r.cab; const auto key = (k.toTree().getChildWithName("Cabinet").toXmlString() + String(rate)).toStdString();
      if (key != cabKey) { cabKey = key; auto ir = gcl::makeCabinetIr(r.cab, rate); juce::AudioBuffer<float> b(2, (int) ir.l.size()); b.copyFrom(0, 0, ir.l.data(), b.getNumSamples()); b.copyFrom(1, 0, ir.r.data(), b.getNumSamples()); cabConv.loadImpulseResponse(std::move(b), rate, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no); } }
    for (int i = 0; i < 2; ++i) { auto& s = r.ir[i]; const float a = (s.pan + 1) * juce::MathConstants<float>::pi / 4, g = db(s.level) * (s.invert ? -1.f : 1.f) * 1.41421f; irL[i] = g * std::cos(a); irR[i] = g * std::sin(a); irDelay[i] = s.delayMs; irLo[i] = s.lowCut; irHi[i] = s.highCut;
        const auto key = s.name.toStdString() + std::to_string(s.wav.getSize()) + (s.wav.isEmpty() ? "" : std::to_string(std::hash<std::string_view>{}({ (const char*) s.wav.getData(), s.wav.getSize() })));
        if (key != irKey[i]) { irKey[i] = key; juce::AudioBuffer<float> b; double fr; if (readWav(s.wav, b, fr)) { if (b.getNumChannels() == 1) { b.setSize(2, b.getNumSamples(), true); b.copyFrom(1, 0, b, 0, 0, b.getNumSamples()); }
                // Match the designed cabinet: unity average level between 100 Hz and 5 kHz.
                double e = 0, w = 0; for (double f = 100; f < 5000; f *= 1.03) { double re = 0, im = 0; const int n = std::min(b.getNumSamples(), 8192); for (int k = 0; k < n; ++k) { const double p = juce::MathConstants<double>::twoPi * f * k / fr; re += b.getSample(0, k) * std::cos(p); im += b.getSample(0, k) * std::sin(p); } e += re * re + im * im; ++w; }
                b.applyGain((float) ((fr / rate) / std::sqrt(e / w + 1e-12))); irConv[i].loadImpulseResponse(std::move(b), fr, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no); } }
        irOn[i] = s.on && ! s.wav.isEmpty(); }
    namInG = db(r.namIn); namOutG = db(r.namOut);
    { auto* s = namRetired.exchange(nullptr); while (s) { auto* n = s->next; delete s; s = n; } }
    if (! r.namFile.isEmpty() && (! namBuiltValid || namBuilt != r.namFile || namBuiltRate != rate)) { try {
            auto n = std::make_unique<NamSlot>(); n->dsp = parseNam(r.namFile); double want = n->dsp->GetExpectedSampleRate(); if (want <= 0) want = 48000; const int mb = 512; n->resample = std::abs(want - rate) > 1; n->in.resize(mb + 16); n->out.resize(mb + 16);
            if (n->resample) { n->res.prepare(rate, want, mb); n->dsp->Reset(want, (int) std::ceil(mb * want / rate) + 64); } else n->dsp->Reset(rate, mb);
            n->dsp->prewarm(); if (n->dsp->HasLoudness()) n->gain = std::pow(10., (-18 - n->dsp->GetLoudness()) / 20); namLatencyBuilt = n->resample ? n->res.latency() : 0; delete namPending.exchange(n.release()); triggerAsyncUpdate(); namBuilt = r.namFile; namBuiltRate = rate; namBuiltValid = true;
        } catch (const std::exception&) { namBuiltValid = false; } }
    namLatency = namBuiltValid ? namLatencyBuilt : 0;
    namOn = r.namOn && namBuiltValid && ! r.namFile.isEmpty();
}
Processor::BlockStatus Processor::status(int b) const { const juce::ScopedLock l(lock); return stat[(size_t) slotOf(b)]; }
std::shared_ptr<const Processor::Analysis> Processor::analysis() const { const juce::ScopedLock l(lock); return latest; }
void Processor::requestAnalysis(int b, double hz, double v) { { const juce::ScopedLock l(lock); wantBlock = b; wantHz = hz; wantVolts = v; } ++analysisWanted; notify(); }
void Processor::analyse() {
    const int goal = analysisWanted; gcl::Circuit c; auto a = std::make_shared<Analysis>(); double hz, v;
    { const juce::ScopedLock l(lock); a->block = wantBlock; hz = wantHz; v = wantVolts; if (wantBlock < 0 || wantBlock >= (int) shared.blocks.size()) { analysisDone = goal; return; } c = shared.blocks[(size_t) wantBlock].circuit; }
    for (auto& p : c.parts) if (p.kind == gcl::Kind::Pot) p.params["pos"] = knobValue(p);
    std::string err; auto e = gcl::Engine::build(c, 96000, err); if (e) {
        for (int i = 0; i <= 160; ++i) { const double f = 20 * std::pow(1000., i / 160.); auto h = e->transfer(f); a->hz.push_back((float) f); a->db.push_back((float) (20 * std::log10(std::abs(h) + 1e-9))); a->phase.push_back((float) (std::arg(h) * 180 / juce::MathConstants<double>::pi)); }
        a->zin = std::abs(e->inputImpedance(1000)); a->zout = std::abs(e->outputImpedance(1000)); if (threadShouldExit()) return; a->harm = gcl::analyseHarmonics(*e, hz, v, 12); }
    a->stamp = juce::Time::getMillisecondCounter(); { const juce::ScopedLock l(lock); latest = a; } analysisDone = goal;
}
long Processor::unsolved() const { long n = 0; for (auto& l : live) n += l.failures; return n; }

// ---------------------------------------------------------------- audio thread
bool Processor::isBusesLayoutSupported(const BusesLayout& l) const { auto i = l.getMainInputChannelSet(), o = l.getMainOutputChannelSet(); return (i == juce::AudioChannelSet::mono() || i == juce::AudioChannelSet::stereo()) && (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()); }
void Processor::prepareToPlay(double sr, int) {
    const juce::ScopedLock bl(buildLock); hostRate = sr; const int mb = 512;
    for (auto& run : over) for (int i = 0; i < 4; ++i) run[(size_t) i].prepare(i, mb);
    mono.assign(mb, 0); dry.setSize(2, mb); wet.setSize(2, mb); sum.setSize(2, mb); juce::dsp::ProcessSpec s { sr, (juce::uint32) mb, 2 }, m1 { sr, (juce::uint32) mb, 1 };
    for (int i = 0; i < 2; ++i) { tone->delay[i].prepare(s); tone->delay[i].setMaximumDelayInSamples((int) (sr * .02) + 4); tone->loNow[i] = 0; for (int c = 0; c < 2; ++c) { tone->lo[i][c].coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass(sr, 20.f); tone->hi[i][c].coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass(sr, (float) std::min(20000., sr * .45)); tone->lo[i][c].prepare(m1); tone->hi[i][c].prepare(m1); } }
    speakerNow = -1; cabKey.clear(); irKey[0].clear(); irKey[1].clear(); namBuiltValid = false; seenVersion = -1; osNow = -1;
    rebuild();                                               // so the first block already plays the right circuit
    cabConv.prepare(s); for (auto& c : irConv) c.prepare(s); // after loading: JUCE then installs the responses here instead of later on its own thread
    orderUsed = order.load(); chainGain = 1; preGain.fill(1); endGain.fill(0); reportLatency();
}
void Processor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) {
    juce::ScopedNoDenormals nd; const auto t0 = juce::Time::getHighResolutionTicks(); const int n = b.getNumSamples(); if (n == 0) return;
    if (hostRate <= 0) { b.clear(); return; }
    if (getTotalNumInputChannels() > 1) { b.addFrom(0, 0, b, 1, 0, n); b.applyGain(0, 0, n, .5f); }
    if (isNonRealtime()) { bool stale = false; for (auto& a : built) stale |= a.rate != 0; if (stale) rebuild(); }      // offline render: automation is exact, never late
    for (int i = 0; i < n; i += 512) processChunk(b, i, std::min(512, n - i));
    const double el = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0) * getSampleRate() / n; cpu = cpu + .05f * ((float) el - cpu);
}
// Speaker, microphones and impulse responses: mono in, stereo out in `sum`.
void Processor::cabinetStage(int n, double sr) {
    if (speakerNow != speakerIdx) { speakerNow = speakerIdx; driver.prepare(sr, gcl::speakers()[(size_t) speakerNow], 1); }
    driver.drive = .2 + 2 * cone; const bool anyCab = cabOn || irOn[0] || irOn[1]; std::array<float, 512> through;
    for (int i = 0; i < n; ++i) { cabMix += juce::jlimit(-.001f, .001f, (anyCab ? 1.f : 0.f) - cabMix); const double y = driver.tick(mono[(size_t) i]); const float s = (float) (mono[(size_t) i] + (y - mono[(size_t) i]) * cabMix); through[(size_t) i] = s * (1 - cabMix); dry.setSample(0, i, s); dry.setSample(1, i, s); }
    sum.clear(0, n); auto conv = [&](juce::dsp::Convolution& c) { for (int k = 0; k < 2; ++k) wet.copyFrom(k, 0, dry, k, 0, n); juce::dsp::AudioBlock<float> bl(wet); auto sub = bl.getSubBlock(0, (size_t) n); c.process(juce::dsp::ProcessContextReplacing<float>(sub)); };
    const float cabTo = cabOn ? 1.f : 0.f; { auto& g = mixOnCab; if (cabTo > 0 || g > 0) { conv(cabConv); for (int i = 0; i < n; ++i) { g += juce::jlimit(-.001f, .001f, cabTo - g); for (int k = 0; k < 2; ++k) sum.addSample(k, i, wet.getSample(k, i) * g); } } }
    for (int s = 0; s < 2; ++s) { const float to = irOn[s] ? 1.f : 0.f; if (to == 0 && irMix[s] == 0) continue; conv(irConv[s]); auto& t = *tone;
        if (t.loNow[s] != irLo[s] || t.hiNow[s] != irHi[s]) { t.loNow[s] = irLo[s]; t.hiNow[s] = irHi[s]; const auto lo = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(sr, std::max(10.f, t.loNow[s])); const auto hi = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass(sr, (float) std::min((double) t.hiNow[s], sr * .45)); for (int c = 0; c < 2; ++c) { *t.lo[s][c].coefficients = lo; *t.hi[s][c].coefficients = hi; } }
        for (int i = 0; i < n; ++i) { irMix[s] += juce::jlimit(-.001f, .001f, to - irMix[s]); t.dNow[s] += .001f * (irDelay[s] * (float) sr * .001f - t.dNow[s]); t.gL[s] += .002f * (irL[s] - t.gL[s]); t.gR[s] += .002f * (irR[s] - t.gR[s]); for (int c = 0; c < 2; ++c) { t.delay[s].pushSample(c, t.hi[s][c].processSample(t.lo[s][c].processSample(wet.getSample(c, i)))); const float v = t.delay[s].popSample(c, t.dNow[s]); sum.addSample(c, i, v * irMix[s] * (c ? t.gR[s] : t.gL[s])); } } }
    for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) sum.addSample(c, i, through[(size_t) i]);
}
void Processor::processChunk(juce::AudioBuffer<float>& b, int at, int n) {
    // A new oversampling rate is adopted only once every circuit has been rebuilt for it.
    if (const int w = wantOs; w != osNow) osNow = w;
    auto* in = b.getReadPointer(0, at); double pk = 0; { const auto w = tunePos.load(std::memory_order_relaxed); for (int i = 0; i < n; ++i) tuneIn[(size_t) ((w + i) & (kTune - 1))].store(std::isfinite(in[i]) ? in[i] : 0.f, std::memory_order_relaxed); tunePos.store(w + n, std::memory_order_release); } int sp = scopePos.load(std::memory_order_relaxed);
    const double ti = juce::Decibels::decibelsToGain(pIn->load()), th = pGate->load(), sr = getSampleRate(), rel = std::exp(-1 / (sr * .12)), att = 1 - std::exp(-1 / (sr * .002)), dec = 1 - std::exp(-1 / (sr * .05)), thr = juce::Decibels::decibelsToGain(th, -100.);
    for (int i = 0; i < n; ++i) { double x = std::isfinite(in[i]) ? in[i] : 0; pk = std::max(pk, std::abs(x)); gIn += .002 * (ti - gIn); if (th > -99.5) { gateEnv = std::max(std::abs(x), gateEnv * rel); const double w = gateEnv > thr ? 1 : std::pow(gateEnv / thr, 3); gateGain += (w > gateGain ? att : dec) * (w - gateGain); } else gateGain = 1; mono[(size_t) i] = x * gIn * gateGain; scopeIn[(size_t) ((sp + i) & (kScope - 1))].store((float) mono[(size_t) i], std::memory_order_relaxed); }
    if (auto* p = namPending.exchange(nullptr)) { if (namCur) { namCur->next = namRetired.load(); while (! namRetired.compare_exchange_weak(namCur->next, namCur)) {} } namCur = p; }
    const juce::uint64 now = orderUsed.load(std::memory_order_relaxed); auto item = [now](int k) { return k < 16 ? (int) ((now >> (4 * k)) & 15) : 15; };
    double work[4096]; bool stereo = false; int run = 0; const double glide = 1 - std::exp(-1 / (sr * .004));
    for (int k = 0; item(k) != 15;) {
        if (stereo) { for (int i = 0; i < n; ++i) mono[(size_t) i] = .5 * (sum.getSample(0, i) + sum.getSample(1, i)); stereo = false; }      // circuits and captures are mono devices
        if (item(k) == 10) {        // neural capture: a recorded black box, deliberately separate from the editable circuits
            if (namCur && (namOn || namMix > 0)) { const float to = namOn ? 1.f : 0.f; for (int i = 0; i < n; ++i) work[i] = mono[(size_t) i] * namInG; namCur->process(work, n); for (int i = 0; i < n; ++i) { namMix += juce::jlimit(-.002f, .002f, to - namMix); mono[(size_t) i] += (work[i] * namOutG - mono[(size_t) i]) * namMix; } }
            ++k; continue; }
        if (item(k) == 11) { cabinetStage(n, sr); stereo = true; ++k; continue; }
        // A run of circuits, in volts, at the oversampled rate.
        auto& os = over[(size_t) std::min(run, 2)][(size_t) osNow]; const int m = os.up(mono.data(), n); double* x = os.data(); const double rate = sr * os.factor(), gl = glide / os.factor(); const float step = (float) (1 / (rate * .02));
        int prev = -1; bool inLoop = false; double loopRef = 1;
        for (; item(k) < 10; ++k) { const auto kk = (size_t) item(k); if (! active[kk]) { mixOn[kk] = 0; continue; } const float to = blockOn[kk]->load() > .5f ? 1.f : 0.f; float mx = mixOn[kk]; if (to == 0 && mx == 0) continue;
            // Level matching, as an effects loop does it: a pedal after an amp stage gets a padded send, and the next
            // amp stage gets the level back. After a speaker output the pad is a load box, with nothing to give back.
            double g = 1; if (to > 0) { const bool low = lowVolt[kk]; const double pr = prev >= 0 ? std::max(1e-3, (double) refVolts[(size_t) prev].load()) : 1;
                if (low) { if (prev >= 0 && ! lowVolt[(size_t) prev] && ! inLoop) { g = 1 / pr; inLoop = true; loopRef = speakerLevel[(size_t) prev] ? 1 : pr; } }
                else if (inLoop) { g = loopRef; inLoop = false; } else if (prev >= 0 && speakerLevel[(size_t) prev]) g = 1 / pr;
                prev = (int) kk; }
            auto& pg = preGain[kk]; if (mx == 0) pg = g; const bool fading = mx != to; if (fading) std::copy(x, x + m, work); if (pg != g || g != 1) for (int i = 0; i < m; ++i) { pg += gl * (g - pg); x[i] *= pg; } if (std::abs(pg - g) < 1e-9 * g) pg = g;
            live[kk].process(x, m, rate); if (fading) for (int i = 0; i < m; ++i) { mx = to > mx ? std::min(to, mx + step) : std::max(to, mx - step); x[i] = work[i] + (x[i] - work[i]) * mx; } mixOn[kk] = mx; live[kk].probe(volts[kk].data(), kMaxNets); }
        os.down(mono.data(), n); const double want = inLoop || prev < 0 ? 1 : 1 / std::max(1e-3, (double) refVolts[(size_t) prev].load()); auto& eg = endGain[(size_t) std::min(run, 2)]; if (eg == 0) eg = want;
        for (int i = 0; i < n; ++i) { eg += glide * (want - eg); mono[(size_t) i] *= eg; } ++run;
    }
    if (! stereo) { for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) sum.setSample(c, i, (float) mono[(size_t) i]); }
    // A new playing order is adopted behind a few milliseconds of fade; every circuit keeps its state.
    const double fadeTo = order.load(std::memory_order_acquire) == now ? 1 : 0, fadeStep = 1 / (sr * .006);
    const double to = tunerMute ? 0 : juce::Decibels::decibelsToGain(pOut->load()) * trimG; float opk = 0; const int outs = getTotalNumOutputChannels();
    for (int i = 0; i < n; ++i) { gOut += .002 * (to - gOut); chainGain = fadeTo > chainGain ? std::min(fadeTo, chainGain + fadeStep) : std::max(fadeTo, chainGain - fadeStep); const float og = (float) (gOut * chainGain); float l = sum.getSample(0, i) * og, r = sum.getSample(1, i) * og; if (! std::isfinite(l)) l = 0; if (! std::isfinite(r)) r = 0; l = juce::jlimit(-4.f, 4.f, l); r = juce::jlimit(-4.f, 4.f, r); if (outs > 1) { b.setSample(0, at + i, l); b.setSample(1, at + i, r); } else b.setSample(0, at + i, .5f * (l + r)); opk = std::max({ opk, std::abs(l), std::abs(r) }); scopeOut[(size_t) ((sp + i) & (kScope - 1))].store(.5f * (l + r), std::memory_order_relaxed); }
    if (fadeTo == 0 && chainGain == 0) { orderUsed = order.load(); endGain.fill(0); }
    scopePos.store((sp + n) & (kScope - 1), std::memory_order_release); inPeak = std::max((float) pk, inPeak * .93f); outPeak = std::max(opk, outPeak * .93f);
}
juce::AudioProcessorEditor* Processor::createEditor() { opened = true; return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
