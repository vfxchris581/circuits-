#pragma once
#include "Look.h"
#include "Guide.h"
#include "Processor.h"
#include <set>

void drawSymbol(juce::Graphics&, const gcl::Component&, juce::Colour, float stroke, bool rich, float heat = 0);   // in grid units, at the part's origin and rotation

juce::Colour stageColour(int);
class SchematicView : public juce::Component, private juce::Timer {
public:
    explicit SchematicView(Processor&);
    void setBlock(int); int block() const { return blk; }
    void refresh();                                  // after any model change
    void zoomToFit(); void beginPlacing(gcl::Kind, const std::string& model);
    std::set<int> selection; std::function<void()> onSelection;
    void rotateSelection(); void deleteSelection(); void copySelection(); void paste(); void selectAll(); void duplicate();
    // Placing a part: armed by a click in the parts list, or dragged straight from it.
    bool placing() const { return mode == Mode::place; } const gcl::Component& held() const { return ghost; } std::function<void()> onPlaced;
    void dragHeld(juce::Point<float>); void dropHeld(juce::Point<float>); void cancelPlacing();
    struct Slot { enum Type { free, guide, swap, splice, pin, beside } type = free; gcl::Component part; int target = 0, wire = -1; std::vector<std::pair<int, gcl::PinRef>> joins; juce::String text; };
    Slot slotAt(juce::Point<float> grid) const; void placeAt(const Slot&);
    // Easy mode
    void setEasy(bool); bool easy = false; int stage = -1; const gcl::Explained& explained() const { return why; } void showStage(int);
    struct Build { juce::String name; gcl::Circuit target; gcl::Explained why; std::vector<int> steps; int next = 0, done = 0; }; const Build* build() const { return easy && plan.name.isNotEmpty() ? &plan : nullptr; }
    void placeNext(); void endBuild();
    juce::Point<float> toScreen(juce::Point<float> g) const { return g * zoom + pan; } const gcl::Circuit* circuitNow() const { return circuit(); }
    void insertCircuit(const gcl::Circuit&, bool joinLabels = false);
    void paint(juce::Graphics&) override; void resized() override;
    void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override; void mouseMove(const juce::MouseEvent&) override; void mouseExit(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override; void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseMagnify(const juce::MouseEvent&, float) override;
    bool keyPressed(const juce::KeyPress&) override;
private:
    void timerCallback() override;
    const gcl::Circuit* circuit() const; juce::Point<float> toGrid(juce::Point<float>) const; juce::Point<int> snap(juce::Point<float>) const;
    int partAt(juce::Point<float>) const; bool pinAt(juce::Point<float>, gcl::PinRef&) const; int wireAt(juce::Point<float>) const;
    juce::Rectangle<float> bounds(const gcl::Component&) const; juce::Path route(juce::Point<int>, juce::Point<int>) const; void rebuildRoutes(); void changed();
    Processor& proc; int blk = 0; float zoom = 13; juce::Point<float> pan { 40, 60 }; bool fitted = false;
    gcl::Nets nets; std::vector<juce::Path> routes;
    enum class Mode { idle, move, wire, rubber, panning, place } mode = Mode::idle; juce::Point<float> start, now; juce::Point<int> moved; gcl::PinRef from, hoverPin; bool overPin = false; int hoverNet = -1, selectedWire = -1; juce::Point<float> panStart; gcl::Component ghost; Slot slot; bool over = false; gcl::Explained why; Build plan; std::vector<std::pair<juce::Rectangle<float>, int>> badges; void paintSlots(juce::Graphics&, float w); void paintStages(juce::Graphics&, float w); void hover(juce::Point<float>);
};
