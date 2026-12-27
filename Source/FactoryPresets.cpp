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

#include "FactoryPresets.h"
#include "DSP/ModMatrix.h"
#include "ParameterIDs.h"

namespace
{
    // The order of the choices in ParameterLayout.h
    enum Wave       { saw, pulse, triangle, square };
    enum SubWave    { subSine, subTriangle, subSquare, subPulse };
    enum Noise      { white, pink, brown };
    enum Filter     { ladder, diode, sequential, acid, ms20 };
    enum Slope      { db12, db24 };
    enum LfoShape   { lfoTriangle, lfoSaw, lfoSquare, lfoRandom, lfoSine };
    enum Division   { n32, n16t, n16, n8t, n8, n4t, n4, n2, bar };
    enum ArpMode    { up, down, upDown, randomNotes, asPlayed };
    enum Distortion { tanhDrive, tube, hardClip, fuzz, bitcrush, tape, wavefolder };
    enum Reverb     { room, hall, plate, spring };

    /** A preset in the making. Whatever it does not mention stays at its default. */
    class Sound
    {
    public:
        Sound (const char* category, const char* name, const char* hint)
        {
            preset.name = name;
            preset.category = category;
            preset.hint = hint;
            preset.isFactory = true;
        }

        /** Evens out the loudness between presets, in dB. Some filter settings take a
            lot of level away, more than the master volume (up to +6) can add. */
        Sound& gain (float db)
        {
            const float master = juce::jmin (db, 6.0f);
            if (db > master)
            {
                set (ParameterIDs::compEnabled, 1.0f);
                set (ParameterIDs::compRatio, 1.0f);
                set (ParameterIDs::compMakeup, db - master);
            }
            return set (ParameterIDs::masterVol, master);
        }

        Sound& osc (int number, Wave wave, float level, int octave = 0, float fine = 0.0f, int semitone = 0)
        {
            const auto prefix = "osc" + juce::String (number) + "_";
            set (prefix + "waveform", (float) wave);
            set (prefix + "level", level);
            set (prefix + "octave", (float) octave);
            set (prefix + "semitone", (float) semitone);
            return set (prefix + "fine", fine);
        }
        Sound& width (int number, float pulseWidth) { return set ("osc" + juce::String (number) + "_pulseWidth", pulseWidth); }
        /** Osc 2 restarts with every cycle of osc 1. */
        Sound& sync()                               { return set (ParameterIDs::osc2Sync, 1.0f); }
        Sound& sub (float level, SubWave wave = subSine, int octavesDown = 1)
        {
            set (ParameterIDs::subLevel, level);
            set (ParameterIDs::subWaveform, (float) wave);
            return set (ParameterIDs::subOctave, (float) (octavesDown - 1));
        }
        Sound& noise (float level, Noise type = white)
        {
            set (ParameterIDs::noiseLevel, level);
            return set (ParameterIDs::noiseType, (float) type);
        }

        /** The envelope opens the filter by up to 4 octaves at an amount of 1. */
        Sound& filter (Filter type, float cutoff, float resonance, float envelope, float drive = 1.0f, Slope slope = db24)
        {
            set (ParameterIDs::lpfType, (float) type);
            set (ParameterIDs::lpfCutoff, cutoff);
            set (ParameterIDs::lpfResonance, resonance);
            set (ParameterIDs::lpfEnvAmount, envelope);
            set (ParameterIDs::lpfDrive, drive);
            return set (ParameterIDs::lpfSlope, (float) slope);
        }
        Sound& follow (float amount) { return set (ParameterIDs::lpfKeyFollow, amount); }
        Sound& lowCut (float hz)     { return set (ParameterIDs::hpfCutoff, hz); }

        /** Seconds; sustain and velocity from 0 to 1. */
        Sound& filterEnv (float a, float d, float s, float r, float velocity = 0.5f) { return envelope ("filterEnv_", a, d, s, r, velocity); }
        /** In seconds until the note is 40 dB down, and with the sustain as a gain.
            The amplifier works in dB, over a range of 60, so its controls need other values. */
        Sound& ampEnv (float a, float d, float s, float r, float velocity = 0.5f)
        {
            constexpr float longest = 10.0f;
            const float sustain = s > 0.001f ? 1.0f + std::log10 (s) / 3.0f : 0.0f;
            return envelope ("ampEnv_", juce::jmax (0.001f, 0.7f * a), juce::jmin (longest, d * (s < 0.1f ? 4.2f : 2.0f)), sustain,
                             juce::jmin (longest, 8.4f * r), velocity);
        }
        Sound& env3 (float a, float d, float s, float r)                             { return envelope ("env3_", a, d, s, r, 0.0f); }

        Sound& lfo (LfoShape shape, float hz)
        {
            set (ParameterIDs::lfoShape, (float) shape);
            return set (ParameterIDs::lfoRate, hz);
        }
        Sound& lfoInTime (LfoShape shape, Division division)
        {
            set (ParameterIDs::lfoShape, (float) shape);
            set (ParameterIDs::lfoSync, 1.0f);
            return set (ParameterIDs::lfoSyncDiv, (float) division);
        }
        Sound& vibrato (float semitones)     { return set (ParameterIDs::lfoToOscFreq, semitones); }
        /** Up to 3 octaves each way at 1. */
        Sound& lfoToFilter (float amount)    { return set (ParameterIDs::lfoToFilter, amount); }
        Sound& tremolo (float amount)        { return set (ParameterIDs::lfoToAmp, amount); }
        /** The second LFO widens and narrows the pulse of oscillator 1 or 2. */
        Sound& pulseWidthLfo (int number, float hz, float amount)
        {
            if (preset.values.end() == find (ParameterIDs::lfo2Rate))
                set (ParameterIDs::lfo2Rate, hz);
            return mod (ModSource::LFO2, number == 1 ? ModDest::Osc1PW : ModDest::Osc2PW, amount);
        }
        Sound& mod (ModSource source, ModDest destination, float amount)
        {
            set (ParameterIDs::modSlotSourceIDs[slots], (float) source);
            set (ParameterIDs::modSlotDestIDs[slots], (float) destination);
            return set (ParameterIDs::modSlotAmountIDs[slots++], amount);
        }

