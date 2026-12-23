// Records the video tutorial: runs the real editor in a window, moves the real mouse, grabs the screen frame by frame
// and saves the app's own audio. One scene per run: gcl_film <scene> <out folder> <narration.tsv>
#include <JuceHeader.h>
#include <deque>
#include <random>
#include <set>
#include <map>
#include "Guide.h"
#include "Live.h"
#define private public
#include "Editor.h"
#undef private
#include "Riffs.h"
#include "Art.h"
#define Font XFont
#define Window XWindow
#define Display XDisplay
#define Time XTime
#define Drawable XDrawable
#define KeyPress XKeyPress
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <sys/shm.h>
#include <X11/extensions/XShm.h>
#undef Font
#undef Window
#undef Display
#undef Time
#undef Drawable
#undef KeyPress
extern "C" { int XTestFakeMotionEvent(XDisplay*, int, int, int, unsigned long); int XTestFakeButtonEvent(XDisplay*, unsigned, int, unsigned long); int XTestFakeKeyEvent(XDisplay*, unsigned, int, unsigned long); }
using juce::String; using Pt = juce::Point<float>; using Rc = juce::Rectangle<float>;
static juce::uint32 videoMs = 1000; static juce::uint32 videoClock() noexcept { return videoMs; }
constexpr int W = 1920, H = 1080, AH = 960, FPS = 30, SR = 48000; static float S = 1.5f;      // screen pixels per app pixel

