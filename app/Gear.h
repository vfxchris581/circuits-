#pragma once
#include "Look.h"
#include "Processor.h"
// The chain drawn as equipment: pedals, amp heads and the speaker cabinet, with working controls.
// Every face is an original design; none copies a commercial product.
struct GearArt { const juce::Image& get(const juce::String& name, const juce::String& mask); private: std::map<juce::String, juce::Image> have; };

class GearBox : public juce::Component {
public:
    enum Type { pedal, head, cabinet, capture };
    struct Spec { Type type; std::vector<int> blocks; int finish = 0; };
    GearBox(Processor&, GearArt&, Spec, float scale); void resized() override; void sync(); const Spec spec;
    void paint(juce::Graphics&) override; void paintOverChildren(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseDoubleClick(const juce::MouseEvent&) override;
    std::function<void(int page)> onSelect, onOpen; std::function<void(GearBox&)> onMenu; bool selected = false; int page() const; int pageAt(juce::Point<int>) const; bool live() const; void toggle();
    static juce::Point<int> artSize(Type, bool wide); static bool isWide(const Processor&, const Spec&); static int autoFinish(Type, const juce::String& name); static juce::StringArray finishes(Type);
    struct Control { int block, uid; juce::String name; bool pot; juce::Point<float> at; float size; juce::Rectangle<float> label; std::unique_ptr<juce::Component> c; }; std::vector<Control> controls;
private:
    struct Face : juce::Component { GearBox& b; explicit Face(GearBox& x) : b(x) { setInterceptsMouseClicks(false, false); setBufferedToImage(true); } void paint(juce::Graphics& g) override { b.paintFace(g); } } face { *this };
    struct Stomp : juce::Button { GearBox& b; explicit Stomp(GearBox& x) : Button("On or off"), b(x) {} void paintButton(juce::Graphics&, bool, bool) override; } stomp { *this };
    void layout(); void paintFace(juce::Graphics&); void addControls(); juce::Colour inkColour() const; juce::String title(int block) const; void traces(juce::Graphics&, juce::Rectangle<float>, juce::Colour, int seed);
    Processor& proc; GearArt& art; float s; bool wide = false, wasLive = true;
};
class GearView : public juce::Component, private juce::Timer {
public:
    explicit GearView(Processor&); void resized() override; void paint(juce::Graphics&) override; void sync(); void select(int page); void visibilityChanged() override { if (isVisible()) sync(); }
    std::function<void(int page)> onSelect, onOpen; std::vector<std::unique_ptr<GearBox>> boxes; juce::Viewport vp;
private:
    void timerCallback() override; void build(); void menu(GearBox&); juce::String structure() const; Processor& proc; GearArt art; juce::Component floor; juce::String key; int page = 0;
};
