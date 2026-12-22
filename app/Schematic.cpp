#include "Schematic.h"
using namespace gcl; using juce::Colour; using juce::Path; using juce::Point; using juce::Graphics;

void drawSymbol(Graphics& g, const gcl::Component& c, Colour col, float sw, bool rich, float heat) {
    Graphics::ScopedSaveState ss(g); g.addTransform(juce::AffineTransform::rotation((float) (c.rot & 3) * juce::MathConstants<float>::halfPi).translated((float) c.x, (float) c.y));
    const juce::PathStrokeType st(sw, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded); g.setColour(col);
    Path p; auto L = [&](float a, float b, float x, float y) { p.startNewSubPath(a, b); p.lineTo(x, y); };
    auto envelope = [&](float x, float y, float r) { if (rich) { g.setGradientFill(juce::ColourGradient(look::raised.brighter(.12f), x - r * .4f, y - r * .5f, look::panel, x + r, y + r, true)); g.fillEllipse(x - r, y - r, 2 * r, 2 * r);
            if (heat > 0) { g.setGradientFill(juce::ColourGradient(look::glow.withAlpha(.22f + .5f * std::min(1.f, heat)), x, y + r * .5f, look::glow.withAlpha(0.f), x, y - r * .8f, true)); g.fillEllipse(x - r, y - r, 2 * r, 2 * r); } } g.setColour(col); g.drawEllipse(x - r, y - r, 2 * r, 2 * r, sw); };
    auto arrow = [&](float x0, float y0, float x1, float y1) { g.drawArrow({ x0, y0, x1, y1 }, sw, .5f, .5f); };
    auto coil = [&](float x, float y0, float y1, bool right) { const int n = 4; const float s = (y1 - y0) / n; p.startNewSubPath(x, y0); for (int i = 0; i < n; ++i) p.cubicTo(x + (right ? .55f : -.55f), y0 + s * (float) i, x + (right ? .55f : -.55f), y0 + s * (float) (i + 1), x, y0 + s * (float) (i + 1)); };
    switch (c.kind) {
        case Kind::Ground: L(0, 0, 0, .4f); L(-.7f, .4f, .7f, .4f); L(-.42f, .68f, .42f, .68f); L(-.15f, .95f, .15f, .95f); break;
        case Kind::Junction: g.fillEllipse(-.2f, -.2f, .4f, .4f); break;
        case Kind::Input: case Kind::Output: { const float d = c.kind == Kind::Input ? -1.f : 1.f; L(0, 0, d * .8f, 0); g.drawRoundedRectangle(d < 0 ? -2.6f : .8f, -.7f, 1.8f, 1.4f, .3f, sw); arrow(d * (d < 0 ? 2.2f : 1.2f), 0, d * (d < 0 ? 1.2f : 2.2f), 0); break; }
        case Kind::Supply: L(0, 0, 0, -.8f); L(-.7f, -.8f, .7f, -.8f); L(-.35f, -1.1f, .35f, -1.1f); break;
        case Kind::AcSource: L(0, 0, 1, 0); L(3, 0, 4, 0); g.drawEllipse(1, -1, 2, 2, sw); p.startNewSubPath(1.4f, 0); p.quadraticTo(1.7f, -.8f, 2, 0); p.quadraticTo(2.3f, .8f, 2.6f, 0); break;
        case Kind::Resistor: case Kind::Pot: if (rich) { g.setColour(look::raised); g.fillRoundedRectangle(.8f, -.42f, 2.4f, .84f, .2f); g.setColour(col); } p.startNewSubPath(0, 0); p.lineTo(.8f, 0); for (int i = 0; i < 6; ++i) p.lineTo(1.f + .4f * (float) i, i % 2 ? .42f : -.42f); p.lineTo(3.2f, 0); p.lineTo(4, 0); if (c.kind == Kind::Pot) arrow(2, 2, 2, .5f); break;
        case Kind::Capacitor: { const bool el = c.model == "Electrolytic" || c.model == "Tantalum"; L(0, 0, 1.75f, 0); L(2.25f, 0, 4, 0); L(1.75f, -.75f, 1.75f, .75f); if (el) { p.startNewSubPath(2.45f, -.75f); p.quadraticTo(2.05f, 0, 2.45f, .75f); L(1.1f, -.7f, 1.1f, -.3f); L(.9f, -.5f, 1.3f, -.5f); } else L(2.25f, -.75f, 2.25f, .75f); break; }
        case Kind::Inductor: p.startNewSubPath(0, 0); p.lineTo(.8f, 0); for (int i = 0; i < 4; ++i) { const float x = .8f + .6f * (float) i; p.cubicTo(x, -.8f, x + .6f, -.8f, x + .6f, 0); } p.lineTo(4, 0); L(.9f, -.85f, 3.1f, -.85f); break;
        case Kind::Switch: { L(0, 0, 1, 0); L(3, 0, 4, 0); L(1, 0, 3, c.get("pos") >= .5 ? 0.f : -.9f); g.fillEllipse(.85f, -.15f, .3f, .3f); g.fillEllipse(2.85f, -.15f, .3f, .3f); break; }
        case Kind::SwitchDT: { L(0, 0, 1, 0); L(3, -1, 4, -1); L(3, 1, 4, 1); L(1, 0, 3, c.get("pos") >= .5 ? 1.f : -1.f); break; }
        case Kind::Diode: { const bool tube = c.model.find("rectifier") != std::string::npos; if (tube) envelope(2, 0, 1.3f); L(0, 0, 1.5f, 0); L(2.5f, 0, 4, 0); Path t; t.addTriangle(1.5f, -.6f, 1.5f, .6f, 2.4f, 0); g.setColour(c.model.find("LED") != std::string::npos ? (c.model[0] == 'R' ? look::bad : c.model[0] == 'G' ? look::volt : look::sky) : col); g.fillPath(t); g.setColour(col); L(2.45f, -.65f, 2.45f, .65f); if (c.model.find("Zener") != std::string::npos) { L(2.45f, -.65f, 2.75f, -.8f); L(2.45f, .65f, 2.15f, .8f); } break; }
        case Kind::Triode: case Kind::Pentode: envelope(2, 0, 1.55f); L(2, -2, 2, -.95f); L(1.2f, -.95f, 2.8f, -.95f); L(0, 0, .7f, 0); for (int i = 0; i < 4; ++i) L(.85f + .62f * (float) i, 0, 1.2f + .62f * (float) i, 0); if (c.kind == Kind::Pentode) { for (int i = 0; i < 4; ++i) L(.95f + .62f * (float) i, -.45f, 1.3f + .62f * (float) i, -.45f); L(3.3f, -.45f, 3.55f, -.2f); L(3.55f, -.2f, 4, 0); } p.startNewSubPath(1.2f, 1.05f); p.quadraticTo(1.2f, .75f, 1.5f, .75f); p.lineTo(2.6f, .75f); p.quadraticTo(2.8f, .75f, 2.8f, .95f); L(2, .75f, 2, 2); break;
        case Kind::Bjt: { bool pnp = false; for (auto& m : bjts()) if (m.name == c.model) pnp = m.pnp; envelope(1.7f, 0, 1.35f); L(0, 0, 1.1f, 0); L(1.1f, -.8f, 1.1f, .8f); L(1.1f, -.35f, 2, -1.1f); L(2, -1.1f, 2, -2); L(2, 1.1f, 2, 2); if (pnp) arrow(2, 1.1f, 1.15f, .4f); else arrow(1.1f, .35f, 2, 1.1f); break; }
        case Kind::Jfet: envelope(1.6f, 0, 1.35f); arrow(0, 0, 1.15f, 0); L(1.2f, -.85f, 1.2f, .85f); L(1.2f, -.6f, 2, -.6f); L(2, -.6f, 2, -2); L(1.2f, .6f, 2, .6f); L(2, .6f, 2, 2); break;
        case Kind::Mosfet: envelope(1.6f, 0, 1.35f); L(0, 0, .9f, 0); L(.9f, -.7f, .9f, .7f); for (int i = -1; i < 2; ++i) L(1.2f, (float) i * .65f - .22f, 1.2f, (float) i * .65f + .22f); L(1.2f, -.65f, 2, -.65f); L(2, -.65f, 2, -2); L(1.2f, .65f, 2, .65f); L(2, .65f, 2, 2); arrow(2, 0, 1.25f, 0); break;
        case Kind::OpAmp: { Path t; t.addTriangle(.7f, -1.9f, .7f, 1.9f, 3.5f, 0); if (rich) { g.setColour(look::raised); g.fillPath(t); g.setColour(col); } g.strokePath(t, st); L(0, 1, .7f, 1); L(0, -1, .7f, -1); L(3.5f, 0, 4, 0); L(2, -2, 2, -1); L(2, 1, 2, 2); L(.9f, 1, 1.4f, 1); L(1.15f, .75f, 1.15f, 1.25f); L(.9f, -1, 1.4f, -1); break; }
        case Kind::OutputTransformer: L(0, -2, 1.2f, -2); L(0, 2, 1.2f, 2); L(0, 0, 1.2f, 0); coil(1.2f, -2, 0, true); coil(1.2f, 0, 2, true); L(1.85f, -2, 1.85f, 2); L(2.15f, -2, 2.15f, 2); L(4, -2, 2.8f, -2); L(4, 2, 2.8f, 2); coil(2.8f, -2, 2, false); break;
        case Kind::PowerTransformer: L(0, -2, 1.2f, -2); L(0, 2, 1.2f, 2); coil(1.2f, -2, 2, true); L(1.85f, -2, 1.85f, 2); L(2.15f, -2, 2.15f, 2); L(4, -2, 2.8f, -2); L(4, 0, 2.8f, 0); L(4, 2, 2.8f, 2); coil(2.8f, -2, 0, false); coil(2.8f, 0, 2, false); break;
        case Kind::Speaker: { L(0, 0, 0, 1.3f); L(0, 2.7f, 0, 4); g.drawRect(juce::Rectangle<float>(-.4f, 1.3f, .8f, 1.4f), sw); Path t; t.startNewSubPath(.4f, 1.4f); t.lineTo(1.5f, .5f); t.lineTo(1.5f, 3.5f); t.lineTo(.4f, 2.6f); if (rich) { g.setColour(look::raised); g.fillPath(t); g.setColour(col); } g.strokePath(t, st); break; }
        case Kind::Label: g.fillEllipse(-.14f, -.14f, .28f, .28f); break;
        case Kind::Ota: { Path t; t.addTriangle(.7f, -1.9f, .7f, 1.9f, 3.1f, 0); if (rich) { g.setColour(look::raised); g.fillPath(t); g.setColour(col); } g.strokePath(t, st); g.drawEllipse(2.55f, -.55f, 1.1f, 1.1f, sw); L(0, 1, .7f, 1); L(0, -1, .7f, -1); L(3.65f, 0, 4, 0); L(3, .5f, 3, 2); L(1, 1.7f, 1, 2); L(.9f, 1, 1.4f, 1); L(1.15f, .75f, 1.15f, 1.25f); L(.9f, -1, 1.4f, -1); break; }
        case Kind::Opto: { if (rich) { g.setColour(look::raised); g.fillRoundedRectangle(.5f, -1.6f, 3, 3.2f, .3f); g.setColour(col); } g.drawRoundedRectangle(.5f, -1.6f, 3, 3.2f, .3f, sw); L(0, -1, 1.2f, -1); L(1.2f, -1, 1.2f, -.35f); L(0, 1, 1.2f, 1); L(1.2f, 1, 1.2f, .35f); L(.85f, .35f, 1.55f, .35f); Path t; t.addTriangle(.85f, -.35f, 1.55f, -.35f, 1.2f, .3f); g.fillPath(t); L(4, -1, 2.9f, -1); L(2.9f, -1, 2.9f, -.6f); L(4, 1, 2.9f, 1); L(2.9f, 1, 2.9f, .6f); g.drawRect(juce::Rectangle<float>(2.65f, -.6f, .5f, 1.2f), sw); arrow(1.75f, .1f, 2.45f, .1f); break; }
        case Kind::Bbd: case Kind::EchoChip: case Kind::Divider: { const float y1 = 1.4f; if (rich) { g.setColour(look::raised); g.fillRoundedRectangle(.7f, -1.4f, 4.6f, 1.4f + y1, .2f); g.setColour(col); } g.drawRoundedRectangle(.7f, -1.4f, 4.6f, 1.4f + y1, .2f, sw); L(0, 0, .7f, 0); L(5.3f, 0, 6, 0); if (c.kind != Kind::Divider) L(3, y1, 3, 2);
            if (c.kind == Kind::Bbd) for (int i = 0; i < 5; ++i) { const float x = 1.3f + .75f * (float) i; L(x, -.45f, x, .45f); L(x + .25f, -.45f, x + .25f, .45f); if (i < 4) L(x + .25f, 0, x + .75f, 0); }
            else if (c.kind == Kind::EchoChip) for (int i = 0; i < 4; ++i) { const float x = 1.5f + .9f * (float) i, h = .8f - .2f * (float) i; L(x, h, x, -h); }
            else { p.startNewSubPath(1.3f, .5f); for (int i = 0; i < 4; ++i) { const float x = 1.3f + .85f * (float) i; p.lineTo(x, i % 2 ? .5f : -.5f); p.lineTo(x + .85f, i % 2 ? .5f : -.5f); } } break; }
        case Kind::Count: break;
    }
    g.strokePath(p, st);
}

