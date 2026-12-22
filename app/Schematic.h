#pragma once
#include "Look.h"
#include "Processor.h"
#include <set>

void drawSymbol(juce::Graphics&, const gcl::Component&, juce::Colour, float stroke, bool rich, float heat = 0);   // in grid units, at the part's origin and rotation

class SchematicView : public juce::Component, private juce::Timer {
public:
    explicit SchematicView(Processor&);
    void setBlock(int); int block() const { return blk; }
    void refresh();                                  // after any model change
    void zoomToFit(); void beginPlacing(gcl::Kind, const std::string& model);
    std::set<int> selection; std::function<void()> onSelection;
    void rotateSelection(); void deleteSelection(); void copySelection(); void paste(); void selectAll(); void duplicate();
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
    enum class Mode { idle, move, wire, rubber, panning, place } mode = Mode::idle; juce::Point<float> start, now; juce::Point<int> moved; gcl::PinRef from, hoverPin; bool overPin = false; int hoverNet = -1, selectedWire = -1; juce::Point<float> panStart; gcl::Component ghost;
};
