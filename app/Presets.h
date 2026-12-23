#pragma once
#include "Look.h"
#include "Processor.h"
struct Preset { juce::String category, name, about; std::string chain; int speaker, box, mic; double off, dist; int mic2; float gate, trim; bool cab; };
const std::vector<Preset>& presets();                                 // factory presets and templates; templates come first
bool makeRig(const Preset&, Rig&, juce::String* problem = nullptr);
juce::File userPresetFolder(); bool applyPresetFile(Processor&, const juce::File&); bool applyPreset(Processor&, const Preset&);

class StartPage : public juce::Component {                             // the fresh page the app opens on
public:
    explicit StartPage(Processor&); void paint(juce::Graphics&) override; void resized() override; void visibilityChanged() override { sync(); } void sync(); juce::TextButton templates { "Start from a template" }, factory { "Browse factory presets" }, blank { "Draw my own circuit" }, guided { "Build one step by step" }, open { "Open a file" }, last { "Continue where I left off" }, manual { "Read the manual" };
private: Processor& proc; juce::Rectangle<int> page() const;
};
class Browser : public juce::Component {
public:
    explicit Browser(Processor&); void paint(juce::Graphics&) override; void resized() override; void openAt(const juce::String& category); void refresh(); bool keyPressed(const juce::KeyPress&) override; std::function<void(const juce::String& message)> onLoaded; std::function<void()> onClose; void load(int row); int rows() const { return (int) list.size(); } juce::String nameOf(int i) const { return list[(size_t) i].name; }
private:
    struct Entry { juce::String name, about; const Preset* p = nullptr; juce::File f; }; std::vector<Entry> list; juce::StringArray cats; juce::String cat, current;
    struct Cats : juce::ListBoxModel { Browser& b; explicit Cats(Browser& x) : b(x) {} int getNumRows() override { return b.cats.size(); } void paintListBoxItem(int, juce::Graphics&, int, int, bool) override; void selectedRowsChanged(int r) override { if (r >= 0 && b.cats[r] != b.cat) { b.cat = b.cats[r]; b.refresh(); } } } catModel { *this };
    struct Items : juce::ListBoxModel { Browser& b; explicit Items(Browser& x) : b(x) {} int getNumRows() override { return b.rows(); } void paintListBoxItem(int, juce::Graphics&, int, int, bool) override; void listBoxItemClicked(int, const juce::MouseEvent&) override; void listBoxItemDoubleClicked(int, const juce::MouseEvent&) override { if (b.onClose) b.onClose(); } void returnKeyPressed(int r) override { b.load(r); } } itemModel { *this };
    juce::ListBox catList { {}, &catModel }, items { {}, &itemModel }; juce::TextButton save { "Save my rig as a preset" }, close { "Done" }; Processor& proc;
};