struct Film {
    Processor proc; std::unique_ptr<Editor> ed; XDisplay* dpy; XShmSegmentInfo shm {}; XImage* img; FILE* out = nullptr; juce::File dir; String name, chapter; bool shots = false;
    std::vector<float> in; size_t inPos = 0; std::vector<float> wav; long frames = 0; Pt mouse { 1000, 500 }; int ripple = 99; float cursorA = 1; std::vector<uint8_t> fb = std::vector<uint8_t>(W * H * 4); juce::Image strip, cursor; juce::Image still; float stillA = 0; bool wantStill = false;
    struct Line { double secs; String wav; }; std::map<String, Line> lines; String voiceLog; long voiceEnd = 0; Rc cam { 0, 0, (float) W, (float) AH }, boxR; float boxA = 0; bool boxOn = false; juce::AudioBuffer<float> ab { 2, 320 }; juce::MidiBuffer mb; bool passSound = true;
    Film(const juce::File& d, const String& n, const juce::File& tsv) : dir(d), name(n) {
        XSetErrorHandler([](XDisplay*, XErrorEvent*) { return 0; });      // a bare X server has no window manager and lacks some atoms
        juce::Desktop::getInstance().setGlobalScaleFactor(S); look::nowMs = videoClock; proc.setRateAndBufferSizeDetails(SR, 320); proc.prepareToPlay(SR, 320); settings().setValue("easy", false); settings().setValue("gear", false); settings().setValue("picture", true); settings().setValue("tuning", 0); settings().setValue("tunerMode", 0); settings().setValue("tunerMute", true);
        userPresetFolder().deleteRecursively(); ed.reset(dynamic_cast<Editor*>(proc.createEditor())); ed->setSize((int) (W / S), (int) (AH / S)); ed->setTopLeftPosition(0, 0); ed->addToDesktop(0); ed->setVisible(true); ed->setSize((int) (W / S), (int) (AH / S));
        dpy = XOpenDisplay(nullptr); const int sc = DefaultScreen(dpy); img = XShmCreateImage(dpy, DefaultVisual(dpy, sc), (unsigned) DefaultDepth(dpy, sc), ZPixmap, nullptr, &shm, W, AH); shm.shmid = shmget(IPC_PRIVATE, (size_t) (img->bytes_per_line * img->height), IPC_CREAT | 0600); shm.shmaddr = img->data = (char*) shmat(shm.shmid, nullptr, 0); shm.readOnly = False; XShmAttach(dpy, &shm); XSync(dpy, False); shmctl(shm.shmid, IPC_RMID, nullptr);
        for (auto l : juce::StringArray::fromLines(tsv.loadFileAsString())) { auto q = juce::StringArray::fromTokens(l, "\t", ""); if (q.size() == 3) lines[q[0]] = { q[1].getDoubleValue(), q[2] }; }
        cursor = juce::Image(juce::Image::ARGB, 48, 60, true); { juce::Graphics g(cursor); juce::Path p; p.startNewSubPath(4, 3); for (Pt a : { Pt(4, 41), Pt(13, 33), Pt(19, 48), Pt(26, 45), Pt(20, 30.5f), Pt(32, 30.5f) }) p.lineTo(a); p.closeSubPath(); g.setColour(juce::Colours::black.withAlpha(.35f)); g.fillPath(p, juce::AffineTransform::translation(2, 3)); g.setColour(juce::Colours::white); g.fillPath(p); g.setColour(juce::Colours::black); g.strokePath(p, juce::PathStrokeType(2)); }
        caption({}); moveMouse(); pump(300);
    }
    ~Film() { ed.reset(); }
    static void pump(int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil(ms); }
    void moveMouse() { XTestFakeMotionEvent(dpy, -1, juce::jlimit(0, W - 1, juce::roundToInt(mouse.x)), juce::jlimit(0, AH - 1, juce::roundToInt(mouse.y)), 0); XFlush(dpy); }
    void button(bool down, int b = 1) { XTestFakeButtonEvent(dpy, (unsigned) b, down, 0); XFlush(dpy); }
    void start() { wav.clear(); frames = 0; out = popen(("ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgr0 -s 1920x1080 -r 30 -i - -c:v libx264 -crf 19 -preset veryfast -pix_fmt yuv420p -g 60 -video_track_timescale 15360 " + dir.getChildFile(name + ".tmp.mp4").getFullPathName()).toRawUTF8(), "w"); }
    void caption(const String& t) { strip = juce::Image(juce::Image::RGB, W, H - AH, true, juce::SoftwareImageType()); juce::Graphics g(strip); g.fillAll(juce::Colour(0xff0c0f11)); g.setColour(look::copper); g.fillRect(0, 0, W, 2); g.setFont(look::font(25, true)); g.drawFittedText(chapter, 36, 10, 300, 100, juce::Justification::centredLeft, 2, 1); if (chapter.isNotEmpty()) { g.setColour(look::line); g.fillRect(358, 26, 2, 68); } g.setColour(look::ink); g.setFont(look::font(34)); g.drawFittedText(t, 390, 6, W - 430, 108, juce::Justification::centredLeft, 2, .8f); }
    // Draws onto the finished frame, alpha blended.
    void blend(int x, int y, juce::Colour c, float a) { if (x < 0 || y < 0 || x >= W || y >= AH) return; auto* p = &fb[(size_t) (y * W + x) * 4]; const float k = a * c.getFloatAlpha(); p[0] = (uint8_t) (p[0] + k * (c.getBlue() - p[0])); p[1] = (uint8_t) (p[1] + k * (c.getGreen() - p[1])); p[2] = (uint8_t) (p[2] + k * (c.getRed() - p[2])); }
    Pt onScreen(Pt p) const { return { (p.x - cam.getX()) * (float) W / cam.getWidth(), (p.y - cam.getY()) * (float) AH / cam.getHeight() }; }
    void compose() {
        XShmGetImage(dpy, DefaultRootWindow(dpy), img, 0, 0, AllPlanes); const auto* src = (const uint8_t*) img->data;
        if (cam.getWidth() > W - .5f) std::memcpy(fb.data(), src, (size_t) W * AH * 4);
        else { const float sx = cam.getWidth() / W, sy = cam.getHeight() / AH; static std::vector<int> xi((size_t) W), xf((size_t) W); for (int x = 0; x < W; ++x) { const float u = juce::jlimit(0.f, W - 1.01f, cam.getX() + ((float) x + .5f) * sx - .5f); xi[(size_t) x] = (int) u; xf[(size_t) x] = (int) ((u - (float) (int) u) * 256); }
            for (int y = 0; y < AH; ++y) { const float v = juce::jlimit(0.f, AH - 1.01f, cam.getY() + ((float) y + .5f) * sy - .5f); const int yi = (int) v, yf = (int) ((v - (float) yi) * 256); const uint8_t* a = src + yi * W * 4, *b = a + W * 4; uint8_t* o = &fb[(size_t) y * W * 4]; for (int x = 0; x < W; ++x, o += 4) { const int i = xi[(size_t) x] * 4, f = xf[(size_t) x]; for (int c = 0; c < 3; ++c) { const int t = a[i + c] * (256 - f) + a[i + 4 + c] * f, w = b[i + c] * (256 - f) + b[i + 4 + c] * f; o[c] = (uint8_t) ((t * (256 - yf) + w * yf) >> 16); } } } }
        boxA += ((boxOn ? 1.f : 0.f) - boxA) * .25f; if (boxA > .02f) { auto a = onScreen(boxR.getTopLeft()), b = onScreen(boxR.getBottomRight()); Rc r(a, b); r = r.expanded(5); const float rad = 12; for (int y = (int) r.getY() - 8; y < r.getBottom() + 8; ++y) for (int x = (int) r.getX() - 8; x < r.getRight() + 8; ++x) { if (x > r.getX() + 14 && x < r.getRight() - 14 && y > r.getY() + 14 && y < r.getBottom() - 14) { x = (int) r.getRight() - 14; continue; } const float qx = std::abs((float) x + .5f - r.getCentreX()) - r.getWidth() / 2 + rad, qy = std::abs((float) y + .5f - r.getCentreY()) - r.getHeight() / 2 + rad; const float d = std::hypot(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - rad, k = juce::jlimit(0.f, 1.f, 3.f - std::abs(d)); if (k > 0) blend(x, y, look::glow, k * boxA); } }
        stillA += ((wantStill ? 1.f : 0.f) - stillA) * .22f; if (stillA < .01f && ! wantStill) stillA = 0; if (stillA > 0 && still.isValid()) { const juce::Image::BitmapData d(still, juce::Image::BitmapData::readOnly); const int a = juce::roundToInt(std::min(1.f, stillA > .985f ? 1.f : stillA) * 256); for (int y = 0; y < AH; ++y) { const uint8_t* s = d.getLinePointer(y); uint8_t* o = &fb[(size_t) y * W * 4]; for (int x = 0; x < W; ++x, s += d.pixelStride, o += 4) for (int c = 0; c < 3; ++c) o[c] = (uint8_t) (o[c] + (((s[c] - o[c]) * a) >> 8)); } }
        const auto c = onScreen(mouse); if (ripple < 14) { const float r = 12 + (float) ripple * 3.2f, a = 1 - (float) ripple / 14; for (int y = -60; y <= 60; ++y) for (int x = -60; x <= 60; ++x) { const float d = std::abs(std::hypot((float) x, (float) y) - r), k = juce::jlimit(0.f, 1.f, 3.2f - d); if (k > 0) blend((int) c.x + x, (int) c.y + y, look::glow, k * a); } } ++ripple;
        const float ca = cursorA * (1 - stillA); if (ca > .02f) { const juce::Image::BitmapData d(cursor, juce::Image::BitmapData::readOnly); for (int y = 0; y < 60; ++y) for (int x = 0; x < 48; ++x) { const auto q = d.getPixelColour(x, y); if (q.getAlpha()) blend((int) c.x - 4 + x, (int) c.y - 3 + y, q, ca); } }
        const juce::Image::BitmapData d(strip, juce::Image::BitmapData::readOnly); for (int y = 0; y < H - AH; ++y) { const uint8_t* s = d.getLinePointer(y); uint8_t* o = &fb[(size_t) (AH + y) * W * 4]; for (int x = 0; x < W; ++x, s += d.pixelStride, o += 4) { o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; } }
    }
    void frame() {
        videoMs += (frames % 3 == 0 ? 34 : 33); for (int b = 0; b < SR / FPS / 320; ++b) { ab.clear(); for (int i = 0; i < 320 && inPos < in.size(); ++i) ab.setSample(0, i, in[inPos++]); proc.processBlock(ab, mb); for (int i = 0; i < 320; ++i) { wav.push_back(ab.getSample(0, i)); wav.push_back(ab.getSample(1, i)); } }
        if (ed->tuner.isVisible()) ed->tuner.tick(); pump(9); if (! shots) { compose(); if (fwrite(fb.data(), 1, fb.size(), out) != fb.size()) { fprintf(stderr, "encoder stopped\n"); std::exit(3); } } ++frames;
    }
    // ---- the script's vocabulary
    void wait(double s) { for (int i = 0, n = juce::roundToInt(s * FPS); i < n; ++i) frame(); }
    static float ease(float t) { return t * t * (3 - 2 * t); }
    void to(Pt p, double s = .8) { const auto a = mouse; const int n = shots ? 2 : std::max(2, juce::roundToInt(s * FPS)); for (int i = 1; i <= n; ++i) { mouse = a + (p - a) * ease((float) i / (float) n); moveMouse(); frame(); } }
    void click(int b = 1) { ripple = 0; button(true, b); wait(.1); button(false, b); wait(.2); }
    void dbl() { for (int i = 0; i < 2; ++i) { ripple = 0; button(true); XSync(dpy, False); pump(25); button(false); XSync(dpy, False); pump(25); } wait(.2); }
    void drag(Pt b, double s = 1.4, double hold = .25) { ripple = 0; button(true); wait(.15); to(b, s); wait(hold); button(false); wait(.25); }
    void type(const char* t) { for (; *t; ++t) { const KeySym k = XStringToKeysym(*t == '.' ? "period" : *t == '\n' ? "Return" : std::string(1, *t).c_str()); const auto c = XKeysymToKeycode(dpy, k); XTestFakeKeyEvent(dpy, c, 1, 0); XTestFakeKeyEvent(dpy, c, 0, 0); XFlush(dpy); wait(.12); } }
    void key(const char* n) { const auto c = XKeysymToKeycode(dpy, XStringToKeysym(n)); XTestFakeKeyEvent(dpy, c, 1, 0); wait(.05); XTestFakeKeyEvent(dpy, c, 0, 0); XFlush(dpy); wait(.1); }
    void say(const char* text, const char* = nullptr) { sync(); auto i = lines.find(text); if (i == lines.end()) { if (! lines.empty()) fprintf(stderr, "no narration for: %s\n", text); } const double d = i == lines.end() ? 3 : i->second.secs; if (i != lines.end()) voiceLog << String((double) frames / FPS, 4) << "\t" << i->second.wav << "\t" << String(d, 3) << "\t" << text << "\n"; caption(text); voiceEnd = frames + juce::roundToInt(d * FPS); }
    void sync(double gap = .3) { while (frames < voiceEnd) { frame(); if (shots) break; } if (voiceEnd > 0) wait(gap); voiceEnd = 0; }
    void at(double s) { while (voiceEnd > 0 && ! shots && s > 0) { frame(); s -= 1. / FPS; } }
    void play(int kind, double s, double drop = 0) { auto r = riff(kind, SR, s, drop); { float m = 0; for (float v : r) m = std::max(m, std::abs(v)); if (m > .9f) for (auto& v : r) v *= .9f / m; } for (size_t i = 0; i < SR / 10 && i < r.size(); ++i) r[r.size() - 1 - i] *= (float) i / (SR / 10.f); in = std::move(r); inPos = 0; }
    void pluck(double midi, double len, float v = .8f) { Guitar g(SR, len); g.pluck(.02, midi, len - .05, v); in = std::move(g.out); inPos = 0; }
    void hush() { const size_t n = std::min(in.size() - std::min(inPos, in.size()), (size_t) SR / 8); for (size_t i = 0; i < n; ++i) in[inPos + i] *= 1 - (float) i / (float) n; in.resize(std::min(in.size(), inPos + n)); }
    void listen(double tail = .8) { while (inPos < in.size() && ! shots) frame(); wait(tail); }
    void box(Rc r) { boxR = r; boxOn = true; } void nobox() { boxOn = false; }
    void zoom(Rc r, double s = 1) { const float k = std::max({ r.getWidth() / W, r.getHeight() / AH, .5f }); Rc t = Rc((float) W * k, (float) AH * k).withCentre(r.getCentre()); t.setPosition(juce::jlimit(0.f, W - t.getWidth(), t.getX()), juce::jlimit(0.f, AH - t.getHeight(), t.getY())); const auto a = cam; const int n = shots ? 1 : juce::roundToInt(s * FPS); for (int i = 1; i <= n; ++i) { const float e = ease((float) i / (float) n); cam = Rc(a.getX() + (t.getX() - a.getX()) * e, a.getY() + (t.getY() - a.getY()) * e, a.getWidth() + (t.getWidth() - a.getWidth()) * e, a.getHeight() + (t.getHeight() - a.getHeight()) * e); frame(); } }
    void wide(double s = .9) { zoom({ 0, 0, (float) W, (float) AH }, s); cam = { 0, 0, (float) W, (float) AH }; }
    // ---- finding things
    Rc area(const juce::Component& c) const { return ed->getLocalArea(&c, c.getLocalBounds()).toFloat() * S; } Rc area(const juce::Component& c, juce::Rectangle<int> r) const { return ed->getLocalArea(&c, r).toFloat() * S; }
    juce::Component* find(juce::Component& root, const std::function<bool(juce::Component&)>& f) { for (auto* c : root.getChildren()) if (c->isVisible()) { if (f(*c)) return c; if (auto* q = find(*c, f)) return q; } return nullptr; }
    Rc btn(const String& t) { auto* c = find(*ed, [&](juce::Component& q) { auto* b = dynamic_cast<juce::Button*>(&q); return b && b->getButtonText() == t; }); if (! c) { fprintf(stderr, "%s: no button %s\n", name.toRawUTF8(), t.toRawUTF8()); return {}; } return area(*c); }
    void press(const String& t, double s = .8) { to(btn(t).getCentre(), s); click(); }
    juce::Slider* knob(const String& t) { for (auto& k : ed->knobs.ks) if (k.s && k.l && k.l->getText() == t) return k.s.get(); fprintf(stderr, "%s: no knob %s\n", name.toRawUTF8(), t.toRawUTF8()); return nullptr; }
    void turn(const String& t, float dy, double s = 1.2) { if (auto* k = knob(t)) { auto r = area(*k); to({ r.getCentreX(), r.getY() + r.getHeight() * .38f }); drag(mouse.translated(0, -dy * S), s, .1); } }
    Rc card(int i) { return ed->card(i).toFloat() * S; } int chainPos(int page) { const auto o = proc.rig().chain(); for (int i = 0; i < (int) o.size(); ++i) if (o[(size_t) i] == page) return i; return 0; }
    Rc part(const String& n) { const auto* c = ed->view.circuitNow(); for (auto& p : c->parts) if (String(p.name) == n) { const auto b = ed->view.bounds(p); return area(ed->view, Rc(ed->view.toScreen(b.getTopLeft()), ed->view.toScreen(b.getBottomRight())).toNearestInt()); } fprintf(stderr, "%s: no part %s\n", name.toRawUTF8(), n.toRawUTF8()); return {}; }
    Rc listRow(juce::ListBox& l, int i) { l.scrollToEnsureRowIsOnscreen(i); return area(l, l.getRowPosition(i, true)); }
    Rc paletteRow(const String& t) { auto& p = ed->palette; for (int i = 0; i < (int) p.shown.size(); ++i) if (p.shown[(size_t) i].type == Palette::part && p.shown[(size_t) i].text == t) return listRow(p.list, i); fprintf(stderr, "%s: no palette row %s\n", name.toRawUTF8(), t.toRawUTF8()); return {}; }
    void preset(const String& n) { for (auto& p : presets()) if (p.name == n) { applyPreset(proc, p); ed->structure = {}; ed->page = 0; ed->syncAll(); ed->show(0); ed->view.zoomToFit(); pump(900); for (int i = 0; i < 40; ++i) { ab.clear(); proc.processBlock(ab, mb); } pump(200); return; } fprintf(stderr, "no preset %s\n", n.toRawUTF8()); }
    // Menu items are separate windows: find the row with this text under any open menu.
    Rc menuItem(const String& t) { pump(60); for (int i = juce::Desktop::getInstance().getNumComponents(); --i >= 0;) { auto* w = juce::Desktop::getInstance().getComponent(i); if (w == ed.get() || ! w->isVisible()) continue; if (auto* c = find(*w, [&](juce::Component& q) { auto* h = q.getAccessibilityHandler(); return h && h->getRole() == juce::AccessibilityRole::menuItem && h->getTitle() == t; })) return (c->getScreenBounds().toFloat()) * S; } fprintf(stderr, "%s: no menu item %s\n", name.toRawUTF8(), t.toRawUTF8()); return {}; }
    void menu(const String& t, bool sub = false) { const auto r = menuItem(t); if (sub) { to({ r.getX() + 60, r.getCentreY() }, .5); click(); wait(.35); } else { to({ std::min(r.getCentreX(), r.getX() + 180), mouse.y }, .3); to({ mouse.x, r.getCentreY() }, .5); wait(.15); to({ mouse.x, menuItem(t).getCentreY() }, .15); click(); } wait(.2); }
    void picture(const juce::Image& i) { still = juce::Image(juce::Image::RGB, W, AH, true, juce::SoftwareImageType()); juce::Graphics g(still); g.drawImage(i, 0, 0, W, AH, 0, 0, i.getWidth(), i.getHeight()); }
    void title(int n, const String& a, const String& b) { still = juce::Image(juce::Image::RGB, W, AH, true, juce::SoftwareImageType()); juce::Graphics g(still); auto bg = juce::ImageFileFormat::loadFrom(Art::backdrop_jpg, (size_t) Art::backdrop_jpgSize); g.drawImage(bg, Rc(0, 0, W, AH), juce::RectanglePlacement::fillDestination); g.setColour(look::bench.withAlpha(.68f)); g.fillAll(); g.setColour(look::copper); g.setFont(look::font(150, true)); if (n) g.drawText(String(n), 0, 230, W, 170, juce::Justification::centred); g.setColour(look::ink); g.setFont(look::font(92, true)); g.drawText(a, 0, n ? 420 : 560, W, 110, juce::Justification::centred); g.setColour(look::dim); g.setFont(look::font(42)); g.drawText(b, 0, n ? 540 : 680, W, 60, juce::Justification::centred);
        if (! n) { auto ic = juce::ImageFileFormat::loadFrom(juce::File(juce::String(__FILE__)).getParentDirectory().getSiblingFile("app/icon/icon.png")); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(ic, Rc(W / 2 - 190, 130, 380, 380), juce::RectanglePlacement::centred); } }
    void chapterCard(int n, const String& a, const String& b) { chapter = a; caption({}); title(n, a, b); wantStill = true; stillA = 1; wait(1.7); wantStill = false; wait(.4); }
    void snap(const String& n, Rc r = { 0, 0, (float) W, (float) AH }) { if (! shots) return; const auto keep = cursorA; cursorA = 0; boxA = 0; boxOn = false; cam = { 0, 0, (float) W, (float) AH }; ripple = 99; pump(250); compose(); cursorA = keep; auto q = r.toNearestInt().getIntersection({ 0, 0, W, AH }); juce::Image o(juce::Image::RGB, q.getWidth(), q.getHeight(), false, juce::SoftwareImageType()); { juce::Image::BitmapData d(o, juce::Image::BitmapData::writeOnly); for (int y = 0; y < q.getHeight(); ++y) for (int x = 0; x < q.getWidth(); ++x) { const auto* p = &fb[(size_t) ((y + q.getY()) * W + x + q.getX()) * 4]; d.setPixelColour(x, y, juce::Colour(p[2], p[1], p[0])); } } auto f = dir.getChildFile(n + ".png"); f.deleteFile(); juce::FileOutputStream s(f); juce::PNGImageFormat().writeImageToStream(o, s); }
    void finish() { sync(); wait(.3); const int rc = pclose(out); if (rc) { fprintf(stderr, "ffmpeg failed\n"); std::exit(4); } dir.getChildFile(name + ".tmp.mp4").moveFileTo(dir.getChildFile(name + ".mp4")); dir.getChildFile(name + ".f32").replaceWithData(wav.data(), wav.size() * 4); dir.getChildFile(name + ".voice").replaceWithText(voiceLog); printf("%s: %.1f s, unsolved %ld\n", name.toRawUTF8(), (double) frames / FPS, proc.unsolved()); }
};
#include "film_script.h"
int main(int argc, char** argv) {
    if (argc < 4) return 1; juce::ScopedJuceInitialiser_GUI gui; const juce::File d(argv[2]); d.createDirectory(); auto& all = scenes(); auto i = all.find(argv[1]); if (i == all.end()) { for (auto& s : all) puts(s.first.toRawUTF8()); return 2; }
    if (String(argv[1]) == "s00" || String(argv[1]) == "s03" || String(argv[1]) == "s06" || String(argv[1]) == "shotsgear") S = 1.25f;
    Film f(d, argv[1], juce::File(argv[3])); if (String(argv[1]).startsWith("shots")) { f.shots = true; i->second(f); return 0; } f.start(); i->second(f); f.finish(); return 0;
}
