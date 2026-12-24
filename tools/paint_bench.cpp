/* SPDX-License-Identifier: GPL-3.0-or-later
 * How long one picture takes while a note is played, drawn the way the system draws a window (Windows: Direct2D), and what
 * ten seconds of the open window cost the computer in all threads. */
#include "../src/PluginEditor.h"
#include <iostream>
#if JUCE_WINDOWS
 #include <windows.h>
static double cpu() { FILETIME a, b, k, u; GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u); auto s = [](FILETIME f) { return (double)(((uint64_t)f.dwHighDateTime << 32) | f.dwLowDateTime) * 1e-7; }; return s(k) + s(u); }
#else
 #include <sys/resource.h>
static double cpu() { rusage r; getrusage(RUSAGE_SELF, &r); return (double)(r.ru_utime.tv_sec + r.ru_stime.tv_sec) + 1e-6 * (double)(r.ru_utime.tv_usec + r.ru_stime.tv_usec); }
#endif
int main()
{
    juce::ScopedJuceInitialiser_GUI gui; PequodProcessor p; p.setPlayConfigDetails(0, 2, 48000, 800); p.prepareToPlay(48000, 800);
    welcome::seen("PEQUOD"); std::unique_ptr<juce::AudioProcessorEditor> e(p.createEditor()); auto &ed = dynamic_cast<PequodEditor &>(*e);
    auto now = [] { return juce::Time::getMillisecondCounterHiRes(); };
    for (int w : { 1050, 1500, 2250 }) for (bool play : { false, true }) {
        e->setSize(w, w * 960 / 1500); ed.sharp(); juce::AudioBuffer<float> b(2, 800); juce::MidiBuffer m; if (play) m.addEvent(juce::MidiMessage::noteOn(1, 34, .9f), 0); p.processBlock(b, m); m.clear(); for (int i = 0; i < 60; i++) p.processBlock(b, m);
        juce::Image target(juce::Image::ARGB, w, e->getHeight(), true); const auto area = ed.panel.window.getBounds().transformedBy(ed.panel.getTransform()); { juce::Graphics g(target); e->paintEntireComponent(g, true); }
        for (int i = 0; i < 30; i++) ed.panel.tick(.04f);
        double sum = 0, worst = 0; const double c0 = cpu(); const int N = 250;
        for (int i = 0; i < N; i++) { const double t0 = now(); ed.panel.tick(.04f); { juce::Graphics g(target); g.reduceClipRegion(area); e->paintEntireComponent(g, true); } (void)target.getPixelAt(area.getCentreX(), area.getCentreY()); const double t = now() - t0; sum += t; worst = juce::jmax(worst, t); }
        std::cout << "window " << w << (play ? ", playing: " : ", silent:  ") << sum / N << " ms a picture, worst " << worst << "; the open window costs " << (cpu() - c0) / (N * .04) * 100 << " % of one core" << std::endl;
        m.addEvent(juce::MidiMessage::noteOff(1, 34), 0); for (int i = 0; i < 700; i++) { p.processBlock(b, m); m.clear(); } }
    return 0;
}
