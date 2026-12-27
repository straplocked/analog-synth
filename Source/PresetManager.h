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

#pragma once

#include <pfs_core/pfs_core.h>

/** The presets of the synth. Everything about files and lists is in pfs::PresetLibrary. */
class PresetManager : public pfs::PresetLibrary
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState&);

    /** The drawn LFO shapes and step sequences of a fresh synth. */
    static juce::ValueTree makeDefaultLFOShapes();

protected:
    bool isGlobal (const juce::String& id) const override;
    juce::ValueTree getDefaultSoundData() const override { return makeDefaultLFOShapes(); }
};