SchematicView::SchematicView(Processor& p) : proc(p) { setWantsKeyboardFocus(true); startTimerHz(12); refresh(); }
const Circuit* SchematicView::circuit() const { auto& b = proc.rig().blocks; return blk >= 0 && blk < (int) b.size() ? &b[(size_t) blk].circuit : nullptr; }
void SchematicView::setBlock(int b) { if (b != blk) { blk = b; selection.clear(); selectedWire = -1; fitted = false; } refresh(); if (! fitted) zoomToFit(); }
void SchematicView::refresh() { if (auto* c = circuit()) { std::erase_if(selection, [&](int u) { return ! c->find(u); }); nets = findNets(*c); if (selectedWire >= (int) c->wires.size()) selectedWire = -1; rebuildRoutes(); } repaint(); if (onSelection) onSelection(); }
void SchematicView::changed() { refresh(); }
void SchematicView::resized() { if (! fitted) zoomToFit(); }
void SchematicView::zoomToFit() {
    auto* c = circuit(); if (! c || getWidth() < 50) return; juce::Rectangle<float> r; for (auto& p : c->parts) r = r.isEmpty() ? bounds(p) : r.getUnion(bounds(p)); if (r.isEmpty()) r = { 0, 0, 40, 30 };
    r = r.expanded(3); zoom = juce::jlimit(5.f, 26.f, std::min((float) getWidth() / r.getWidth(), (float) getHeight() / r.getHeight())); pan = Point<float>((float) getWidth() / 2, (float) getHeight() / 2) - r.getCentre() * zoom; fitted = true; repaint();
}
Point<float> SchematicView::toGrid(Point<float> p) const { return (p - pan) / zoom; }
Point<int> SchematicView::snap(Point<float> p) const { return { juce::roundToInt(p.x), juce::roundToInt(p.y) }; }
juce::Rectangle<float> SchematicView::bounds(const gcl::Component& c) const {
    juce::Rectangle<float> r; for (int i = 0; i < (int) info(c.kind).pins.size(); ++i) { int x, y; c.pinPos(i, x, y); juce::Rectangle<float> q((float) x - .6f, (float) y - .6f, 1.2f, 1.2f); r = i ? r.getUnion(q) : q; }
    if (c.kind == Kind::Bbd || c.kind == Kind::EchoChip || c.kind == Kind::Divider) r = r.getUnion({ (float) c.x, (float) c.y, .1f, .1f }).expanded((c.rot & 1) ? 1.f : 0.f, (c.rot & 1) ? 0.f : 1.f);
    if (c.kind == Kind::Input) r = r.withLeft(r.getX() - 2); if (c.kind == Kind::Output) r = r.withRight(r.getRight() + 2); if (c.kind == Kind::Speaker) r = r.withRight(r.getRight() + 1);
    if ((c.kind == Kind::Triode || c.kind == Kind::Pentode || c.kind == Kind::Bjt || c.kind == Kind::Jfet || c.kind == Kind::Mosfet) && c.rot == 0) r = r.withRight(std::max(r.getRight(), (float) c.x + (c.kind == Kind::Bjt || c.kind == Kind::Jfet || c.kind == Kind::Mosfet ? 3.2f : 3.7f)));
    return r;
}
int SchematicView::partAt(Point<float> p) const { auto* c = circuit(); int best = 0; float area = 1e9f; if (c) for (auto& q : c->parts) { auto r = bounds(q); if (r.contains(p) && r.getWidth() * r.getHeight() < area) { best = q.uid; area = r.getWidth() * r.getHeight(); } } return best; }
bool SchematicView::pinAt(Point<float> p, PinRef& out) const { auto* c = circuit(); float d = std::max(.55f, 7.f / zoom); bool hit = false; if (c) for (auto& q : c->parts) for (int i = 0; i < (int) info(q.kind).pins.size(); ++i) { int x, y; q.pinPos(i, x, y); const float e = p.getDistanceFrom({ (float) x, (float) y }); if (e < d) { d = e; out = { q.uid, i }; hit = true; } } return hit; }
int SchematicView::wireAt(Point<float> p) const { int best = -1; float d = std::max(.35f, 5.f / zoom); for (size_t i = 0; i < routes.size(); ++i) { Point<float> n; routes[i].getNearestPoint(p, n); if (const float e = n.getDistanceFrom(p); e < d) { d = e; best = (int) i; } } return best; }