        Sound& mono (float glideSeconds = 0.0f)
        {
            set (ParameterIDs::monoMode, 1.0f);
            return glideSeconds > 0.0f ? glide (glideSeconds) : *this;
        }
        Sound& glide (float seconds)
        {
            set (ParameterIDs::glide, 1.0f);
            return set (ParameterIDs::glideTime, seconds);
        }
        Sound& unison (int voices, float cents, float spread)
        {
            set (ParameterIDs::unison, 1.0f);
            set (ParameterIDs::unisonVoices, (float) (voices - 2));
            set (ParameterIDs::unisonDetune, cents);
            return set (ParameterIDs::unisonSpread, spread);
        }
        Sound& slop (float amount) { return set (ParameterIDs::slop, amount); }
        Sound& arp (ArpMode mode, Division division, int octaves, float gate)
        {
            set (ParameterIDs::arpEnabled, 1.0f);
            set (ParameterIDs::arpMode, (float) mode);
            set (ParameterIDs::arpSyncDiv, (float) division);
            set (ParameterIDs::arpOctaves, (float) octaves);
            return set (ParameterIDs::arpGate, gate);
        }

        Sound& distortion (Distortion type, float drive, float mix, float tone = 0.5f)
        {
            set (ParameterIDs::distEnabled, 1.0f);
            set (ParameterIDs::distType, (float) type);
            set (ParameterIDs::distDrive, drive);
            set (ParameterIDs::distTone, tone);
            return set (ParameterIDs::distMix, mix);
        }
        Sound& chorus (float hz, float depth, float mix)
        {
            set (ParameterIDs::chorusEnabled, 1.0f);
            set (ParameterIDs::chorusRate, hz);
            set (ParameterIDs::chorusDepth, depth);
            return set (ParameterIDs::chorusMix, mix);
        }
        Sound& phaser (float hz, float depth, float feedback, float mix)
        {
            set (ParameterIDs::phaserEnabled, 1.0f);
            set (ParameterIDs::phaserRate, hz);
            set (ParameterIDs::phaserDepth, depth);
            set (ParameterIDs::phaserFeedback, feedback);
            return set (ParameterIDs::phaserMix, mix);
        }
        Sound& delay (Division division, float feedback, float mix, bool pingPong = false)
        {
            set (ParameterIDs::delayEnabled, 1.0f);
            set (ParameterIDs::delaySync, 1.0f);
            set (ParameterIDs::delaySyncDiv, (float) division);
            set (ParameterIDs::delayFeedback, feedback);
            set (ParameterIDs::delayPingPong, pingPong ? 1.0f : 0.0f);
            return set (ParameterIDs::delayMix, mix);
        }
        Sound& slapback (float milliseconds, float feedback, float mix)
        {
            set (ParameterIDs::delayEnabled, 1.0f);
            set (ParameterIDs::delayTime, milliseconds);
            set (ParameterIDs::delayFeedback, feedback);
            return set (ParameterIDs::delayMix, mix);
        }
        Sound& reverb (Reverb type, float size, float mix, float damping = 0.5f)
        {
            set (ParameterIDs::reverbEnabled, 1.0f);
            set (ParameterIDs::reverbType, (float) type);
            set (ParameterIDs::reverbSize, size);
            set (ParameterIDs::reverbDamping, damping);
            return set (ParameterIDs::reverbMix, mix);
        }

        Sound& set (const juce::String& id, float value)
        {
            jassert (find (id) == preset.values.end());
            preset.values.emplace_back (id, value);
            return *this;
        }

        operator pfs::Preset() const { return preset; }     // NOLINT: this is how the list below reads well

    private:
        std::vector<std::pair<juce::String, float>>::const_iterator find (const juce::String& id) const
        {
            return std::find_if (preset.values.begin(), preset.values.end(), [&] (const auto& v) { return v.first == id; });
        }

        Sound& envelope (const juce::String& prefix, float a, float d, float s, float r, float velocity)
        {
            set (prefix + "attack", a);
            set (prefix + "decay", d);
            set (prefix + "sustain", s);
            set (prefix + "release", r);
            return set (prefix + "velocity", velocity);
        }

        pfs::Preset preset;
        int slots = 0;
    };
}

