#pragma once
#include <JuceHeader.h>
namespace look {
using juce::Colour;
const Colour bench { 0xff14181b }, panel { 0xff1c2226 }, raised { 0xff283036 }, line { 0xff39434a }, ink { 0xffece5d6 }, dim { 0xff96a0a3 }, copper { 0xffe0935a }, glow { 0xffffb060 }, volt { 0xff83cfa5 }, bad { 0xffef6a5b }, sky { 0xff78b7d8 };
inline juce::Font font(float h, bool bold = false) { return juce::Font(juce::FontOptions(h, bold ? juce::Font::bold : juce::Font::plain)); }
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
