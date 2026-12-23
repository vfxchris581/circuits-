#pragma once
#include <JuceHeader.h>
namespace look {
inline juce::uint32 (*nowMs)() noexcept = juce::Time::getMillisecondCounter;   // the tutorial recorder runs the interface on its own clock
using juce::Colour;
const Colour bench { 0xff14181b }, panel { 0xff1c2226 }, raised { 0xff283036 }, line { 0xff39434a }, ink { 0xffece5d6 }, dim { 0xff96a0a3 }, copper { 0xffe0935a }, glow { 0xffffb060 }, volt { 0xff83cfa5 }, bad { 0xffef6a5b }, sky { 0xff78b7d8 };
inline juce::Font font(float h, bool bold = false) { return juce::Font(juce::FontOptions(h, bold ? juce::Font::bold : juce::Font::plain)); }
// The picture behind the whole window. Darkened copies are prepared once per window size, so painting it costs one image draw.
class BackdropHost {
public:
    virtual ~BackdropHost() = default; virtual juce::Component& backdropArea() = 0; virtual bool backdropOn() const = 0;
    void paintBackdrop(juce::Graphics&, juce::Component&, Colour tint, float strength);
private:
    juce::Image photo; struct Copy { int w = 0, h = 0; Colour tint; juce::Image image; }; std::array<Copy, 2> copies;
};
void backdrop(juce::Graphics&, juce::Component&, Colour tint, float strength);      // plain colour when the picture is switched off
inline void benchBack(juce::Graphics& g, juce::Component& c) { backdrop(g, c, bench, .60f); } inline void panelBack(juce::Graphics& g, juce::Component& c) { backdrop(g, c, panel, .80f); }
class Theme : public juce::LookAndFeel_V4 {
public:
    Theme();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const Colour&, bool, bool) override;
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return font(13); }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return font(13.5f); }
    juce::Font getPopupMenuFont() override { return font(14.5f); }
};
}
