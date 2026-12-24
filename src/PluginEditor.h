/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (KAVIAR) */
/* One huge contrabass flute over black water: its keys follow the notes, the breath glows out of the open holes, the deep
 * notes draw rings in the water. Below it the front. All parts are rendered 3D models (tools/design), this code moves and lights them. */
#pragma once
#include "PluginProcessor.h"
#include "Pictures.h"
#include "Stage.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace kv_ui {
class Panel;
class Control : public juce::Component      /* a knob: the cap turns as a whole, a thread of light runs to its value */
{
public:
    Control(Panel &p, int param);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    const int param; float drawn = -1;
    static constexpr int SIZE = 164;
private:
    Panel &panel; float start = 0; bool open = false;
};
class Flute : public juce::Component         /* the window */
{
public:
    explicit Flute(Panel &);
    void paint(juce::Graphics &) override;
    void step(float dt);
    void fit(int w, int h);
    static void fingers(int note, bool open[stage::KEYS]);
    float opened(int i) const { return lift[i]; }
    float ripple() const { return strongest; }
private:
    void mix(juce::Rectangle<int>); void rings();
    Panel &panel; pics::Rgb closed, open, lit; std::vector<uint8_t> colKey, colMix;      /* for every column its key and how much of the next one */
    float lift[stage::KEYS] {}, light = 0, mixedLift[stage::KEYS] {}, mixedLight = -1, strongest = 0, due = 0; bool wet = false;
    struct Tile { juce::Rectangle<int> r; juce::Image im; }; std::vector<Tile> tiles; juce::Image scene;
    static constexpr int WW = 700, WH = 288, PAST = 256;
    struct Drop { int at; float late, far, skew; uint8_t mask; }; std::vector<Drop> water; juce::Image glow; float phase = 0, past[PAST] {}, air[PAST] {}; int now = 0; uint32_t shade[256] {};
};
/* SAG and TAPE: a small display on either side of the name, a click goes one further */
class Switch : public juce::Component
{
public:
    Switch(Panel &p, int q, juce::Rectangle<int> r) : param(q), panel(p) { setBounds(r); setTitle(kvp::DEF[q].name); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void paint(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override; void mouseEnter(const juce::MouseEvent &) override { repaint(); } void mouseExit(const juce::MouseEvent &) override { repaint(); }
    void tick();
    const int param;
private:
    Panel &panel; float drawn = -1; bool learning = false;
};
class Help : public swtd::HelpButton
{
public:
    using swtd::HelpButton::HelpButton;
    void paint(juce::Graphics &) override;
};
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 960;
    explicit Panel(KaviarProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir);
    void askName();
    juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale, double near = 0);     /* near: the size under a section zoom, 0: none */
    static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300);
    void tick(float dt);
    KaviarProcessor &proc;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Switch> switches;
    Flute window;
    swtd::KofiButton kofi; Help help { "kaviar" };
    struct Look { juce::Image back; std::vector<juce::Image> cap; double px = 0; };      /* the front, made for one size */
    const Look &look() const { return zoomed && closer.px > 0 ? closer : plain; }
    juce::Image tag; juce::Typeface::Ptr face;
private:
    static void make(Look &, double s);
    Look plain, closer; bool zoomed = false;
    void timerCallback() override;
    void menu(); void done(bool keep);
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0;
};
}
class KaviarEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KaviarEditor(KaviarProcessor &);
    ~KaviarEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff060607)); }
    void resized() override;
    void sharp() { stopTimer(); timerCallback(); timerCallback(); }
    kv_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card;
    double wanted() const;
    KaviarProcessor &proc; bool ready = false; double nearBefore = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KaviarEditor)
};
