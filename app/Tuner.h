#pragma once
#include "Look.h"
#include "Pitch.h"
#include "Processor.h"
// Three displays on one measurement: a light bar, a needle, and a true strobe whose disc is driven by the string itself.
class Tuner : public juce::Component, private juce::Timer {
public:
    explicit Tuner(Processor&); ~Tuner() override; void paint(juce::Graphics&) override; void resized() override; void visibilityChanged() override; void mouseDown(const juce::MouseEvent&) override; bool keyPressed(const juce::KeyPress&) override;
    enum Mode { standard, meter, strobeDisc }; void setMode(int); int mode = 0; std::function<void()> onClose; void tick();
    struct Reading { bool on = false; int midi = -1; double hz = 0, cents = 0, ref = 0; }; Reading now; double needle = 0; float bright = 0; double turn[3] {}, lit[3] {};
    static juce::String noteName(int midi); struct Strings { juce::String name; std::vector<int> midi; }; static const std::vector<Strings>& tunings();
    juce::ComboBox tuning; juce::Slider a4; juce::ToggleButton mute { "Mute the sound while tuning" }; juce::TextButton tabs[3], close { "Close" }; int target() const { return now.midi; }
private:
    void timerCallback() override { tick(); } juce::Rectangle<int> panel() const; void paintStandard(juce::Graphics&, juce::Rectangle<float>); void paintMeter(juce::Graphics&, juce::Rectangle<float>); void paintStrobe(juce::Graphics&, juce::Rectangle<float>); juce::Colour verdict() const; juce::String advice() const;
    Processor& proc; gcl::PitchDetector det; std::vector<float> buf; std::vector<double> recent; juce::uint32 heard = 0; int frame = 0, silent = 0;
};
