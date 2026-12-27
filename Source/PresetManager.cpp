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

#include "PresetManager.h"
#include "FactoryPresets.h"
#include "ParameterIDs.h"

static pfs::PresetLibrary::Info makeInfo()
{
    const auto folder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("AnalogSynth").getChildFile ("Presets");
    return { "Analog Synth", "AnalogSynth", folder.getChildFile ("User"), {}, 1 };
}

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state)
    : pfs::PresetLibrary (state, makeInfo(), FactoryPresets::getAll())
{
}

bool PresetManager::isGlobal (const juce::String& id) const
{
    return id == ParameterIDs::masterTune || id == ParameterIDs::arpStandaloneBpm;
}

juce::ValueTree PresetManager::makeDefaultLFOShapes()
{
    juce::ValueTree shapes ("LFO_SHAPE_DATA");
    for (int lfo = 0; lfo < 3; ++lfo)
    {
        const auto prefix = "LFO" + juce::String (lfo);

        // A ramp from -1 to +1
        juce::ValueTree custom (juce::Identifier (prefix + "_CUSTOM"));
        custom.setProperty ("numPoints", 2, nullptr);
        custom.setProperty ("x0", 0.0f, nullptr);
        custom.setProperty ("y0", -1.0f, nullptr);
        custom.setProperty ("x1", 1.0f, nullptr);
        custom.setProperty ("y1", 1.0f, nullptr);
        shapes.appendChild (custom, nullptr);

        // 16 steps at 0
        juce::ValueTree steps (juce::Identifier (prefix + "_STEPSEQ"));
        steps.setProperty ("numSteps", 16, nullptr);
        for (int s = 0; s < 16; ++s)
            steps.setProperty (juce::Identifier ("s" + juce::String (s)), 0.0f, nullptr);
        shapes.appendChild (steps, nullptr);
    }
    return shapes;
}