// Right-angled route that prefers not to cross other parts or touch other pins.
Path SchematicView::route(Point<int> a, Point<int> b) const {
    using V = std::vector<Point<int>>; std::vector<V> opts; if (a.x == b.x || a.y == b.y) opts.push_back({ a, b }); 
    opts.push_back({ a, { b.x, a.y }, b }); opts.push_back({ a, { a.x, b.y }, b });
    for (int k : { 1, 2, 3 }) { const int x0 = std::min(a.x, b.x), x1 = std::max(a.x, b.x), y0 = std::min(a.y, b.y), y1 = std::max(a.y, b.y); for (int x : { x0 - k, x1 + k, x0 + k, x1 - k, (x0 + x1) / 2 }) opts.push_back({ a, { x, a.y }, { x, b.y }, b }); for (int y : { y0 - k, y1 + k, y0 + k, y1 - k, (y0 + y1) / 2 }) opts.push_back({ a, { a.x, y }, { b.x, y }, b }); }
    const auto* c = circuit(); float best = 1e9f; const V* pick = &opts[0];
    for (auto& o : opts) { float cost = 0; for (size_t i = 1; i < o.size(); ++i) { const auto p = o[i - 1], q = o[i]; if (p == q) continue; cost += (float) (std::abs(p.x - q.x) + std::abs(p.y - q.y)) + 1.5f; const juce::Rectangle<float> seg(Point<float>((float) p.x, (float) p.y), Point<float>((float) q.x, (float) q.y));
            if (c) for (auto& z : c->parts) { for (int k = 0; k < (int) info(z.kind).pins.size(); ++k) { int x, y; z.pinPos(k, x, y); const Point<int> v(x, y); if (v == a || v == b) continue; if (x >= std::min(p.x, q.x) && x <= std::max(p.x, q.x) && y >= std::min(p.y, q.y) && y <= std::max(p.y, q.y)) cost += 25; } auto r = bounds(z).reduced(.75f); if (r.getWidth() < .3f) r = r.withSizeKeepingCentre(.8f, r.getHeight()); if (r.getHeight() < .3f) r = r.withSizeKeepingCentre(r.getWidth(), .8f); if (seg.expanded(.01f).intersects(r)) cost += 14; } }
        if (cost < best) { best = cost; pick = &o; } }
    Path r; r.startNewSubPath((float) a.x, (float) a.y); for (size_t i = 1; i < pick->size(); ++i) r.lineTo((float) (*pick)[i].x, (float) (*pick)[i].y); return r;
}
void SchematicView::rebuildRoutes() { routes.clear(); if (auto* c = circuit()) for (auto& w : c->wires) { Point<int> a, b; c->find(w.a.uid)->pinPos(w.a.pin, a.x, a.y); c->find(w.b.uid)->pinPos(w.b.pin, b.x, b.y); routes.push_back(route(a, b)); } }

