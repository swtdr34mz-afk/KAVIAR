/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PEQUOD) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "pequod.h"
#include "tape.h"
#include "SwtdMidiLearn.h"

namespace kvp {
enum Param { PIPE, SUB, AIR, BITE, GLIDE, KEYS, ROOM, VOL, MPE, SAG, TAPE, NPARAM };      /* (new ones at the end) */
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p != VOL && p != MPE && p != SAG; }      /* SAG belongs to the way one plays, not to the sound */
struct Def { const char *id, *name; float lo, hi, def; };
inline const Def DEF[NPARAM] = {
    { "pipe", "PIPE", 0, 1, .70f }, { "sub", "SUB", 0, 1, .55f }, { "air", "AIR", 0, 1, .50f }, { "bite", "BITE", 0, 1, .38f }, { "glide", "GLIDE", 0, 1, .36f }, { "keys", "KEYS", 0, 1, .34f },
    { "room", "ROOM", 0, 1, .42f }, { "vol", "VOLUME", -30, 12, 0 }, { "mpe", "MPE", 0, 1, 1 }, { "sag", "SAG", 0, 3, 2 }, { "tape", "TAPE", 0, 3, 1 } };
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },
        { "WHALE SONG", { { PIPE, .58f }, { SUB, .66f }, { AIR, .62f }, { BITE, .12f }, { GLIDE, .78f }, { KEYS, .10f }, { ROOM, .80f }, { TAPE, 2 } } },
        { "FOG HORN", { { PIPE, .84f }, { SUB, .50f }, { AIR, .34f }, { BITE, .82f }, { GLIDE, .16f }, { KEYS, .22f }, { ROOM, .62f }, { TAPE, 2 } } },
        { "ENGINE ROOM", { { PIPE, .74f }, { SUB, .70f }, { AIR, .28f }, { BITE, .60f }, { GLIDE, .05f }, { KEYS, .72f }, { ROOM, .12f } } } };
    return p;
}
}
class PequodProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    PequodProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "PEQUOD"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 5.0; }
    int getNumPrograms() override { return (int)kvp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? kvp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    float blown() const { return blownShown.load(); }      /* for the picture: how hard it is blown, 0..1 */
    int fingered() const { return noteShown.load(); }      /* and the note the fingers hold, -1: none */
    float passed() const { return guard.g; }
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &); void on(int n, float v, int ch); void off(int n); void silence(); void controls(); void render(float *, float *, int);
    struct Down { int note; float vel; int ch; }; Down held[32]; int nheld = 0; bool pedal = false, waits[128] {}, isDown[128] {};
    /* SAG: what the fingers do reaches the player a little later, always in order */
    struct Late { int in, note; float vel; int ch; } late[32] {}; int nlate = 0, still = 1 << 30; hz::Rng dice; void later(int note, float vel, int ch, bool tied); void now(const Late &);
    kv::Player player; kv::Tape tape; pk::Guard guard; float vol = 1, cc2 = 1, cc11 = 1, wheel = 0, press1 = 0, bend1 = 0, press[17] {}, bend[17] {}, vel = .7f, sway = 0; int chan = 1;
    juce::RangedAudioParameter *params[kvp::NPARAM] {}; std::atomic<float> *raw[kvp::NPARAM] {}; std::atomic<float> blownShown { 0 }; std::atomic<int> noteShown { -1 };
    juce::CriticalSection nameLock; juce::String user; std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PequodProcessor)
};
