#pragma once
#include "Look.h"
#include "Processor.h"
#include "Schematic.h"

struct Palette : juce::Component, juce::ListBoxModel {
    Palette(); std::function<void(gcl::Kind, std::string)> onPick; std::function<void(const juce::MouseEvent&, bool released)> onDrag;      // onDrag: a part is being carried out of the list
    void setMode(bool easy, const gcl::Component* next); void release();      // next: the part a guided build is waiting for
    int getNumRows() override { return (int) shown.size(); } void paintListBoxItem(int, juce::Graphics&, int, int, bool) override; void resized() override; void paint(juce::Graphics&) override; void returnKeyPressed(int) override; juce::String getTooltipForRow(int) override;
    void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override; void mouseMove(const juce::MouseEvent&) override; void mouseExit(const juce::MouseEvent&) override;
    struct Item { juce::String text; gcl::Kind kind; std::string model; int type; juce::String hint = {}; }; enum { part, head, more };
    std::vector<Item> all, basic, shown; std::set<juce::String> closed; juce::TextEditor find; juce::ListBox list { {}, this }; void filter(); void pick(int); int rowAt(const juce::MouseEvent&); bool isHeld(const Item&) const;
    bool easy = false, full = false, dragging = false; int hot = -1, down = -1; Item held { {}, gcl::Kind::Count, {}, head }, next { {}, gcl::Kind::Count, {}, head };
};
struct Coach : juce::Component, juce::Timer {        // Easy mode: what this is, what it does, where it goes
    explicit Coach(SchematicView&); void sync(); void paint(juce::Graphics&) override; void resized() override; void timerCallback() override { if (isShowing()) sync(); }
    SchematicView& view; juce::TextButton back { "Back" }, next { "Next" }, place { "Place it for me" }, stop { "Stop building" }, build { "Build a circuit step by step" }; std::function<void()> onBuild; juce::String key, over, title, body, tip, foot; juce::Colour accent; float progress = -1;
};
struct Inspector : juce::Component, juce::Timer {
    Inspector(Processor&, SchematicView&); void sync(); void paint(juce::Graphics&) override; void resized() override; void timerCallback() override; std::function<void()> onEdit;
    struct Row { std::unique_ptr<juce::Label> label; std::unique_ptr<juce::TextEditor> edit; gcl::ParamDef def; };
    Processor& proc; SchematicView& view; juce::TextEditor name; juce::ComboBox model; std::vector<Row> rows; juce::TextButton rot { "Rotate" }, dup { "Duplicate" }, del { "Delete" }; juce::String key; void commitRow(size_t);
};
struct Knobs : juce::Component, juce::Timer {
    explicit Knobs(Processor&); void setBlock(int); void sync(); void resized() override; void paint(juce::Graphics&) override; void timerCallback() override;
    struct K { std::unique_ptr<juce::Slider> s; std::unique_ptr<juce::Label> l; std::unique_ptr<juce::ToggleButton> t; int uid; }; Processor& proc; int blk = 0; std::vector<K> ks; juce::String key; juce::Viewport vp; juce::Component inner;
};
struct Analyser : juce::Component, juce::Timer {
    explicit Analyser(Processor&); void setBlock(int); void paint(juce::Graphics&) override; void resized() override; void timerCallback() override; void ask();
    Processor& proc; int blk = 0, tab = 0; juce::OwnedArray<juce::TextButton> tabs; juce::Slider hz, volts; juce::Label hzL, vL; juce::dsp::FFT fft { 13 }; std::vector<float> spec; juce::uint32 stamp = 0;
};
struct CabPage : juce::Component, juce::Timer {
    explicit CabPage(Processor&); void sync(); void paint(juce::Graphics&) override; void resized() override; void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void timerCallback() override;
    void change(const std::function<void(Rig&)>&, const juce::String& key = {});
    struct Field { juce::Slider s; juce::Label l; }; Processor& proc; juce::ToggleButton on { "Designed cabinet" }, align { "Phase-align mics" }; juce::ComboBox speaker, box; std::array<Field, 4> cabF;
    struct Mic { juce::ToggleButton on, inv { "Invert" }; juce::ComboBox model, driver; std::array<Field, 6> f; }; std::array<Mic, 3> mic; int drag = -1;
    struct Ir { juce::ToggleButton on, inv { "Invert" }; juce::TextButton load { "Load WAV" }; juce::Label name; std::array<Field, 5> f; }; std::array<Ir, 2> ir; std::unique_ptr<juce::FileChooser> chooser; juce::String message; bool syncing = false; juce::Rectangle<int> picture; juce::Rectangle<float> boxArea(int& cols, int& rows) const; juce::Path curve; juce::String curveKey;
};
struct NamPage : juce::Component {
    explicit NamPage(Processor&); void sync(); void paint(juce::Graphics&) override; void resized() override; void scan(); Processor& proc; juce::ToggleButton on { "Play this capture in the signal chain" }; juce::TextButton load { "Load .nam file" }, folder { "Choose library folder" }; juce::Label name; juce::Slider in, out; juce::Label inL, outL; juce::ListBox list; juce::String message; std::unique_ptr<juce::FileChooser> chooser; juce::Array<juce::File> files;
    struct Model : juce::ListBoxModel { NamPage& p; explicit Model(NamPage& q) : p(q) {} int getNumRows() override { return p.files.size(); } void paintListBoxItem(int, juce::Graphics&, int, int, bool) override; void listBoxItemDoubleClicked(int, const juce::MouseEvent&) override; } listModel { *this }; void open(const juce::File&);
};
juce::PropertiesFile& settings();