static juce::String mainValue(const gcl::Component& c) {
    switch (c.kind) { case Kind::Resistor: return formatValue(c.get("value")); case Kind::Capacitor: return formatValue(c.get("value"), "F"); case Kind::Inductor: return formatValue(c.get("value"), "H"); case Kind::Supply: case Kind::AcSource: return formatValue(c.get("value"), "V"); case Kind::Pot: return juce::String(formatValue(c.get("value"))) + "  " + juce::String(c.get("pos") * 10, 1); case Kind::OutputTransformer: return juce::String(formatValue(c.get("zp"))) + " : " + formatValue(c.get("zs")); case Kind::Speaker: return juce::String(formatValue(c.get("z"))) + " ohm"; default: return c.model; }
}
void SchematicView::paint(Graphics& g) {
    g.fillAll(look::bench); auto* c = circuit(); const bool rich = ! proc.liteGraphics;
    if (rich && zoom > 8) { g.setColour(look::line.withAlpha(.35f)); const auto a = toGrid({ 0, 0 }), b = toGrid({ (float) getWidth(), (float) getHeight() }); for (int x = (int) a.x; x <= (int) b.x + 1; ++x) for (int y = (int) a.y; y <= (int) b.y + 1; ++y) g.fillRect(pan.x + (float) x * zoom - .5f, pan.y + (float) y * zoom - .5f, 1.f, 1.f); }
    if (! c) { g.setColour(look::dim); g.setFont(look::font(16)); g.drawText("Add a circuit from the Library to begin", getLocalBounds(), juce::Justification::centred); return; }
    const auto st = proc.status(blk); std::map<int, float> heat; std::set<int> hot; for (auto& r : st.bias) { for (auto& v : r.values) if (v.first == "Ip mA") heat[r.uid] = (float) std::min(1.0, .35 + v.second / 80); if (r.over) hot.insert(r.uid); }
    { Graphics::ScopedSaveState ss(g); g.addTransform(juce::AffineTransform::scale(zoom).translated(pan)); const float w = std::max(.11f, 1.2f / zoom);
      for (size_t i = 0; i < routes.size() && i < c->wires.size(); ++i) { const int net = nets.at(c->wires[i].a.uid, c->wires[i].a.pin); g.setColour((int) i == selectedWire ? look::ink : net == hoverNet && net > 0 ? look::volt : look::copper.withAlpha(.85f)); g.strokePath(routes[i], juce::PathStrokeType((int) i == selectedWire || (net == hoverNet && net > 0) ? w * 1.9f : w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
      std::map<std::pair<int, int>, int> ends; for (auto& q : c->wires) for (auto& e : { q.a, q.b }) { int x, y; c->find(e.uid)->pinPos(e.pin, x, y); ++ends[{ x, y }]; } g.setColour(look::copper); for (auto& [k, n] : ends) if (n > 1) g.fillEllipse((float) k.first - .2f, (float) k.second - .2f, .4f, .4f);
      for (auto& p : c->parts) { const bool sel = selection.count(p.uid) > 0; auto q = p; if (sel && mode == Mode::move) { q.x += moved.x; q.y += moved.y; } if (sel) { g.setColour(look::sky.withAlpha(.16f)); g.fillRoundedRectangle(bounds(q).expanded(.15f), .4f); } drawSymbol(g, q, hot.count(p.uid) ? look::bad : sel ? look::sky.brighter(.4f) : look::ink, w, rich, heat.count(p.uid) ? heat[p.uid] : 0); }
      if (mode == Mode::place) drawSymbol(g, ghost, look::sky, w, rich);
      if (overPin) { if (auto* p = c->find(hoverPin.uid)) { int x, y; p->pinPos(hoverPin.pin, x, y); g.setColour(look::volt); g.drawEllipse((float) x - .4f, (float) y - .4f, .8f, .8f, w * 1.3f); } }
      if (mode == Mode::wire) { int x, y; c->find(from.uid)->pinPos(from.pin, x, y); g.setColour(look::volt); g.strokePath(route({ x, y }, snap(now)), juce::PathStrokeType(w * 1.4f)); }
      if (mode == Mode::rubber) { juce::Rectangle<float> r(start, now); g.setColour(look::sky.withAlpha(.12f)); g.fillRect(r); g.setColour(look::sky); g.drawRect(r, w * .7f); } }
    if (zoom > 7.5f) { g.setFont(look::font(juce::jlimit(9.f, 15.f, zoom * .82f))); const float lh = juce::jlimit(9.f, 15.f, zoom * .82f) * 1.05f;
        for (auto& p : c->parts) { if (p.kind == Kind::Ground || p.kind == Kind::Junction) continue; auto r = bounds(p) * zoom + pan; const bool vert = r.getHeight() > r.getWidth() * 1.3f, multi = info(p.kind).pins.size() > 2 && p.kind != Kind::Pot;
            const juce::String n = p.name, v = mainValue(p); if (p.kind == Kind::Label) { int px = 0, py = 0, side = 0; for (auto& w : c->wires) { const PinRef o = w.a.uid == p.uid ? w.b : w.a; if (w.a.uid == p.uid || w.b.uid == p.uid) { int ax, ay; c->find(o.uid)->pinPos(o.pin, ax, ay); px = p.x - ax; py = p.y - ay; side = 1; } }   // text on the side away from the wire
                const float cx = r.getCentreX(), cy = r.getCentreY(); juce::Rectangle<float> q(cx - 50, cy - lh * 1.15f, 100, lh); auto just = juce::Justification::centred; if (side && py > 0) q = q.withY(cy + lh * .2f); else if (side && px) { q = { px > 0 ? cx + lh * .3f : cx - 100 - lh * .3f, cy - lh / 2, 100, lh }; just = px > 0 ? juce::Justification::centredLeft : juce::Justification::centredRight; } g.setColour(look::volt); g.drawText(n, q, just); continue; }
            if (p.kind == Kind::Supply || p.kind == Kind::Input || p.kind == Kind::Output) { g.setColour(look::dim); g.drawText(p.kind == Kind::Supply ? v : n, juce::Rectangle<float>(r.getCentreX() - 50, r.getY() - (p.kind == Kind::Supply ? zoom * .75f + lh : lh), 100, lh), juce::Justification::centred); continue; }
            if (p.kind == Kind::OutputTransformer || p.kind == Kind::PowerTransformer || p.kind == Kind::OpAmp || p.kind == Kind::Ota || p.kind == Kind::Opto || p.kind == Kind::Bbd || p.kind == Kind::EchoChip || p.kind == Kind::Divider) { g.setColour(look::ink.withAlpha(.85f)); g.drawText(n + "  " + v, juce::Rectangle<float>(r.getCentreX() - 90 + (p.kind == Kind::OpAmp ? zoom * 3 : 0), r.getY() - lh * .7f, 180, lh), juce::Justification::centred); }
            else if (vert || multi) { const bool tube = p.kind == Kind::Triode || p.kind == Kind::Pentode, right = multi; const float x = right ? r.getRight() + 2 : r.getCentreX() + zoom * .95f, y = tube ? r.getY() + zoom * .1f : r.getCentreY() - lh; g.setColour(look::dim); g.drawText(n, juce::Rectangle<float>(x, y, 150, lh), juce::Justification::centredLeft); g.setColour(look::ink.withAlpha(.85f)); g.drawText(v, juce::Rectangle<float>(x, y + lh, 170, lh), juce::Justification::centredLeft); }
            else if (p.kind == Kind::Pot) { g.setColour(look::ink.withAlpha(.85f)); g.drawText(n + "  " + v, juce::Rectangle<float>(r.getCentreX() - 90, r.getY() + (p.rot == 2 ? zoom * 2.6f : 0) - lh * .8f, 180, lh), juce::Justification::centred); }
            else { g.setColour(look::dim); g.drawText(n, juce::Rectangle<float>(r.getCentreX() - 60, r.getCentreY() - lh - zoom * (p.kind == Kind::Capacitor || p.kind == Kind::Inductor ? .85f : .5f), 120, lh), juce::Justification::centred); g.setColour(look::ink.withAlpha(.85f)); g.drawText(v, juce::Rectangle<float>(r.getCentreX() - 60, r.getCentreY() + zoom * (p.kind == Kind::Capacitor ? .8f : .5f), 120, lh), juce::Justification::centred); } } }
    if (hoverNet >= 0) { const float v = hoverNet < kMaxNets && ! st.error.isNotEmpty() ? proc.netVolts(blk)[hoverNet].load() : 0; const auto t = hoverNet == 0 ? juce::String("Ground") : juce::String(std::abs(v) >= 100 ? juce::String(v, 1) : juce::String(v, 3)) + " V"; const auto at = now * zoom + pan; juce::Rectangle<float> r(at.x + 14, at.y - 26, 86, 22); r = r.constrainedWithin(getLocalBounds().toFloat()); g.setColour(look::panel); g.fillRoundedRectangle(r, 4); g.setColour(look::volt); g.drawRoundedRectangle(r, 4, 1); g.setFont(look::font(13, true)); g.drawText(t, r, juce::Justification::centred); }
    juce::StringArray msg; if (st.error.isNotEmpty()) msg.add(st.error + " The last working version is still playing."); else for (int i = 0; i < std::min(3, st.warnings.size()); ++i) msg.add(st.warnings[i]);
    if (! msg.isEmpty()) { const auto t = msg.joinIntoString("\n"); auto r = getLocalBounds().toFloat().removeFromBottom(18.f * (float) msg.size() + 14).reduced(8, 4).withWidth(std::min(560.f, (float) getWidth() - 16)); g.setColour(look::panel.withAlpha(.95f)); g.fillRoundedRectangle(r, 5); g.setColour(st.error.isNotEmpty() ? look::bad : look::copper); g.setFont(look::font(13)); g.drawFittedText(t, r.reduced(9, 3).toNearestInt(), juce::Justification::centredLeft, msg.size() + 1); }
    if (mode == Mode::place) { g.setColour(look::sky); g.setFont(look::font(13)); g.drawText("Click to place. R rotates, Esc finishes.", getLocalBounds().removeFromTop(26), juce::Justification::centred); }
}
void SchematicView::timerCallback() { if (hoverNet > 0 && isShowing()) repaint(); }
void SchematicView::beginPlacing(Kind k, const std::string& m) { Circuit t; ghost = t.add(k, 0, 0, 0, m); ghost.x = -999; mode = Mode::place; selection.clear(); selectedWire = -1; grabKeyboardFocus(); setMouseCursor(juce::MouseCursor::CrosshairCursor); repaint(); }
void SchematicView::mouseMove(const juce::MouseEvent& e) {
    now = toGrid(e.position); if (mode == Mode::place) { const auto s = snap(now); ghost.x = s.x; ghost.y = s.y; repaint(); return; }
    const bool was = overPin; const auto pp = hoverPin; const int hn = hoverNet; overPin = pinAt(now, hoverPin); hoverNet = -1; if (overPin) hoverNet = nets.at(hoverPin.uid, hoverPin.pin); else if (const int w = wireAt(now); w >= 0) hoverNet = nets.at(circuit()->wires[(size_t) w].a.uid, circuit()->wires[(size_t) w].a.pin);
    setMouseCursor(overPin ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor); if (was != overPin || ! (pp == hoverPin) || hn != hoverNet || hoverNet >= 0) repaint();
}
void SchematicView::mouseExit(const juce::MouseEvent&) { overPin = false; hoverNet = -1; repaint(); }
void SchematicView::mouseDown(const juce::MouseEvent& e) {
    grabKeyboardFocus(); start = now = toGrid(e.position); moved = {}; if (! circuit()) return;
    if (e.mods.isMiddleButtonDown() || e.mods.isRightButtonDown() || (e.mods.isAltDown() && mode != Mode::place)) { if (mode == Mode::place) { mode = Mode::idle; setMouseCursor(juce::MouseCursor::NormalCursor); repaint(); return; } mode = Mode::panning; panStart = pan; return; }
    if (mode == Mode::place) { const auto s = snap(now); auto g = ghost; int uid = 0; proc.edit([&](Rig& r) { auto& p = r.blocks[(size_t) blk].circuit.add(g.kind, s.x, s.y, g.rot, g.model); uid = p.uid; }); selection = { uid }; changed(); if (! e.mods.isShiftDown() && g.kind != Kind::Ground && g.kind != Kind::Label) { mode = Mode::idle; setMouseCursor(juce::MouseCursor::NormalCursor); } return; }
    if (pinAt(now, from)) { mode = Mode::wire; selectedWire = -1; return; }
    if (const int u = partAt(now)) { if (e.mods.isShiftDown() || e.mods.isCommandDown()) { if (! selection.erase(u)) selection.insert(u); } else if (! selection.count(u)) selection = { u }; selectedWire = -1; mode = Mode::move; }
    else if (const int w = wireAt(now); w >= 0) { selectedWire = w; selection.clear(); mode = Mode::idle; }
    else { selectedWire = -1; if (! e.mods.isShiftDown()) selection.clear(); mode = Mode::rubber; }
    repaint(); if (onSelection) onSelection();
}
void SchematicView::mouseDrag(const juce::MouseEvent& e) {
    now = toGrid(e.position); if (mode == Mode::panning) pan = panStart + e.getOffsetFromDragStart().toFloat(); else if (mode == Mode::move) moved = snap(now - start); else if (mode == Mode::wire) overPin = pinAt(now, hoverPin); repaint();
}
void SchematicView::mouseUp(const juce::MouseEvent& e) {
    now = toGrid(e.position); const auto was = mode; if (mode != Mode::place) mode = Mode::idle; if (! circuit()) return;
    if (was == Mode::move && ! moved.isOrigin()) { const auto d = moved; auto sel = selection; proc.edit([&](Rig& r) { for (int u : sel) if (auto* p = r.blocks[(size_t) blk].circuit.find(u)) { p->x += d.x; p->y += d.y; } }); moved = {}; changed(); }
    else if (was == Mode::rubber) { juce::Rectangle<float> r(start, now); if (r.getWidth() + r.getHeight() > .5f) for (auto& p : circuit()->parts) if (r.intersects(bounds(p).reduced(.5f))) selection.insert(p.uid); if (onSelection) onSelection(); }
    else if (was == Mode::wire && now.getDistanceFrom(start) > .5f) { PinRef to; if (pinAt(now, to)) { if (! (to == from)) proc.edit([&](Rig& r) { r.blocks[(size_t) blk].circuit.connect(from, to); }); }
        else { const int w = wireAt(now); const auto s = snap(now); proc.edit([&](Rig& r) { auto& c = r.blocks[(size_t) blk].circuit; const int j = c.add(Kind::Junction, s.x, s.y).uid; if (w >= 0) { const auto old = c.wires[(size_t) w]; c.wires.erase(c.wires.begin() + w); c.connect(old.a, { j, 0 }); c.connect({ j, 0 }, old.b); } c.connect(from, { j, 0 }); }); }
        changed(); }
    overPin = false; repaint();
}
void SchematicView::mouseDoubleClick(const juce::MouseEvent& e) { if (! partAt(toGrid(e.position)) && wireAt(toGrid(e.position)) < 0) zoomToFit(); else if (const int u = partAt(toGrid(e.position))) if (auto* p = circuit()->find(u); p->kind == Kind::Switch || p->kind == Kind::SwitchDT) { const double v = p->get("pos") >= .5 ? 0 : 1; proc.edit([&](Rig& r) { r.blocks[(size_t) blk].circuit.find(u)->params["pos"] = v; }); changed(); } }
void SchematicView::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (e.mods.isShiftDown() || (w.isSmooth && ! e.mods.isCommandDown())) { pan += { w.deltaX * 500, w.deltaY * 500 }; repaint(); } else mouseMagnify(e, 1 + w.deltaY * .8f); }
void SchematicView::mouseMagnify(const juce::MouseEvent& e, float f) { const auto g = toGrid(e.position); zoom = juce::jlimit(4.f, 40.f, zoom * juce::jlimit(.5f, 2.f, f)); pan = e.position - g * zoom; repaint(); }
void SchematicView::rotateSelection() { if (mode == Mode::place) { ghost.rot = (ghost.rot + 1) & 3; repaint(); return; } if (selection.empty()) return; auto s = selection; proc.edit([&](Rig& r) { for (int u : s) if (auto* p = r.blocks[(size_t) blk].circuit.find(u)) p->rot = (p->rot + 1) & 3; }); changed(); }
void SchematicView::deleteSelection() { if (selection.empty() && selectedWire < 0) return; auto s = selection; const int w = selectedWire; proc.edit([&](Rig& r) { auto& c = r.blocks[(size_t) blk].circuit; if (w >= 0 && w < (int) c.wires.size()) c.wires.erase(c.wires.begin() + w); for (int u : s) c.remove(u); }); selection.clear(); selectedWire = -1; changed(); }
void SchematicView::copySelection() { auto* c = circuit(); if (! c || selection.empty()) return; Circuit t = *c; for (auto& p : c->parts) if (! selection.count(p.uid)) t.remove(p.uid); t.name = "Clipboard"; juce::SystemClipboard::copyTextToClipboard(t.save()); }
void SchematicView::insertCircuit(const Circuit& t, bool joinLabels) { if (! circuit() || t.parts.empty()) return; int x0 = 99999, y0 = 99999; for (auto& p : t.parts) { x0 = std::min(x0, p.x); y0 = std::min(y0, p.y); } auto at = snap(toGrid({ (float) getWidth() * .3f, (float) getHeight() * .3f })); std::set<int> before; for (auto& p : circuit()->parts) before.insert(p.uid); proc.edit([&](Rig& r) { auto copy = t; for (auto& p : copy.parts) p.params.erase("knob"); r.blocks[(size_t) blk].circuit.merge(copy, at.x - x0, at.y - y0, joinLabels); }); selection.clear(); for (auto& p : circuit()->parts) if (! before.count(p.uid)) selection.insert(p.uid); changed(); }
void SchematicView::paste() { Circuit t; std::string e; if (Circuit::load(juce::SystemClipboard::getTextFromClipboard().toStdString(), t, e)) insertCircuit(t, true); }
void SchematicView::selectAll() { if (auto* c = circuit()) for (auto& p : c->parts) selection.insert(p.uid); refresh(); }
void SchematicView::duplicate() { copySelection(); paste(); }
bool SchematicView::keyPressed(const juce::KeyPress& k) {
    const auto m = k.getModifiers(); const int c = k.getKeyCode(); if (k == juce::KeyPress::escapeKey) { mode = Mode::idle; selection.clear(); selectedWire = -1; setMouseCursor(juce::MouseCursor::NormalCursor); refresh(); return true; }
    if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) { deleteSelection(); return true; } if (m.isCommandDown()) { if (c == 'C') { copySelection(); return true; } if (c == 'X') { copySelection(); deleteSelection(); return true; } if (c == 'V') { paste(); return true; } if (c == 'D') { duplicate(); return true; } if (c == 'A') { selectAll(); return true; } return false; }
    if (c == 'R') { rotateSelection(); return true; } if (c == 'F') { zoomToFit(); return true; } if (c == 'G') { beginPlacing(Kind::Ground, {}); return true; } return false;
}
