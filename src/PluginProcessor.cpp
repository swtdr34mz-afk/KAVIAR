/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PEQUOD) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "WindowSize.h"
using namespace kvp;
static int step4(float v) { return juce::jlimit(0, 3, juce::roundToInt(v)); }
static float tapeOf(float v) { const float a[] = { 0, .22f, .42f, .80f }; return a[step4(v)]; }

juce::String kvp::shownAs(int p, float v)
{
    if (p == MPE) return v > .5f ? "ON" : "OFF";
    if (p == SAG) { const char *n[] = { "OFF", "LIGHT", "MEDIUM", "HEAVY" }; return n[step4(v)]; }
    if (p == TAPE) { const char *n[] = { "OFF", "LIGHT", "WARM", "DARK" }; return n[step4(v)]; }
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    return juce::String(juce::roundToInt(v * 100));
}
juce::AudioProcessorValueTreeState::ParameterLayout PequodProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (p == MPE) { l.add(std::make_unique<juce::AudioParameterChoice>(id, name, juce::StringArray { "OFF", "ON" }, 1)); continue; }
        if (p == SAG || p == TAPE) { juce::StringArray a; for (int i = 0; i < 4; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { return t.getFloatValue() * (p == VOL ? 1.f : .01f); })));
    }
    return l;
}
PequodProcessor::PequodProcessor() : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "KAVIAR", layout())      /* (the name of 1.0: projects saved with it open as before) */
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
    if (const int k = juce::jlimit(0, 3, winsize::kept("sag", 2)); k != 2) params[SAG]->setValueNotifyingHost((float)k / 3.f);      /* a new window starts with the one last chosen */
}
bool PequodProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void PequodProcessor::prepareToPlay(double sr, int block)
{
    controls(); player.prepare((float)sr); guard.prepare((float)sr, .74f); tape.prepare((float)sr); tape.set(tapeOf(value(TAPE))); tape.amt = tape.to; tape.tune(); still = 1 << 30; nheld = nlate = 0; pedal = false; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false);
    cc2 = cc11 = 1; wheel = press1 = bend1 = 0; for (int i = 0; i < 17; i++) press[i] = bend[i] = 0; vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f); sway = 0; noteShown = -1; blownShown = 0;
    L.assign((size_t)juce::jmax(block, 512), 0.f); R = L; setLatencySamples(player.latency() + kv::Tape::LAG + (int)(sr * .002f));
}
void PequodProcessor::controls()
{
    auto &e = player.e; auto &k = e.k; k.pipe = value(PIPE); k.sub = value(SUB); k.air = value(AIR); k.bite = value(BITE); k.glide = value(GLIDE); k.keys = value(KEYS); k.room = value(ROOM); e.sag = value(SAG) / 3.f; tape.set(tapeOf(value(TAPE)));
    const bool own = value(MPE) > .5f && chan > 1; const float q = own ? juce::jmax(press[chan], press1) : press1; sway += 32.f / (float)juce::jmax(8000.0, getSampleRate()) / 5.3f; if (sway >= 1) sway -= 1;
    const float v = .20f + .80f * vel; e.breath = juce::jlimit(.04f, 1.f, cc2 * cc11 * (v + (1.04f - v) * q) * (1 + .035f * std::sin(6.2831853f * sway))); e.bend = bend1 * 2 + (own ? bend[chan] * 48 : 0.f); e.vibrato = wheel;
}
void PequodProcessor::silence() { nheld = nlate = 0; player.e.off(); std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false); }
void PequodProcessor::now(const Late &q)
{
    if (q.note < 0) { player.e.off(); return; } vel = player.e.key >= 0 ? vel + (q.vel - vel) * .8f : q.vel; chan = q.ch; controls(); player.e.note(q.note, q.vel);
}
/* tied: another key is still down */
void PequodProcessor::later(int note, float v, int ch, bool tied)
{
    const float sag = value(SAG) / 3.f, wait = note < 0 ? 0 : sag * (tied ? .001f + .014f * dice.uni() : .002f + .040f * dice.uni()) * (1.25f - .5f * v);
    const Late q { juce::jmax(nlate > 0 ? late[nlate - 1].in : 0, (int)(wait * (float)getSampleRate())), note, v, ch }; if (q.in == 0 && nlate == 0) { now(q); return; }
    if (nlate == 32) { now(late[0]); std::copy(late + 1, late + 32, late); nlate--; } late[nlate++] = q;
}
/* one line, bound: the last key wins, letting it go returns to the one still held */
void PequodProcessor::on(int n, float v, int ch)
{
    int k = 0; for (int i = 0; i < nheld; i++) if (held[i].note != n) held[k++] = held[i]; nheld = k; if (nheld == 32) { for (int i = 1; i < 32; i++) held[i - 1] = held[i]; nheld--; }
    held[nheld++] = { n, v, ch }; later(n, v, ch, nheld > 1);
}
void PequodProcessor::off(int n)
{
    if (nheld == 0) return; const bool top = held[nheld - 1].note == n; int k = 0; for (int i = 0; i < nheld; i++) if (held[i].note != n) held[k++] = held[i]; nheld = k;
    if (!top) return; if (nheld > 0) { const auto h = held[nheld - 1]; later(h.note, h.vel, h.ch, true); } else later(-1, 0, 1, false);
}
void PequodProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { const int n = m.getNoteNumber(); isDown[n] = true; waits[n] = false; on(n, m.getFloatVelocity(), ch); }
    else if (m.isNoteOff()) { const int n = m.getNoteNumber(); isDown[n] = false; if (pedal) waits[n] = true; else off(n); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) bend[ch] = x; else bend1 = x; }
    else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) press[ch] = x; else press1 = x; }
    else if (m.isAftertouch()) press1 = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) silence();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break; case 2: cc2 = .05f + 1.05f * x; break; case 11: cc11 = x; break;
        case 64: pedal = x >= .5f; if (!pedal) for (int n = 0; n < 128; n++) if (waits[n]) { waits[n] = false; if (!isDown[n]) off(n); } break; default: break; } }
}
void PequodProcessor::render(float *l, float *r, int n)
{
    const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f) * .80f; auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; };
    for (int i = 0; i < n; i++) {
        while (nlate > 0 && late[0].in <= 0) { const Late q = late[0]; std::copy(late + 1, late + nlate, late); nlate--; now(q); } for (int j = 0; j < nlate; j++) late[j].in--;
        if (player.boundary()) controls(); float x, y; player.next(x, y); still = player.e.asleep() ? juce::jmin(still + 1, 1 << 30) : 0; if (still < 4096) tape.run(x, y); else x = y = 0;      /* nothing sounds: nothing is computed */
        vol += (to - vol) * .002f; x *= vol; y *= vol; guard.run(x, y); l[i] = safe(x); r[i] = safe(y); if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0; guard.prepare((float)getSampleRate(), .74f); tape.prepare((float)getSampleRate()); } }
}
void PequodProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (L.empty()) return;
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); } else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, .5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    int pos = 0; for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; const auto m = meta.getMessage(); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1)) handle(m); }
    if (pos < n) out(pos, n);
    for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
    blownShown = player.e.env; noteShown = player.e.key;
}
void PequodProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i; setUserName({}); float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : presets()[(size_t)i].set) v[s.p] = s.v;
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void PequodProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); midiLearn.save(st, *this);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void PequodProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); midiLearn.load(t, *this); apvts.replaceState(t); }
}
juce::AudioProcessorEditor *PequodProcessor::createEditor() { return new PequodEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new PequodProcessor(); }