std::vector<pfs::Preset> FactoryPresets::getAll()
{
    return {
        // ---- Bass ----
        Sound ("Bass", "Warm Bass", "Round and simple. Cutoff sets how much it talks.")
            .gain (10.7f).osc (1, saw, 0.8f, -1).sub (0.5f)
            .filter (ladder, 350.0f, 0.15f, 0.4f, 1.3f).follow (0.3f)
            .filterEnv (0.001f, 0.3f, 0.2f, 0.2f).ampEnv (0.002f, 0.4f, 0.75f, 0.15f).mono(),
        Sound ("Bass", "Finger Bass", "Plucked like a bass guitar. Play softly for a darker tone.")
            .gain (12.6f).osc (1, triangle, 0.9f, -1).osc (2, saw, 0.25f, -1).sub (0.3f)
            .filter (ladder, 450.0f, 0.1f, 0.45f, 1.4f).follow (0.4f)
            .filterEnv (0.001f, 0.22f, 0.1f, 0.12f, 0.8f).ampEnv (0.002f, 0.9f, 0.35f, 0.12f, 0.6f).mono(),
        Sound ("Bass", "Picked Rock Bass", "Bright attack and some grit, to sit under two guitars. Dist Mix sets the dirt.")
            .gain (-0.7f).osc (1, saw, 0.7f, -1).osc (2, pulse, 0.4f, -1, 4.0f).width (2, 0.3f).sub (0.3f)
            .filter (diode, 700.0f, 0.1f, 0.5f, 1.8f).follow (0.4f)
            .filterEnv (0.001f, 0.18f, 0.25f, 0.1f, 0.7f).ampEnv (0.001f, 0.8f, 0.55f, 0.1f, 0.5f).mono()
            .distortion (tube, 5.0f, 0.45f, 0.45f),
        Sound ("Bass", "Deep Sub", "Almost a sine. Put it under a guitar riff or a thin bass.")
            .gain (13.2f).osc (1, triangle, 0.5f, -1).sub (0.8f)
            .filter (ladder, 220.0f, 0.0f, 0.15f)
            .filterEnv (0.001f, 0.2f, 0.3f, 0.2f).ampEnv (0.005f, 0.4f, 0.9f, 0.2f, 0.3f).mono(),
        Sound ("Bass", "Reese Bass", "Two detuned saws that beat against each other. Hold long notes.")
            .gain (6.9f).osc (1, saw, 0.7f, -1, -14.0f).osc (2, saw, 0.7f, -1, 14.0f).sub (0.4f)
            .filter (ladder, 500.0f, 0.1f, 0.1f, 1.5f).lfo (lfoSine, 0.15f).lfoToFilter (0.2f)
            .filterEnv (0.01f, 0.5f, 0.6f, 0.3f).ampEnv (0.005f, 0.4f, 0.9f, 0.2f).mono (0.05f),
        Sound ("Bass", "Acid Line", "Overlap notes to slide. Turn Cutoff and Resonance while it plays.")
            .gain (10.3f).osc (1, saw, 0.9f, -1)
            .filter (acid, 280.0f, 0.7f, 0.7f, 1.8f, db12)
            .filterEnv (0.001f, 0.2f, 0.0f, 0.1f, 0.8f).ampEnv (0.001f, 0.35f, 0.6f, 0.06f).mono (0.06f)
            .distortion (tanhDrive, 3.0f, 0.4f),
        Sound ("Bass", "Square Acid", "The hollow version of Acid Line, with an echo in time.")
            .gain (15.9f).osc (1, square, 0.8f, -1)
            .filter (acid, 350.0f, 0.65f, 0.6f, 1.5f, db12)
            .filterEnv (0.001f, 0.16f, 0.0f, 0.1f, 0.8f).ampEnv (0.001f, 0.3f, 0.5f, 0.06f).mono (0.05f)
            .delay (n8t, 0.35f, 0.18f),
        Sound ("Bass", "Funk Clav Bass", "Short, nasal and bouncy. Good for jams with a tight kick.")
            .gain (9.3f).osc (1, pulse, 0.8f, -1).width (1, 0.2f).sub (0.4f, subSquare)
            .filter (sequential, 400.0f, 0.35f, 0.65f, 1.4f, db12)
            .filterEnv (0.001f, 0.12f, 0.05f, 0.08f, 0.8f).ampEnv (0.001f, 0.25f, 0.4f, 0.06f, 0.6f).mono(),
        Sound ("Bass", "Growl Bass", "A driven MS-20 style filter. The mod wheel opens it.")
            .gain (8.9f).osc (1, saw, 0.7f, -1).osc (3, saw, 0.5f, -1, -9.0f).sub (0.35f, subTriangle)
            .filter (ms20, 380.0f, 0.45f, 0.4f, 2.5f, db12)
            .filterEnv (0.01f, 0.35f, 0.35f, 0.2f).ampEnv (0.004f, 0.4f, 0.8f, 0.15f).mono(),
        Sound ("Bass", "Pedal Drone", "One low note for a jam to stand on. Slow movement, long release.")
            .gain (14.2f).osc (1, saw, 0.5f, -1, -5.0f).osc (2, pulse, 0.45f, -2, 5.0f).sub (0.5f)
            .filter (ladder, 300.0f, 0.25f, 0.2f, 1.6f).lfo (lfoTriangle, 0.08f).lfoToFilter (0.35f).pulseWidthLfo (2, 0.12f, 0.5f)
            .filterEnv (1.5f, 1.0f, 0.7f, 2.0f).ampEnv (0.8f, 0.5f, 0.95f, 2.5f)
            .reverb (hall, 0.6f, 0.15f),

        // ---- Lead ----
        Sound ("Lead", "Pulse Lead", "Clear lead with an echo. It stays out of the way of the vocals.")
            .gain (5.6f).osc (1, pulse, 0.8f).width (1, 0.35f)
            .filter (ladder, 2500.0f, 0.15f, 0.3f, 1.2f).follow (0.3f).lfo (lfoSine, 5.2f).vibrato (0.08f)
            .filterEnv (0.001f, 0.25f, 0.5f, 0.3f).ampEnv (0.003f, 0.3f, 0.8f, 0.2f).mono (0.04f)
            .delay (n8, 0.35f, 0.2f),
        Sound ("Lead", "Sync Lead", "Tearing sound: the third envelope sweeps the synced oscillator.")
            .gain (3.6f).osc (1, saw, 0.25f).osc (2, saw, 0.8f, 0, 0.0f, 7).sync()
            .filter (ladder, 6000.0f, 0.05f, 0.2f, 1.4f)
            .env3 (0.001f, 0.6f, 0.2f, 0.3f).mod (ModSource::Env3, ModDest::Osc2Freq, 0.7f)
            .filterEnv (0.001f, 0.4f, 0.5f, 0.3f).ampEnv (0.002f, 0.3f, 0.85f, 0.2f).mono (0.04f)
            .delay (n8, 0.3f, 0.15f),
        Sound ("Lead", "Screamer", "Loud, resonant and driven, to trade solos with a guitar.")
            .gain (-5.3f).osc (1, saw, 0.7f).osc (2, pulse, 0.5f, 0, 7.0f).width (2, 0.3f)
            .filter (ms20, 2200.0f, 0.5f, 0.3f, 2.2f, db12).lfo (lfoSine, 5.5f).vibrato (0.15f)
            .filterEnv (0.001f, 0.25f, 0.6f, 0.3f).ampEnv (0.002f, 0.2f, 0.9f, 0.15f).mono (0.05f)
            .distortion (tube, 6.0f, 0.5f).reverb (plate, 0.4f, 0.12f),
        Sound ("Lead", "Whistle Glide", "Soft and vocal. Overlap notes to slide between them.")
            .gain (6.2f).osc (1, triangle, 0.9f)
            .filter (ladder, 2500.0f, 0.05f, 0.15f).lfo (lfoSine, 5.0f).vibrato (0.15f)
            .filterEnv (0.02f, 0.3f, 0.5f, 0.4f).ampEnv (0.03f, 0.2f, 0.9f, 0.25f).mono (0.12f)
            .chorus (0.6f, 0.4f, 0.2f).reverb (plate, 0.6f, 0.2f),
        Sound ("Lead", "Fat Unison", "Six voices on one note. Lower Unison Detune for a tighter sound.")
            .gain (1.4f).osc (1, saw, 0.8f).sub (0.3f, subSquare)
            .filter (ladder, 3000.0f, 0.1f, 0.35f, 1.3f)
            .filterEnv (0.005f, 0.5f, 0.6f, 0.4f).ampEnv (0.005f, 0.3f, 0.85f, 0.3f).unison (6, 14.0f, 0.7f)
            .distortion (tape, 3.0f, 0.3f),
        Sound ("Lead", "Acid Lead", "A wide, squelching stack. Resonance decides how rude it gets.")
            .gain (11.3f).osc (1, saw, 0.8f).sub (0.35f, subSquare)
            .filter (acid, 700.0f, 0.55f, 0.65f, 1.4f, db12)
            .filterEnv (0.001f, 0.3f, 0.15f, 0.2f, 0.7f).ampEnv (0.001f, 0.4f, 0.75f, 0.2f).unison (6, 11.0f, 0.7f)
            .delay (n8, 0.3f, 0.15f, true),
        Sound ("Lead", "Video Game Hero", "Square wave and quick vibrato, like an old console.")
            .gain (3.8f).osc (1, pulse, 0.8f).width (1, 0.25f).slop (0.0f)
            .filter (ladder, 12000.0f, 0.0f, 0.0f).lfo (lfoTriangle, 6.0f).vibrato (0.2f)
            .filterEnv (0.001f, 0.1f, 1.0f, 0.1f).ampEnv (0.001f, 0.12f, 0.7f, 0.05f, 0.2f).mono()
            .distortion (bitcrush, 3.0f, 0.35f),
        Sound ("Lead", "Harmony Fifths", "Every note brings its fifth. For riffs that answer the guitars.")
            .gain (6.6f).osc (1, saw, 0.65f).osc (2, saw, 0.5f, 0, 3.0f, 7).osc (3, square, 0.25f, -1)
            .filter (sequential, 2800.0f, 0.15f, 0.3f, 1.5f, db12)
            .filterEnv (0.002f, 0.35f, 0.5f, 0.3f).ampEnv (0.003f, 0.3f, 0.85f, 0.2f).mono (0.03f)
            .chorus (0.7f, 0.4f, 0.25f),

        // ---- Keys ----
        Sound ("Keys", "Electric Piano", "Mellow keys that brighten when you play harder.")
            .gain (1.9f).osc (1, triangle, 0.8f).osc (2, triangle, 0.25f, 2)
            .filter (ladder, 1400.0f, 0.05f, 0.4f).follow (0.5f)
            .filterEnv (0.001f, 0.5f, 0.1f, 0.4f, 0.9f).ampEnv (0.002f, 1.8f, 0.25f, 0.35f, 0.7f)
            .lfo (lfoSine, 4.5f).tremolo (0.25f).chorus (0.6f, 0.3f, 0.25f),
        Sound ("Keys", "Dreamy Keys", "Soft chords with chorus and room around them.")
            .gain (5.9f).osc (1, triangle, 0.7f).osc (2, pulse, 0.25f, 1, 5.0f)
            .filter (ladder, 1500.0f, 0.1f, 0.3f)
            .filterEnv (0.005f, 0.7f, 0.25f, 0.8f, 0.7f).ampEnv (0.005f, 1.2f, 0.4f, 0.8f)
            .chorus (0.5f, 0.5f, 0.35f).reverb (hall, 0.6f, 0.25f),
        Sound ("Keys", "Funky Clav", "Percussive and dry. Play short chords between the snare hits.")
            .gain (4.6f).osc (1, pulse, 0.85f).width (1, 0.15f)
            .filter (diode, 1500.0f, 0.25f, 0.5f, 1.4f).follow (0.4f).lowCut (150.0f)
            .filterEnv (0.001f, 0.12f, 0.1f, 0.06f, 0.9f).ampEnv (0.001f, 0.5f, 0.15f, 0.05f, 0.7f)
            .phaser (0.4f, 0.4f, 0.3f, 0.25f),
        Sound ("Keys", "Rock Organ", "Drawbars and a little overdrive. The filter envelope is off, so it holds steady.")
            .gain (-8.4f).osc (1, triangle, 0.7f).osc (2, triangle, 0.5f, 1).osc (3, triangle, 0.35f, 1, 0.0f, 7).sub (0.35f)
            .filter (ladder, 5000.0f, 0.0f, 0.0f).slop (0.1f)
            .filterEnv (0.001f, 0.1f, 1.0f, 0.1f).ampEnv (0.003f, 0.1f, 1.0f, 0.05f, 0.0f)
            .lfo (lfoSine, 6.2f).vibrato (0.06f).tremolo (0.2f)
            .distortion (tube, 4.0f, 0.4f, 0.45f).chorus (1.2f, 0.4f, 0.3f),
        Sound ("Keys", "Church Organ", "Full and slow, for the serious part of a silly song.")
            .gain (-2.8f).osc (1, square, 0.4f).osc (2, triangle, 0.6f, 1).osc (3, square, 0.25f, -1).sub (0.3f)
            .filter (sequential, 3500.0f, 0.0f, 0.0f, 1.0f, db12)
            .filterEnv (0.001f, 0.1f, 1.0f, 0.1f).ampEnv (0.05f, 0.1f, 1.0f, 0.25f, 0.0f)
            .reverb (hall, 0.95f, 0.4f, 0.4f),
        Sound ("Keys", "Synth Brass", "Big stabs and swells. Shorten the attack for faster parts.")
            .gain (1.7f).osc (1, saw, 0.6f, 0, -5.0f).osc (2, saw, 0.6f, 0, 5.0f)
            .filter (ladder, 700.0f, 0.1f, 0.65f, 1.3f).follow (0.3f)
            .filterEnv (0.06f, 0.5f, 0.55f, 0.25f, 0.7f).ampEnv (0.02f, 0.3f, 0.85f, 0.2f)
            .chorus (0.5f, 0.4f, 0.25f).reverb (plate, 0.4f, 0.12f),
        Sound ("Keys", "Stadium Stabs", "Bright 80s chords with a wide echo.")
            .gain (8.0f).osc (1, saw, 0.6f, 0, -7.0f).osc (2, saw, 0.6f, 0, 7.0f).osc (3, square, 0.3f, -1)
            .filter (sequential, 1800.0f, 0.1f, 0.5f, 1.0f, db12)
            .filterEnv (0.002f, 0.35f, 0.3f, 0.3f).ampEnv (0.002f, 0.6f, 0.6f, 0.3f)
            .chorus (0.6f, 0.6f, 0.4f).delay (n8, 0.3f, 0.15f, true).reverb (plate, 0.6f, 0.18f),
        Sound ("Keys", "Toy Piano", "Small and slightly out of tune. Made for comedy bits.")
            .gain (7.0f).osc (1, triangle, 0.7f, 1).osc (2, triangle, 0.35f, 2, 18.0f, 5)
            .filter (ladder, 5000.0f, 0.0f, 0.2f).lowCut (250.0f).slop (0.7f)
            .filterEnv (0.001f, 0.2f, 0.0f, 0.2f).ampEnv (0.001f, 0.5f, 0.0f, 0.3f, 0.7f)
            .reverb (room, 0.3f, 0.2f),

        // ---- Pads & Strings ----
        Sound ("Pads & Strings", "Classic Saw Pad", "Warm bed for a chorus. Cutoff makes room for guitars and vocals.")
            .gain (5.0f).osc (1, saw, 0.55f, 0, -5.0f).osc (2, saw, 0.5f, 0, 6.0f)
            .filter (ladder, 1100.0f, 0.15f, 0.3f).slop (0.3f)
            .filterEnv (0.6f, 1.0f, 0.5f, 1.2f).ampEnv (0.35f, 0.5f, 0.85f, 1.3f)
            .chorus (0.4f, 0.5f, 0.3f).reverb (hall, 0.6f, 0.25f),
        Sound ("Pads & Strings", "Ethereal Pad", "Slow and airy. Leave space around it.")
            .gain (1.5f).osc (1, triangle, 0.6f, 0, -4.0f).osc (2, triangle, 0.5f, 1, 5.0f).noise (0.06f, pink)
            .filter (sequential, 1200.0f, 0.2f, 0.25f, 1.0f, db12).lfo (lfoSine, 0.2f).lfoToFilter (0.25f).slop (0.4f)
            .filterEnv (1.5f, 1.0f, 0.6f, 3.0f).ampEnv (1.0f, 0.5f, 0.85f, 3.0f)
            .chorus (0.3f, 0.6f, 0.4f).reverb (hall, 0.9f, 0.45f, 0.35f),
        Sound ("Pads & Strings", "PWM Strings", "Pulse waves whose width keeps moving, as in early string machines.")
            .gain (0.6f).osc (1, pulse, 0.5f, 0, -5.0f).osc (2, pulse, 0.5f, 0, 6.0f).pulseWidthLfo (1, 0.45f, 0.6f).pulseWidthLfo (2, 0.45f, -0.6f)
            .filter (ladder, 2200.0f, 0.05f, 0.2f).lowCut (120.0f).slop (0.3f)
            .filterEnv (0.4f, 0.8f, 0.6f, 1.0f).ampEnv (0.3f, 0.5f, 0.85f, 1.0f)
            .chorus (0.6f, 0.6f, 0.4f),
        Sound ("Pads & Strings", "Analog Strings", "A string section for ballads. Play in octaves for more size.")
            .gain (7.6f).osc (1, saw, 0.5f, 0, -8.0f).osc (2, saw, 0.5f, 0, 8.0f).osc (3, saw, 0.3f, 1)
            .filter (sequential, 1800.0f, 0.05f, 0.2f, 1.0f, db12).lfo (lfoSine, 4.8f).vibrato (0.05f).lowCut (150.0f).slop (0.35f)
            .filterEnv (0.4f, 0.8f, 0.6f, 1.0f).ampEnv (0.25f, 0.5f, 0.85f, 0.9f)
            .chorus (0.5f, 0.5f, 0.35f).reverb (hall, 0.6f, 0.2f),
        Sound ("Pads & Strings", "Triple Osc Pad", "Three different waves in three octaves. Rich, so play few notes.")
            .gain (3.0f).osc (1, saw, 0.45f).osc (2, triangle, 0.45f, 1, 4.0f).osc (3, pulse, 0.3f, -1, -5.0f).width (3, 0.4f)
            .filter (sequential, 1300.0f, 0.15f, 0.3f, 1.0f, db12).slop (0.3f)
            .filterEnv (0.9f, 1.0f, 0.5f, 2.0f).ampEnv (0.6f, 0.5f, 0.85f, 2.0f)
            .chorus (0.4f, 0.4f, 0.3f).reverb (hall, 0.8f, 0.3f),
        Sound ("Pads & Strings", "Dark Choir", "Low, vowel-like voices. Good for horror and fake drama.")
            .gain (1.1f).osc (1, pulse, 0.5f).width (1, 0.4f).osc (2, triangle, 0.5f, 0, 7.0f).osc (3, saw, 0.3f, -1, -6.0f)
            .filter (ladder, 600.0f, 0.3f, 0.25f).lfo (lfoSine, 4.6f).vibrato (0.1f).slop (0.45f)
            .filterEnv (1.2f, 1.0f, 0.5f, 2.0f).ampEnv (0.8f, 0.5f, 0.9f, 2.0f)
            .chorus (0.4f, 0.6f, 0.4f).reverb (hall, 0.95f, 0.45f),
        Sound ("Pads & Strings", "Glass Shimmer", "High and clear, for the top of an arrangement.")
            .gain (-1.8f).osc (1, triangle, 0.6f, 1).osc (2, pulse, 0.25f, 2, 6.0f)
            .filter (ladder, 5000.0f, 0.05f, 0.1f).lowCut (300.0f)
            .filterEnv (0.8f, 0.8f, 0.6f, 2.5f).ampEnv (0.9f, 0.5f, 0.8f, 3.0f)
            .chorus (0.5f, 0.7f, 0.4f).reverb (hall, 0.85f, 0.4f, 0.2f),
        Sound ("Pads & Strings", "Pulsing Pad", "The filter opens and closes on every eighth note, in time with the song.")
            .gain (7.0f).osc (1, saw, 0.55f, 0, -6.0f).osc (2, saw, 0.5f, 0, 6.0f).sub (0.2f)
            .filter (ladder, 900.0f, 0.25f, 0.1f).lfoInTime (lfoSaw, n8).lfoToFilter (-0.5f)
            .filterEnv (0.3f, 0.5f, 0.8f, 0.8f).ampEnv (0.2f, 0.3f, 0.9f, 0.8f)
            .chorus (0.4f, 0.5f, 0.3f).reverb (hall, 0.6f, 0.2f),
        Sound ("Pads & Strings", "Jam Bed", "Stays behind the band: soft, wide and without highs or deep lows.")
            .gain (3.7f).osc (1, saw, 0.45f, 0, -7.0f).osc (2, triangle, 0.55f, 0, 7.0f)
            .filter (ladder, 900.0f, 0.05f, 0.1f, 1.0f, db12).lowCut (180.0f).lfo (lfoTriangle, 0.1f).lfoToFilter (0.15f)
            .filterEnv (0.8f, 1.0f, 0.7f, 1.5f).ampEnv (0.5f, 0.5f, 0.9f, 1.6f, 0.3f)
            .chorus (0.3f, 0.7f, 0.5f).reverb (hall, 0.7f, 0.3f),

        // ---- Plucks & Bells ----
        Sound ("Plucks & Bells", "Pluck", "Short and clean with a bouncing echo.")
            .gain (12.2f).osc (1, saw, 0.8f)
            .filter (ladder, 600.0f, 0.15f, 0.8f).follow (0.4f)
            .filterEnv (0.001f, 0.18f, 0.0f, 0.15f, 0.7f).ampEnv (0.001f, 0.4f, 0.0f, 0.25f)
            .delay (n8, 0.35f, 0.25f, true),
        Sound ("Plucks & Bells", "Muted Guitar", "Palm-muted picking. Double a guitar part with it.")
            .gain (2.8f).osc (1, pulse, 0.7f).width (1, 0.3f).osc (2, saw, 0.4f, -1, 4.0f)
            .filter (diode, 500.0f, 0.1f, 0.6f, 1.6f).follow (0.4f).lowCut (90.0f)
            .filterEnv (0.001f, 0.1f, 0.0f, 0.08f, 0.8f).ampEnv (0.001f, 0.28f, 0.0f, 0.1f, 0.6f)
            .distortion (tube, 3.0f, 0.3f).reverb (room, 0.3f, 0.1f),
        Sound ("Plucks & Bells", "Bell", "FM bell: oscillator 2 bends oscillator 1. Osc 2 Semitone changes the metal.")
            .gain (1.7f).osc (1, triangle, 0.8f, 1).osc (2, triangle, 0.0f, 2, 0.0f, 7).set (ParameterIDs::polyModOsc2ToOsc1Freq, 0.45f)
            .filter (ladder, 6000.0f, 0.0f, 0.2f)
            .filterEnv (0.001f, 1.0f, 0.0f, 1.5f).ampEnv (0.001f, 1.8f, 0.0f, 2.0f, 0.6f)
            .reverb (hall, 0.7f, 0.25f),
        Sound ("Plucks & Bells", "FM Metallic", "Hard and clangy. The filter closes after the hit.")
            .gain (8.7f).osc (1, saw, 0.7f).osc (2, square, 0.0f, 1, 0.0f, 6).set (ParameterIDs::polyModOsc2ToOsc1Freq, 0.6f)
            .filter (ladder, 2000.0f, 0.1f, 0.5f)
            .filterEnv (0.001f, 0.35f, 0.0f, 0.3f).ampEnv (0.001f, 0.7f, 0.0f, 0.4f)
            .reverb (plate, 0.5f, 0.15f),
        Sound ("Plucks & Bells", "Kalimba", "Soft wooden plucks. Works as a loop under talking.")
            .gain (8.3f).osc (1, triangle, 0.85f).osc (2, triangle, 0.2f, 2, 0.0f, 4)
            .filter (ladder, 1800.0f, 0.05f, 0.4f).follow (0.4f)
            .filterEnv (0.001f, 0.12f, 0.0f, 0.2f, 0.8f).ampEnv (0.001f, 0.6f, 0.0f, 0.4f, 0.7f)
            .reverb (room, 0.4f, 0.18f),
        Sound ("Plucks & Bells", "Music Box", "Tiny and sweet. The higher you play, the better.")
            .gain (2.5f).osc (1, triangle, 0.7f, 2).osc (2, triangle, 0.3f, 2, 8.0f, 12)
            .filter (ladder, 9000.0f, 0.0f, 0.0f).slop (0.4f)
            .filterEnv (0.001f, 0.3f, 0.0f, 0.3f).ampEnv (0.001f, 1.1f, 0.0f, 1.0f, 0.6f)
            .reverb (hall, 0.6f, 0.3f),

        // ---- Arps & Rhythm ----
        Sound ("Arps & Rhythm", "Running Sixteenths", "Hold a chord. Follows the tempo of the song.")
            .gain (13.8f).osc (1, saw, 0.75f).sub (0.35f)
            .filter (ladder, 900.0f, 0.2f, 0.6f)
            .filterEnv (0.001f, 0.14f, 0.1f, 0.1f).ampEnv (0.001f, 0.2f, 0.3f, 0.1f)
            .arp (up, n16, 2, 0.5f).delay (n8t, 0.35f, 0.2f, true),
        Sound ("Arps & Rhythm", "Ambient Arp", "Random notes over three octaves with a long tail. Hold a chord and wait.")
            .gain (7.4f).osc (1, triangle, 0.8f).osc (2, triangle, 0.2f, 1, 5.0f)
            .filter (ladder, 1800.0f, 0.1f, 0.3f)
            .filterEnv (0.005f, 0.4f, 0.2f, 0.8f).ampEnv (0.005f, 0.4f, 0.3f, 0.9f)
            .arp (randomNotes, n8, 3, 0.7f).chorus (0.5f, 0.5f, 0.3f).delay (n4t, 0.4f, 0.2f, true).reverb (hall, 0.85f, 0.4f),
        Sound ("Arps & Rhythm", "Octave Bass Run", "Turns one held bass note into a disco line.")
            .gain (10.9f).osc (1, saw, 0.75f, -1).sub (0.4f)
            .filter (ladder, 450.0f, 0.2f, 0.6f, 1.4f)
            .filterEnv (0.001f, 0.12f, 0.1f, 0.08f).ampEnv (0.001f, 0.2f, 0.5f, 0.05f)
            .arp (up, n8, 2, 0.6f),
        Sound ("Arps & Rhythm", "Synthwave Drive", "Bass in steady sixteenths. Play roots and let it run.")
            .gain (11.7f).osc (1, saw, 0.6f, -1, -6.0f).osc (2, saw, 0.6f, -1, 6.0f).sub (0.35f, subSquare)
            .filter (ladder, 500.0f, 0.15f, 0.5f, 1.5f)
            .filterEnv (0.001f, 0.15f, 0.15f, 0.08f).ampEnv (0.001f, 0.2f, 0.6f, 0.05f)
            .arp (asPlayed, n16, 1, 0.6f).chorus (0.5f, 0.3f, 0.15f),
        Sound ("Arps & Rhythm", "Trance Gate", "Chords chopped in sixteenths by the LFO. Hold them.")
            .gain (2.0f).osc (1, saw, 0.55f, 0, -9.0f).osc (2, saw, 0.55f, 0, 9.0f).osc (3, saw, 0.3f, 1)
            .filter (sequential, 3500.0f, 0.1f, 0.1f, 1.0f, db12).lfoInTime (lfoSquare, n8).mod (ModSource::LFO1, ModDest::AmpLevel, 0.5f)
            .filterEnv (0.01f, 0.5f, 0.8f, 0.4f).ampEnv (0.005f, 0.2f, 0.9f, 0.3f)
            .delay (n8t, 0.3f, 0.15f, true).reverb (hall, 0.6f, 0.2f),
        Sound ("Arps & Rhythm", "Up and Down", "A gentle eighth-note pattern that leaves room for a singer.")
            .gain (12.2f).osc (1, pulse, 0.6f).width (1, 0.4f).osc (2, triangle, 0.4f, -1)
            .filter (sequential, 1200.0f, 0.15f, 0.4f, 1.0f, db12)
            .filterEnv (0.002f, 0.2f, 0.2f, 0.2f).ampEnv (0.002f, 0.3f, 0.4f, 0.25f)
            .arp (upDown, n8, 1, 0.6f).chorus (0.5f, 0.4f, 0.25f).reverb (plate, 0.4f, 0.15f),

        // ---- Drums ----
        Sound ("Drums", "Analog Kick", "Play around C2. The amount of Env 3 sets the click.")
            .gain (14.2f).osc (1, triangle, 1.0f, -1).slop (0.0f)
            .env3 (0.001f, 0.06f, 0.0f, 0.05f).mod (ModSource::Env3, ModDest::Osc1Freq, 1.0f)
            .filter (ladder, 1500.0f, 0.0f, 0.0f, 1.5f)
            .filterEnv (0.001f, 0.1f, 0.0f, 0.1f).ampEnv (0.001f, 0.35f, 0.0f, 0.2f, 0.4f).mono(),
        Sound ("Drums", "Analog Snare", "Tone and noise. Layer it under an acoustic or e-drum snare.")
            .gain (15.8f).osc (1, triangle, 0.6f).noise (0.7f).slop (0.0f)
            .env3 (0.001f, 0.03f, 0.0f, 0.03f).mod (ModSource::Env3, ModDest::Osc1Freq, 0.6f)
            .filter (ladder, 7000.0f, 0.0f, 0.1f).lowCut (150.0f)
            .filterEnv (0.001f, 0.1f, 0.0f, 0.1f).ampEnv (0.001f, 0.16f, 0.0f, 0.12f, 0.5f),
        Sound ("Drums", "Tom Drop", "Falling toms. Play a run downwards for the fill.")
            .gain (14.7f).osc (1, triangle, 0.95f, -1).noise (0.08f, pink).slop (0.0f)
            .env3 (0.001f, 0.25f, 0.0f, 0.2f).mod (ModSource::Env3, ModDest::Osc1Freq, 0.6f)
            .filter (ladder, 1800.0f, 0.0f, 0.2f)
            .filterEnv (0.001f, 0.1f, 0.0f, 0.1f).ampEnv (0.001f, 0.5f, 0.0f, 0.35f, 0.5f)
            .reverb (room, 0.4f, 0.15f),
        Sound ("Drums", "Closed Hat", "A short burst of noise. Raise the amp decay for an open hat.")
            .gain (23.2f).osc (1, square, 0.0f).noise (0.9f)
            .filter (ladder, 16000.0f, 0.0f, 0.0f).lowCut (6000.0f)
            .filterEnv (0.001f, 0.1f, 0.0f, 0.1f).ampEnv (0.001f, 0.05f, 0.0f, 0.04f, 0.7f),
        Sound ("Drums", "Cowbell", "You asked for more of it.")
            .gain (10.3f).osc (1, square, 0.5f).osc (2, square, 0.5f, 0, 0.0f, 7).slop (0.0f)
            .filter (sequential, 2600.0f, 0.3f, 0.2f, 1.6f, db12).lowCut (500.0f)
            .filterEnv (0.001f, 0.05f, 0.2f, 0.1f).ampEnv (0.001f, 0.22f, 0.0f, 0.15f, 0.5f),

        // ---- Comedy & Effects ----
        Sound ("Comedy & Effects", "Rubber Ducky", "Squeaks and quacks. Short notes, high up.")
            .gain (-2.9f).osc (1, pulse, 0.8f, 1).width (1, 0.2f)
            .env3 (0.001f, 0.12f, 0.0f, 0.1f).mod (ModSource::Env3, ModDest::Osc1Freq, -0.35f)
            .filter (sequential, 1200.0f, 0.75f, 0.45f, 1.0f, db12)
            .filterEnv (0.03f, 0.12f, 0.1f, 0.08f).ampEnv (0.005f, 0.2f, 0.5f, 0.06f).mono(),
        Sound ("Comedy & Effects", "Sad Trombone", "Play four falling notes and hold the last one.")
            .gain (5.6f).osc (1, saw, 0.8f, -1).osc (2, pulse, 0.3f, -1, 6.0f)
            .filter (ladder, 550.0f, 0.3f, 0.45f, 1.5f).lfo (lfoSine, 5.0f).vibrato (0.35f)
            .filterEnv (0.08f, 0.3f, 0.5f, 0.2f).ampEnv (0.04f, 0.2f, 0.9f, 0.2f).mono (0.12f),
        Sound ("Comedy & Effects", "UFO Landing", "Hold a note. The mod wheel brings it closer.")
            .gain (9.5f).osc (1, triangle, 0.8f, 1).osc (2, triangle, 0.3f, 1, 12.0f)
            .lfo (lfoSine, 5.5f).mod (ModSource::LFO1, ModDest::Osc1Freq, 0.18f).mod (ModSource::LFO1, ModDest::Osc2Freq, 0.15f)
            .filter (ladder, 3000.0f, 0.2f, 0.0f)
            .filterEnv (0.1f, 0.5f, 0.5f, 0.5f).ampEnv (0.4f, 0.3f, 0.9f, 1.2f).mono (0.4f)
            .delay (n8t, 0.45f, 0.25f, true).reverb (spring, 0.7f, 0.3f),
        Sound ("Comedy & Effects", "Robot Talk", "Random filter jumps on every sixteenth. Hold one low note.")
            .gain (4.4f).osc (1, pulse, 0.8f, -1).width (1, 0.3f).slop (0.0f)
            .filter (sequential, 900.0f, 0.75f, 0.0f, 1.4f, db12).lfoInTime (lfoRandom, n16).lfoToFilter (0.6f)
            .filterEnv (0.001f, 0.1f, 1.0f, 0.1f).ampEnv (0.002f, 0.1f, 0.9f, 0.05f).mono()
            .distortion (bitcrush, 4.0f, 0.5f),
        Sound ("Comedy & Effects", "Boing", "A spring on every key.")
            .gain (18.1f).osc (1, triangle, 0.9f).lfo (lfoSine, 11.0f)
            .env3 (0.001f, 0.5f, 0.0f, 0.3f).mod (ModSource::Env3, ModDest::Osc1Freq, -0.3f).mod (ModSource::LFO1, ModDest::Osc1Freq, 0.12f)
            .filter (ladder, 2500.0f, 0.3f, 0.3f)
            .filterEnv (0.001f, 0.4f, 0.0f, 0.3f).ampEnv (0.001f, 0.8f, 0.0f, 0.5f).mono()
            .reverb (spring, 0.6f, 0.35f),
        Sound ("Comedy & Effects", "Laser", "Pew. Play fast.")
            .gain (20.5f).osc (1, saw, 0.8f, 1)
            .env3 (0.001f, 0.18f, 0.0f, 0.1f).mod (ModSource::Env3, ModDest::Osc1Freq, 1.0f)
            .filter (ladder, 5000.0f, 0.3f, 0.3f)
            .filterEnv (0.001f, 0.2f, 0.0f, 0.1f).ampEnv (0.001f, 0.25f, 0.0f, 0.1f).mono()
            .delay (n16, 0.4f, 0.2f, true),
        Sound ("Comedy & Effects", "Wind", "Noise through a wandering filter. Good behind a spoken intro.")
            .gain (27.6f).osc (1, triangle, 0.0f).noise (0.8f, pink)
            .filter (ladder, 700.0f, 0.6f, 0.2f).lfo (lfoTriangle, 0.15f).lfoToFilter (0.35f).mod (ModSource::Chaos, ModDest::LPFCutoff, 0.2f)
            .filterEnv (2.0f, 1.0f, 0.6f, 3.0f).ampEnv (1.5f, 0.5f, 0.9f, 3.5f)
            .reverb (hall, 0.9f, 0.35f),
        Sound ("Comedy & Effects", "Riser", "Hold for eight seconds before the drop, then let go.")
            .gain (5.2f).osc (1, saw, 0.5f, 0, -12.0f).osc (2, saw, 0.5f, 0, 12.0f).noise (0.35f)
            .env3 (8.0f, 0.1f, 1.0f, 0.1f).mod (ModSource::Env3, ModDest::Osc1Freq, 0.5f).mod (ModSource::Env3, ModDest::Osc2Freq, 0.5f)
            .filter (ladder, 300.0f, 0.3f, 1.0f)
            .filterEnv (8.0f, 0.1f, 1.0f, 0.2f).ampEnv (3.0f, 0.1f, 1.0f, 0.15f)
            .reverb (hall, 0.8f, 0.3f),
        Sound ("Comedy & Effects", "Resonant Sweep", "One long filter sweep per note. The filter decay sets its length.")
            .gain (14.9f).osc (1, saw, 0.6f).osc (2, square, 0.45f, -1)
            .filter (ladder, 250.0f, 0.7f, 1.0f)
            .filterEnv (0.8f, 2.0f, 0.0f, 0.8f).ampEnv (0.01f, 0.3f, 0.9f, 0.6f)
            .delay (n8, 0.3f, 0.15f),
        Sound ("Comedy & Effects", "Sci-Fi Sweep", "Pitch and filter rise together, then fall back.")
            .gain (11.9f).osc (1, saw, 0.7f).osc (2, saw, 0.4f, 1, 8.0f).set (ParameterIDs::polyModFenvToOsc1Freq, 0.5f)
            .filter (ladder, 500.0f, 0.45f, 0.8f)
            .filterEnv (1.5f, 1.5f, 0.0f, 1.5f).ampEnv (0.3f, 0.3f, 0.9f, 2.0f)
            .delay (n4, 0.45f, 0.25f, true).reverb (hall, 0.8f, 0.3f),
    };
}
