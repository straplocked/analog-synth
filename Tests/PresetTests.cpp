/*
 * AnalogSynth - Virtual analog synthesizer plugin
 * Copyright (C) 2025 AnalogSynth contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include <pfs_test/Presets.h>
#include "PluginProcessor.h"

/**
 * The presets of the whole plugin, saved, shared and played. These link the
 * plugin itself, unlike the Catch2 tests of the DSP classes.
 */
static pfs::test::PresetTests<AnalogSynthProcessor> sharedPresetTests ("AnalogSynth", "lpf_resonance");

class SynthPresetTests : public juce::UnitTest
{
public:
    SynthPresetTests() : juce::UnitTest ("Synth presets", "AnalogSynth") {}

    void runTest() override
    {
        testLevels();
        testShapes();
        testMidiMapStays();
        testStateWithOpenEditor();
        testNoHangingNotes();
        testOldFiles();
    }

private:
    static constexpr double kRate = 48000.0;
    static constexpr int kBlock = 512;

    struct Player
    {
        Player() { synth.setRateAndBufferSizeDetails (kRate, kBlock); synth.prepareToPlay (kRate, kBlock); }

        /** Plays the notes for `held` seconds, then listens for `tail` more. */
        pfs::test::Buffer play (const std::vector<int>& notes, double held, double tail)
        {
            const int total = (int) ((held + tail) * kRate) / kBlock * kBlock, release = (int) (held * kRate) / kBlock * kBlock;
            pfs::test::Buffer out (2, total);
            for (int at = 0; at < total; at += kBlock)
            {
                juce::AudioBuffer<float> block (out.getArrayOfWritePointers(), 2, at, kBlock);
                juce::MidiBuffer midi;
                for (const int n : notes)
                {
                    if (at == 0)
                        midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), 0);
                    if (at == release)
                        midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
                }
                synth.processBlock (block, midi);
            }
            return out;
        }

        AnalogSynthProcessor synth;
    };

    static std::vector<int> notesFor (const pfs::Preset& p)
    {
        if (p.category == "Bass" || p.name.contains ("Bass") || p.name == "Synthwave Drive" || p.name == "Robot Talk")
            return { 40 };
        if (p.category == "Lead" || p.category == "Comedy & Effects")
            return { 64 };
        if (p.category == "Drums")
            return { p.name == "Analog Kick" ? 36 : p.name == "Tom Drop" ? 45 : 60 };
        return { 52, 59, 64, 67 };
    }

    /** The loudest 0.4 seconds, as heard: without the deepest lows. */
    static double loudness (const pfs::test::Buffer& b)
    {
        pfs::test::Buffer copy (b);
        for (int ch = 0; ch < 2; ++ch)
        {
            juce::IIRFilter low, high;
            low.setCoefficients (juce::IIRCoefficients::makeHighPass (kRate, 60.0));
            high.setCoefficients (juce::IIRCoefficients::makeHighShelf (kRate, 1500.0, 0.7, 1.58f));
            low.processSamples (copy.getWritePointer (ch), copy.getNumSamples());
            high.processSamples (copy.getWritePointer (ch), copy.getNumSamples());
        }
        double loudest = 0.0;
        const int window = (int) (0.4 * kRate);
        for (int at = 0; at + window <= b.getNumSamples(); at += window / 4)
            loudest = juce::jmax (loudest, std::sqrt (0.5 * (juce::square ((double) copy.getRMSLevel (0, at, window)) + juce::square ((double) copy.getRMSLevel (1, at, window)))));
        return pfs::test::toDb (loudest);
    }

    void testLevels()
    {
        beginTest ("Every factory preset sounds, at a similar level, and stops");
        const pfs::test::TemporaryPresetFolder folder;
        const bool list = juce::SystemStats::getEnvironmentVariable ("PFS_LIST_PRESETS", {}).isNotEmpty();
        const int count = (int) AnalogSynthProcessor().getPresetManager().getAllPresets().size();
        for (int i = 0; i < count; ++i)
        {
            Player player;
            auto& presets = player.synth.getPresetManager();
            const auto& preset = presets.getAllPresets()[(size_t) i];
            presets.applyPreset (i);
            const double held = preset.name == "Riser" ? 8.0 : 3.0;
            const auto out = player.play (notesFor (preset), held, 7.0);
            const double level = loudness (out), peak = pfs::test::toDb (out.getMagnitude (0, out.getNumSamples()));
            expect (pfs::test::allFinite (out), preset.name);
            // Short sounds are loud by their peak
            expect (level < -17.0 && (level > -23.0 || peak > -7.0), preset.name + " is at " + juce::String (level, 1) + " dB, peak " + juce::String (peak, 1));
            expect (peak < -1.0, preset.name + " peaks at " + juce::String (peak, 1) + " dB");
            const int end = (int) (0.2 * kRate);
            const double rest = pfs::test::toDb (out.getMagnitude (out.getNumSamples() - end, end));
            expect (rest < -30.0, preset.name + " still sounds long after the note: " + juce::String (rest, 1) + " dB");
            if (list)
                logMessage (preset.category + " | " + preset.name + " | " + juce::String (level, 1) + " dB | peak " + juce::String (peak, 1) + " | end " + juce::String (rest, 1));
        }
    }

    static juce::ValueTree stepsOf (AnalogSynthProcessor& p)
    {
        return p.apvts.state.getChildWithName ("LFO_SHAPE_DATA").getChildWithName ("LFO0_STEPSEQ");
    }

    void testShapes()
    {
        beginTest ("Drawn LFO shapes are part of a preset");
        const pfs::test::TemporaryPresetFolder folder;
        folder.folder.createDirectory();
        AnalogSynthProcessor a;
        auto& presets = a.getPresetManager();
        presets.applyPreset (0);
        stepsOf (a).setProperty ("s3", 0.75f, nullptr);
        expect (presets.isModified());
        expect (presets.saveCurrentAsPreset ("Steps"));
        expect (! presets.isModified());
        presets.applyPreset (1);
        expectEquals ((float) stepsOf (a).getProperty ("s3"), 0.0f, "a factory preset brings plain shapes");
        presets.applyPreset (presets.findUserPreset ("Steps"));
        expectEquals ((float) stepsOf (a).getProperty ("s3"), 0.75f);
        expect (! presets.isModified());

        const auto file = folder.folder.getChildFile ("Steps.json");
        expect (presets.exportAllUserPresets (file));
        expect (presets.deleteUserPreset (presets.findUserPreset ("Steps")));
        presets.applyInit();
        expectEquals (presets.importFiles ({ file }).added.size(), 1);
        expectEquals (presets.importFiles ({ file }).alreadyThere, 1);
        presets.applyPreset (presets.findUserPreset ("Steps"));
        expectEquals ((float) stepsOf (a).getProperty ("s3"), 0.75f);

        juce::MemoryBlock session;
        a.getStateInformation (session);
        AnalogSynthProcessor b;
        b.setStateInformation (session.getData(), (int) session.getSize());
        expectEquals (b.getPresetManager().getCurrentPresetName(), juce::String ("Steps"));
        expect (! b.getPresetManager().isModified());
        expectEquals ((float) stepsOf (b).getProperty ("s3"), 0.75f);
    }

    void testMidiMapStays()
    {
        beginTest ("Presets leave MIDI learn and the tuning alone");
        const pfs::test::TemporaryPresetFolder folder;
        AnalogSynthProcessor p;
        p.midiLearnManager.assignCC (20, "lpf_cutoff");
        p.midiLearnManager.saveToState();
        pfs::test::setParam (p, "global_masterTune", 442.0f);
        expect (p.getPresetManager().saveCurrentAsPreset ("Mine"));
        p.midiLearnManager.assignCC (21, "lpf_resonance");
        p.midiLearnManager.saveToState();
        for (const int i : { 0, p.getPresetManager().findUserPreset ("Mine") })
            p.getPresetManager().applyPreset (i);
        p.getPresetManager().applyInit();
        expectEquals (p.midiLearnManager.getCCForParam ("lpf_cutoff"), 20);
        expectEquals (p.midiLearnManager.getCCForParam ("lpf_resonance"), 21);
        expectWithinAbsoluteError (p.apvts.getRawParameterValue ("global_masterTune")->load(), 442.0f, 0.05f);
    }

    /** Used to wait forever for a lock it held itself. */
    void testStateWithOpenEditor()
    {
        beginTest ("Loading a session and removing a MIDI mapping while the window is open");
        AnalogSynthProcessor p;
        const std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
        p.midiLearnManager.assignCC (20, "lpf_cutoff");
        p.midiLearnManager.assignCC (21, "lpf_resonance");
        p.midiLearnManager.saveToState();
        juce::MemoryBlock session;
        p.getStateInformation (session);
        p.midiLearnManager.removeMapping ("lpf_cutoff");
        p.midiLearnManager.removeMappingForCC (21);
        expectEquals (p.midiLearnManager.getCCForParam ("lpf_cutoff"), -1);
        p.setStateInformation (session.getData(), (int) session.getSize());
        expectEquals (p.midiLearnManager.getCCForParam ("lpf_cutoff"), 20);
        expectEquals (p.midiLearnManager.getCCForParam ("lpf_resonance"), 21);
    }

    void testNoHangingNotes()
    {
        beginTest ("No note hangs when the preset changes under a held key");
        const pfs::test::TemporaryPresetFolder folder;
        for (const auto& [from, to] : { std::pair<const char*, const char*> { "Running Sixteenths", "Rock Organ" }, { "Rock Organ", "Running Sixteenths" },
                                        { "Rock Organ", "Deep Sub" }, { "Deep Sub", "Rock Organ" }, { "Fat Unison", "Rock Organ" }, { "Deep Sub", "Fat Unison" } })
        {
            Player player;
            auto& presets = player.synth.getPresetManager();
            const auto load = [&] (const juce::String& name)
            {
                const auto& all = presets.getAllPresets();
                for (size_t i = 0; i < all.size(); ++i)
                    if (all[i].name == name)
                        return presets.applyPreset ((int) i);
                expect (false, name);
            };
            load (from);
            juce::AudioBuffer<float> block (2, kBlock);
            float level = 0.0f;
            for (int i = 0; i < 600; ++i)
            {
                juce::MidiBuffer midi;
                if (i == 0)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);
                if (i == 50)
                    load (to);
                if (i == 100)
                    midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
                block.clear();
                player.synth.processBlock (block, midi);
                level = block.getMagnitude (0, kBlock);
            }
            expect (level < 0.001f, juce::String (from) + " to " + to + " leaves a note at " + juce::String (level));
        }
    }

    void testOldFiles()
    {
        beginTest ("Presets saved by older versions load");
        const pfs::test::TemporaryPresetFolder folder;
        AnalogSynthProcessor p;
        auto& presets = p.getPresetManager();
        pfs::test::setParam (p, "lpf_cutoff", 1234.0f);
        stepsOf (p).setProperty ("s1", 0.5f, nullptr);
        const auto file = presets.getUserPresetsDirectory().getChildFile ("My Old One.xml");
        file.getParentDirectory().createDirectory();
        p.apvts.copyState().createXml()->writeTo (file);        // how they were written
        presets.applyInit();
        presets.rescanUserPresets();
        presets.applyPreset (presets.findUserPreset ("My Old One"));
        expectWithinAbsoluteError (p.apvts.getRawParameterValue ("lpf_cutoff")->load(), 1234.0f, 1.0f);
        expectEquals ((float) stepsOf (p).getProperty ("s1"), 0.5f);
    }
};

static SynthPresetTests synthPresetTests;

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const pfs::test::TemporaryPresetFolder presets;

    juce::Array<juce::UnitTest*> chosen;
    for (auto* test : juce::UnitTest::getTestsInCategory ("AnalogSynth"))
        if (argc < 2 || test->getName().containsIgnoreCase (argv[1]))
            chosen.add (test);

    juce::UnitTestRunner runner;
    runner.setAssertOnFailure (false);
    runner.runTests (chosen);

    int failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
        failures += runner.getResult (i)->failures;
    std::printf ("%d group(s), %d failure(s)\n", runner.getNumResults(), failures);
    return failures > 0 ? 1 : 0;
}
