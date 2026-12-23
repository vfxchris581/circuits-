#pragma once
#include "Gear.h"
#include "Panels.h"
#include "Presets.h"
#include "Tuner.h"
class Editor : public juce::AudioProcessorEditor, public look::BackdropHost, private juce::Timer {
public:
    juce::Component& backdropArea() override { return *this; } bool backdropOn() const override { return picture && ! proc.liteGraphics; } void setPicture(bool);
    explicit Editor(Processor&); ~Editor() override; void paint(juce::Graphics&) override; void resized() override; bool keyPressed(const juce::KeyPress&) override;
    void show(int page);                 // 0..5 circuit block, 100 NAM, 101 cabinet
    SchematicView view; Analyser analyser; Palette palette; Coach coach; GearView gear; Tuner tuner; StartPage start; Browser browser; void showTuner(bool); void showBrowser(const juce::String& category); void hideBrowser(); void drawOwn(); void openManual(); void setGear(bool); bool gearOn = false; void setEasy(bool); int startBuild(const juce::String& name, const std::string& category); void paintOverChildren(juce::Graphics&) override;
private:
    void timerCallback() override; void syncAll(); void fileMenu(); void libraryMenu(); void save(bool rig); void openFile(); void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override; void move(int from, int to); int dropIndex(int x) const; int pressed = -1, dragX = 0; bool dragging = false; juce::Rectangle<int> card(int) const; int cards() const; void blockMenu(int chainPosition);
    Processor& proc; look::Theme theme; Inspector inspector; Knobs knobs; CabPage cab; NamPage nam; int page = 0; juce::String structure;
    juce::TextButton file { "File" }, library { "Library" }, undo { "Undo" }, redo { "Redo" }; juce::TextButton easy { "Easy mode" }, gearB { "Gear view" }, presetB { "Presets" }, tunerB { "Tuner" }; bool easyOn = false, picture = true; juce::Point<int> carry; bool carrying = false; void buildMenu(); void side(); juce::ComboBox quality; juce::Slider in, out, gate; juce::Label inL, outL, gateL; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> aIn, aOut, aGate; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aQ; std::unique_ptr<juce::FileChooser> chooser; juce::TooltipWindow tips { this }; juce::String note; juce::uint32 noteUntil = 0;
};
