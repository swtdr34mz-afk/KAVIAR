/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PEQUOD) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
using namespace kv_ui; using namespace kvp; using juce::Colour;

/* the layout is that of tools/design/front.py */
namespace {
const Colour AMBER(0xffecbe7a), INK(0xfff3d9ae), GLOW(0xffff8a2c);      /* gold for what is printed, one light for what shines */
constexpr int YK = 832; constexpr float CAP = 38.6f, RING = 63.5f;
int col(int i) { return juce::roundToInt(137.5 + 175.0 * i); }
const juce::Rectangle<int> WINDOW(50, 44, 1400, 576), DISPLAY(1143, 673, 290, 36), PREV(1143, 673, 38, 36), NEXT(1395, 673, 38, 36), SAVE(1343, 673, 54, 36), NAME(1181, 673, 162, 36);
}

Control::Control(Panel &p, int pr) : param(pr), panel(p) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { return juce::Point<float>((float)x, (float)y).getDistanceFrom({ SIZE * 0.5f, SIZE * 0.5f }) < 71.0f; }
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = drawn = pr->getValue(), c = SIZE * 0.5f, a0 = juce::degreesToRadians(-135.0f), a1 = a0 + n * juce::degreesToRadians(270.0f);
    if (n > 0.002f) {
        juce::Path p; p.addCentredArc(c, c, RING, RING, 0, a0, a1, true); auto line = [&](float w, Colour k) { g.setColour(k); g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
        for (int i = 0; i < 5; i++) line(17.0f - 2.6f * (float)i, GLOW.withAlpha(0.045f)); line(4.4f, Colour(0xffd9691a)); line(3.0f, Colour(0xfff58c34)); line(1.3f, Colour(0xffffb873)); }
    if (const auto &caps = panel.look().cap; param < (int)caps.size()) {
        const auto &im = caps[(size_t)param]; const float s = 2 * (CAP + 1) / (float)im.getWidth(); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImageTransformed(im, juce::AffineTransform::translation(-0.5f * (float)im.getWidth(), -0.5f * (float)im.getHeight()).scaled(s).rotated((n - 0.5f) * juce::degreesToRadians(270.0f)).translated(c, c)); }
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(AMBER); g.drawEllipse(c - 74, c - 74, 148, 148, 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; swtd::gestureBegin(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; swtd::gestureEnd(panel.proc.param(param)); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}


/* ---- the flute. three pictures: all keys closed, all open, all open with the breath in them; every key takes its own mixture */
/* which keys stand open for a note, by a flute player's real fingers (Boehm). C1 closes everything; the end of the tube stays open */
void Flute::fingers(int note, bool open[stage::KEYS])
{
    bool c[14] {}; c[7] = c[11] = true; for (int i = 0; i < stage::KEYS; i++) open[i] = false; if (note < 0) return;
    const int up = note - 24, s = ((up % 12) + 12) % 12; const bool low = up < 12; auto down = [&](std::initializer_list<int> l) { for (int i : l) c[i] = true; };
    c[11] = false; if (s == 0 && !low) down({ 3 }); else if (s != 1 || low) down({ 3 });
    if (s <= 10 && (s > 1 || low)) down({ 4 }); if (s <= 9 && (s > 1 || low)) down({ 5 }); if (s <= 8 && (s > 1 || low)) down({ 6 }); if (s == 8) c[7] = false;
    if (s == 6) down({ 10 }); if (s <= 5 && (s > 1 || low)) down({ 8 }); if (s <= 4 && (s > 1 || low)) down({ 9 }); if (s <= 3 && (s > 1 || low)) down({ 10 });
    if (s == 2 || (s < 2 && low)) c[11] = true; if (low && s <= 1) down({ 12 }); if (up >= 24) c[4] = !c[4];
    for (int i = 0; i < stage::KEYS; i++) open[i] = !c[i + 3];
}
Flute::Flute(Panel &p) : panel(p)
{
    setOpaque(true); setInterceptsMouseClicks(true, false);
    for (int i = 0; i < 256; i++) { const float a = (float)i / 255; const float al = juce::jmin(1.0f, 1.05f * std::pow(a, 0.80f)), r = 214 * std::pow(a, 0.10f), gr = 92 * std::pow(a, 0.55f), b = 14 * a; shade[i] = juce::PixelARGB((uint8_t)(al * 255), (uint8_t)(al * r), (uint8_t)(al * gr), (uint8_t)(al * b)).getNativeARGB(); }
    glow = juce::Image(juce::Image::ARGB, WW, WH, true, juce::SoftwareImageType());
    const auto m = pics::unpack(pics::load("water_png")); constexpr float TA = juce::MathConstants<float>::twoPi;
    for (int y = 0; y < WH; y++) for (int x = 0; x < WW; x++) {      /* every pixel of water: how far it lies from the spring, seen through the camera */
        const int v = m.p[(size_t)((y * m.w + x) * 3)]; if (v < 4) continue;
        const float X = ((float)x + 0.5f) * 2, Y = ((float)y + 0.5f) * 2, rx = stage::RAY[0] * X + stage::RAY[1] * Y + stage::RAY[2], ry = stage::RAY[3] * X + stage::RAY[4] * Y + stage::RAY[5], rz = stage::RAY[7] * Y + stage::RAY[8], t = -stage::EYE[2] / rz;
        const float dx = stage::EYE[0] + rx * t - stage::SPRING[0], dy = stage::EYE[1] + ry * t - stage::SPRING[1], q = std::sqrt(dx * dx + dy * dy), th = std::atan2(dy, dx), far = std::exp(-0.30f * q) * (0.72f + 0.28f * std::sin(2 * th + q * 0.9f + 1)) * juce::jmin(1.0f, q / 0.6f);
        if (far < 0.02f) continue; water.push_back({ y * WW + x, q / 2.2f * 30.0f, far, (0.16f * std::sin(3 * th + q * 0.7f)) / TA, (uint8_t)v }); }
}
void Flute::fit(int w, int h)
{
    pics::each(3, [&](int i) { (i == 0 ? closed : i == 1 ? open : lit) = pics::sized(i == 0 ? "closed_jpg" : i == 1 ? "open_jpg" : "lit_jpg", w, h); });
    const float k = (float)w / 1400; colKey.assign((size_t)w, 0); colMix.assign((size_t)w, 0);
    for (int x = 0; x < w; x++) { const float X = ((float)x + 0.5f) / k; int i = 0; while (i < stage::KEYS - 1 && X > stage::EDGE[i + 1] + 7) i++; colKey[(size_t)x] = (uint8_t)i; if (i < stage::KEYS - 1) colMix[(size_t)x] = (uint8_t)juce::jlimit(0.0f, 255.0f, 255 * (X - stage::EDGE[i + 1] + 7) / 14); }
    scene = juce::Image(juce::Image::RGB, w, h, false, juce::SoftwareImageType()); screen = juce::Image(juce::Image::ARGB, w, h, true, juce::NativeImageType()); tiles.clear();
    for (int y = 0; y < h; y += 96) for (int x = 0; x < w; x += 200) tiles.push_back(juce::Rectangle<int>(x, y, 200, 96).getIntersection(scene.getBounds()));
    mix(scene.getBounds()); repaint();
}
void Flute::mix(juce::Rectangle<int> q)
{
    if (!scene.isValid()) return; const int w = scene.getWidth(), head = stage::HEAD * w / 1400; const float L = std::pow(light, 1.3f);
    int o[stage::KEYS]; for (int i = 0; i < stage::KEYS; i++) { const float x = lift[i]; o[i] = juce::roundToInt(256 * x * x * (3 - 2 * x)); }
    const int left = (int)(stage::EDGE[0] * (float)w / 1400), full = juce::roundToInt(256 * L);
    { juce::Image::BitmapData d(scene, juce::Image::BitmapData::readWrite);
      for (int y = q.getY(); y < q.getBottom(); y++) { const size_t at = (size_t)(y * w + q.getX()) * 3; const uint8_t *a = &closed.p[at], *b = &open.p[at], *c = &lit.p[at];
        for (int x = q.getX(); x < q.getRight(); x++, a += 3, b += 3, c += 3) { int k, l; if (y < head) { k = 256; l = full; } else if (x < left) { k = 0; l = 0; } else { const int i = colKey[(size_t)x], m = colMix[(size_t)x]; k = m ? (o[i] * (255 - m) + o[i + 1] * m) / 255 : o[i]; l = (k * full) >> 8; }
            uint8_t v[3]; for (int j = 0; j < 3; j++) v[j] = (uint8_t)juce::jlimit(0, 255, a[j] + (((b[j] - a[j]) * k + (c[j] - b[j]) * l) >> 8)); ((juce::PixelRGB *)d.getPixelPointer(x, y))->setARGB(255, v[0], v[1], v[2]); } } }
    /* the changed fields go to the screen's kind of picture, pixel on pixel; the window is then drawn as ONE picture: fields side by side show their edges at a size between two pixels */
    juce::Graphics g(screen); for (auto &t : tiles) if (t.intersects(q)) g.drawImageAt(pics::finished(scene.getClippedImage(t).createCopy()), t.getX(), t.getY());
}
/* the water: what left the spring a while ago is now this far away. A deep note swings slowly and draws long waves */
void Flute::rings()
{
    juce::Image::BitmapData d(glow, juce::Image::BitmapData::readWrite); auto *p = (uint32_t *)d.data; const int row = d.lineStride / 4; constexpr float TA = juce::MathConstants<float>::twoPi; strongest = 0;
    for (const auto &w : water) { const int n = (int)w.late; uint32_t &o = p[w.at / WW * row + w.at % WW]; if (n >= PAST - 2) { o = 0; continue; } const float f = w.late - (float)n; const int i = (now - n + PAST) % PAST, j = (i - 1 + PAST) % PAST; const float a = air[i] + (air[j] - air[i]) * f; if (a < 0.004f) { o = 0; continue; }
        float x = past[i] + (past[j] - past[i]) * f - w.skew; x -= std::floor(x); x = std::abs(x * 2 - 1); x = x * x * (3 - 2 * x); const float v = a * x * x * x * w.far; (void)TA; strongest = juce::jmax(strongest, v);
        const uint32_t s = shade[juce::jlimit(0, 255, (int)(v * 255))]; const uint32_t m = w.mask + (w.mask >> 7); o = m >= 256 ? s : ((((s & 0xff00ffu) * m) >> 8) & 0xff00ffu) | ((((s >> 8) & 0xff00ffu) * m) & 0xff00ff00u); }
}
void Flute::step(float dt)
{
    due += dt; if (due < 0.030f) return; const float t = juce::jmin(0.1f, due); due = 0;
    const int note = panel.proc.fingered(); const float b = panel.proc.blown(); bool want[stage::KEYS]; fingers(note, want); if (!scene.isValid()) return;
    light += (b - light) * juce::jmin(1.0f, t * 14); if (light < 0.003f && b < 0.001f) light = 0; const bool lightMoved = std::abs(light - mixedLight) > 0.012f || (light == 0 && mixedLight != 0); const float k = (float)scene.getWidth() / 1400; juce::Rectangle<int> dirty;
    for (int i = 0; i < stage::KEYS; i++) { lift[i] = juce::jlimit(0.0f, 1.0f, lift[i] + (want[i] ? 1 : -1) * t * 11); if (lift[i] != mixedLift[i] || (lightMoved && lift[i] > 0)) { dirty = dirty.getUnion(juce::Rectangle<float>((stage::EDGE[i] - 8) * k, stage::HEAD * k, (stage::EDGE[i + 1] - stage::EDGE[i] + 16) * k, (576 - stage::HEAD) * k).getSmallestIntegerContainer()); mixedLift[i] = lift[i]; } }
    auto put = [&](juce::Rectangle<int> r) { r = r.getIntersection(scene.getBounds()); if (r.isEmpty()) return; mix(r); repaint((r.toFloat() / k).getSmallestIntegerContainer().expanded(1)); };
    if (!dirty.isEmpty()) put(dirty); if (lightMoved) { put(juce::Rectangle<float>(640 * k, 90 * k, 420 * k, (float)(stage::HEAD - 90) * k).getSmallestIntegerContainer()); mixedLight = light; }
    /* the spring: its phase and its strength go into the past, frame by frame (30 a second) */
    now = (now + 1) % PAST; const float pitch = note < 0 ? 36.0f : (float)note; phase += t * juce::jlimit(0.55f, 2.6f, 1.05f * std::exp2((pitch - 36) / 26)); if (phase > 4096) phase -= 4096; past[now] = phase; if (past[now] < past[(now - 1 + PAST) % PAST]) for (float &x : past) if (x > 2048) x -= 4096; air[now] = note < 0 ? 0.0f : juce::jlimit(0.0f, 1.0f, 0.15f + 0.95f * b); air[now] = air[(now - 1 + PAST) % PAST] + (air[now] - air[(now - 1 + PAST) % PAST]) * 0.35f; if (air[now] < 0.003f) air[now] = 0;
    float any = 0; for (float x : air) any = juce::jmax(any, x); if (any > 0 || wet) { rings(); wet = any > 0; repaint(); }
}
void Flute::paint(juce::Graphics &g)
{
    if (!scene.isValid()) { g.fillAll(Colour(0xff030405)); return; }
    const float s = 1400.0f / (float)scene.getWidth(); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
    g.drawImageTransformed(screen, juce::AffineTransform::scale(s));
    if (wet) g.drawImageTransformed(glow, juce::AffineTransform::scale(1400.0f / WW, 576.0f / WH));
}
Panel::Panel(PequodProcessor &p) : proc(p), window(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("BarlowSemiBold_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    window.setBounds(WINDOW); addAndMakeVisible(window);
    for (int i = 0; i < 8; i++) { auto *c = controls.add(new Control(*this, i)); c->setBounds(col(i) - Control::SIZE / 2, YK - Control::SIZE / 2, Control::SIZE, Control::SIZE); addAndMakeVisible(c); }
    addAndMakeVisible(switches.add(new Switch(*this, SAG, { 433, 673, 180, 36 }))); addAndMakeVisible(switches.add(new Switch(*this, TAPE, { 887, 673, 180, 36 })));
    help.withManual(kManual, "PEQUOD"); help.setBounds(276, 677, 28, 28); addAndMakeVisible(help); kofi.setBounds(313, 677, 28, 28); addAndMakeVisible(kofi);
    entry.setBounds(NAME.reduced(2, 2)); entry.setFont(juce::Font(juce::FontOptions(face)).withHeight(20)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", AMBER.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff0d0b09)); entry.setColour(juce::TextEditor::outlineColourId, AMBER.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, AMBER); entry.setColour(juce::TextEditor::textColourId, INK); entry.setColour(juce::TextEditor::highlightColourId, AMBER.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry);
    startTimerHz(60);
}
void Switch::tick() { auto *p = panel.proc.param(param); const bool l = panel.proc.midiLearn.isLearning(p->getParameterIndex()); if (std::abs(p->getValue() - drawn) > 1e-5f || l != learning) { learning = l; repaint(); } }
void Switch::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value) */
    const int k = (juce::roundToInt(panel.proc.value(param)) + 1) % 4; swtd::gestureTouch(this, p); p->setValueNotifyingHost((float)k / 3.0f); if (param == SAG) winsize::keep("sag", k); repaint();
}
void Switch::paint(juce::Graphics &g)
{
    const auto r = getLocalBounds().toFloat(); drawn = panel.proc.param(param)->getValue(); const int k = juce::roundToInt(drawn * 3); const float lit = learning ? 0.5f : k == 0 ? 0.45f : 1.0f;
    g.setGradientFill(juce::ColourGradient(Colour(0xff120e09).brighter(isMouseOver() ? 0.10f : 0.0f), r.getCentreX(), r.getCentreY(), Colour(0xff060504), r.getX(), r.getY(), true)); g.fillRoundedRectangle(r, 4);
    const auto name = r.withTrimmedLeft(14).withWidth(48), val = r.withTrimmedLeft(66).withTrimmedRight(10); const juce::String t = shownAs(param, (float)k);
    g.setFont(juce::Font(juce::FontOptions(panel.face)).withHeight(16).withExtraKerningFactor(0.06f)); g.setColour(AMBER.withAlpha(0.8f)); g.drawText(DEF[param].name, name, juce::Justification::centredLeft, false);
    g.setFont(juce::Font(juce::FontOptions(panel.face)).withHeight(21).withExtraKerningFactor(0.06f));
    if (k > 0) for (int i = 0; i < 8; i++) { const float a = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(AMBER.withAlpha(0.055f)); g.drawText(t, val.translated(2.2f * std::cos(a), 2.2f * std::sin(a)), juce::Justification::centredRight, false); }
    g.setColour(INK.withMultipliedAlpha(lit)); g.drawText(t, val, juce::Justification::centredRight, false);
    { juce::Graphics::ScopedSaveState s(g); juce::Path c; c.addRoundedRectangle(r, 4); g.reduceClipRegion(c); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.09f), r.getX() + 40, r.getY(), juce::Colours::transparentWhite, r.getX() + 62, r.getBottom() + 6, false)); g.fillRect(r); }
}
/* a section: the knobs under its name, the name itself is the click */
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v;
    for (auto q : { std::pair<int, int> { 0, 2 }, { 3, 5 }, { 6, 6 }, { 7, 7 } }) { const float a = (float)col(q.first) - 84, b = (float)col(q.second) + 84; v.push_back({ { a, 720, b - a, 218 }, juce::Rectangle<float>(a, 721, b - a, 28).withSizeKeepingCentre(q.first < 6 ? 130.0f : 90.0f, 28) }); }
    return v;
}
void Panel::fit(double s, double near)
{
    auto at = [s](int v) { return juce::jmax(1, juce::roundToInt(v * s)); }; bool changed = zoomed != (near > 0); zoomed = near > 0; near = juce::jmin(near, 2.0);
    if (std::abs(s - plain.px) > 1e-4) { window.fit(at(WINDOW.getWidth()), at(WINDOW.getHeight())); make(plain, s); changed = true; }
    if (zoomed && near <= s) near = s;
    if (zoomed && std::abs(near - closer.px) > 1e-4) { make(closer, near); changed = true; }
    if (changed) repaint();
}
void Panel::make(Look &l, double s)
{
    auto at = [s](int v) { return juce::jmax(1, juce::roundToInt(v * s)); }; l.px = s; const auto whole = pics::unpack(pics::load("panel_jpg"));
    { pics::Rgb b; b.w = at(W); b.h = at(H); b.p.resize((size_t)(b.w * b.h * 3)); pics::scale(whole.p.data(), whole.w, whole.h, whole.w * 3, b.p.data(), b.w, b.h, 3); l.back = pics::finished(pics::image(b)); }
    /* the maker's name, halved step by step: no stairs on its edges */
    { auto t = pics::load("swtdr34mztag_png"); const double k = juce::jmin(180.0 / t.getWidth(), 24.0 / t.getHeight()) * s; const int tw = juce::jmax(1, juce::roundToInt(t.getWidth() * k)), th = juce::jmax(1, juce::roundToInt(t.getHeight() * k)); while (t.getWidth() > 2 * tw) t = t.rescaled(t.getWidth() / 2, t.getHeight() / 2, juce::Graphics::mediumResamplingQuality); l.tag = pics::finished(t.rescaled(tw, th, juce::Graphics::highResamplingQuality)); }
    /* the caps, cut out of the front with their gold line, to be turned */
    l.cap.clear(); const float k = (float)whole.w / W, r = CAP * k; const int half = (int)std::ceil((CAP + 1) * k), n = 2 * half, to = juce::jmax(8, juce::roundToInt(2 * (CAP + 1) * s));
    for (int i = 0; i < 8; i++) { std::vector<uint8_t> t((size_t)(n * n * 4)), o((size_t)(to * to * 4)); const float cx = (137.5f + 175.0f * (float)i) * k, cy = (float)YK * k;
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const float dx = (float)x + 0.5f - (float)half, dy = (float)y + 0.5f - (float)half, a = juce::jlimit(0.0f, 1.0f, (r - std::sqrt(dx * dx + dy * dy)) / (1.2f * k) + 0.5f); const float px = cx + dx - 0.5f, py = cy + dy - 0.5f; const int ix = (int)px, iy = (int)py; const float fx = px - (float)ix, fy = py - (float)iy; uint8_t *q = &t[(size_t)((y * n + x) * 4)];
            for (int c = 0; c < 3; c++) { auto P = [&](int u, int v) { return (float)whole.p[(size_t)((juce::jlimit(0, whole.h - 1, iy + v) * whole.w + juce::jlimit(0, whole.w - 1, ix + u)) * 3 + c)]; }; q[c] = (uint8_t)(a * ((P(0, 0) * (1 - fx) + P(1, 0) * fx) * (1 - fy) + (P(0, 1) * (1 - fx) + P(1, 1) * fx) * fy)); } q[3] = (uint8_t)(a * 255); }
        pics::scale(t.data(), n, n, n * 4, o.data(), to, to, 4); juce::Image im(juce::Image::ARGB, to, to, true, juce::SoftwareImageType());
        { juce::Image::BitmapData b(im, juce::Image::BitmapData::writeOnly); const uint8_t *c = o.data(); for (int y = 0; y < to; y++) for (int x = 0; x < to; x++, c += 4) ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB(c[3], juce::jmin(c[0], c[3]), juce::jmin(c[1], c[3]), juce::jmin(c[2], c[3])); }
        l.cap.push_back(pics::finished(im)); }
}
void Panel::paint(juce::Graphics &g)
{
    if (const auto &back = look().back; back.isValid()) g.drawImage(back, getLocalBounds().toFloat()); else g.fillAll(Colour(0xff0b0a0a));
    if (const auto &t = look().tag; t.isValid()) { g.setOpacity(0.92f); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(t, juce::Rectangle<float>(80, 679, 180, 24), juce::RectanglePlacement::centred); g.setOpacity(1.0f); }
    const auto r = DISPLAY.toFloat();
    const juce::String t = shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName();
    { auto f = juce::Font(juce::FontOptions(face)).withHeight(21).withExtraKerningFactor(0.06f); const float w = juce::GlyphArrangement::getStringWidth(f, t), room = (float)NAME.getWidth() - 8; if (w > room) f = f.withHeight(juce::jmax(12.0f, 21 * room / w)); g.setFont(f); }
    for (int i = 0; i < 8; i++) { const float a = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(AMBER.withAlpha(0.055f)); g.drawText(t, NAME.toFloat().translated(2.2f * std::cos(a), 2.2f * std::sin(a)), juce::Justification::centred, false); }
    g.setColour(INK); g.drawText(t, NAME, juce::Justification::centred, false);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 4, c.y - 7, c.x - d * 4, c.y + 7, c.x + d * 7, c.y); g.setColour(AMBER.withAlpha(0.9f)); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1);
    g.setColour(AMBER.withAlpha(0.8f)); g.setFont(juce::Font(juce::FontOptions(face)).withHeight(14).withExtraKerningFactor(0.06f)); g.drawText(entry.isVisible() ? "OK" : "SAVE", SAVE, juce::Justification::centred, false); g.drawRoundedRectangle(SAVE.toFloat().withSizeKeepingCentre(46, 20), 4, 1.0f);
    { juce::Graphics::ScopedSaveState s(g); juce::Path c; c.addRoundedRectangle(r, 4); g.reduceClipRegion(c); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.10f), r.getX() + 60, r.getY(), juce::Colours::transparentWhite, r.getX() + 90, r.getBottom() + 6, false)); g.fillRect(r); }
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY);
    if (keep) { note = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; }
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, MPE_, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder"); m.addSeparator(); m.addItem(MPE_, "MPE (bend 48)", true, proc.value(MPE) > 0.5f);
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]);
        else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY);
        else if (r == ASK) me->askName();
        else if (r == OVER) { me->note = userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"; me->noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; me->repaint(DISPLAY); }
        else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == MPE_) { auto *q = p.param(MPE); swtd::gestureTouch(me.getComponent(), q); q->setValueNotifyingHost(q->getValue() > 0.5f ? 0.0f : 1.0f); me->say(juce::String("MPE   ") + shownAs(MPE, p.value(MPE))); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto at = e.getPosition();
    if (SAVE.contains(at)) { if (entry.isVisible()) done(true); else askName(); }
    else if (PREV.contains(at)) step(-1);
    else if (NEXT.contains(at)) step(1);
    else if (DISPLAY.contains(at)) menu();
    else done(false);
}
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1); const bool over = isMouseOver();
    g.setColour(Colour(0xff0b1012).withAlpha(over ? 1.0f : 0.85f)); g.fillEllipse(c); g.setColour(Colour(0xffecbe7a).withAlpha(over ? 1.0f : 0.8f)); g.drawEllipse(c.reduced(0.6f), 1.2f);
    g.setFont(juce::Font(juce::FontOptions(c.getWidth() * 0.68f, juce::Font::bold))); g.drawText("?", c.translated(0, -0.3f), juce::Justification::centred);
}
void Panel::tick(float dt)
{
    window.step(dt);
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    for (auto *s : switches) s->tick();
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

PequodEditor::PequodEditor(PequodProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, Colour(0xffecbe7a), Colour(0xffecbe7a)), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "pequod", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<kv_ui::Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *s = dynamic_cast<kv_ui::Switch *>(&c)) { f.param = proc.param(s->param); f.label = DEF[s->param].name; }
        else if (&c == &panel.window) f.label = "THE FLUTE";
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("PEQUOD", false);
    if (welcome::pending("PEQUOD")) {
        welcome::Card::Info i; i.plugin = "PEQUOD"; i.title = "Pequod"; i.signature = { "WHALE SONG", "FOG HORN", "ENGINE ROOM" }; i.glow = Colour(0xffecbe7a);
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<PequodEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
PequodEditor::~PequodEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double PequodEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void PequodEditor::timerCallback()      /* also when the window moves to a screen with other pixels */
{
    const double s = wanted(), near = zoom.zoomedSection() < 0 ? 0.0 : s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth());
    if (std::abs(near - nearBefore) < 1e-4) panel.fit(s, near);      /* (under way to a section: wait) */
    nearBefore = near; startTimer(150);
}
void PequodEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
