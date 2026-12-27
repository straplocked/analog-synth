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

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "HeaderPanel.h"
#include "OscillatorPanel.h"
#include "WaveformDisplay.h"
#include "FilterPanel.h"
#include "MixerPanel.h"
#include "TabbedBottomPanel.h"
#include "GlobalPanel.h"
#include "PitchModWheelPanel.h"
#include "../ParameterIDs.h"

class MainPanel : public juce::Component,
                  private juce::FocusChangeListener
{
public:
    MainPanel()
    {
        addAndMakeVisible (headerPanel);
        addAndMakeVisible (oscAPanel);
        addAndMakeVisible (waveformDisplay);
        addAndMakeVisible (oscBPanel);
        addAndMakeVisible (oscCPanel);
        addAndMakeVisible (globalPanel);
        addAndMakeVisible (filterPanel);
        addAndMakeVisible (mixerPanel);
        addAndMakeVisible (tabbedPanel);
        addAndMakeVisible (wheelPanel);

        // Octave buttons
        octaveDownBtn.setButtonText ("<");
        octaveDownBtn.setColour (juce::TextButton::buttonColourId, SynthColours::panelBg);
        octaveDownBtn.onClick = [this] { shiftOctave (-1); };
        addAndMakeVisible (octaveDownBtn);

        octaveUpBtn.setButtonText (">");
        octaveUpBtn.setColour (juce::TextButton::buttonColourId, SynthColours::panelBg);
        octaveUpBtn.onClick = [this] { shiftOctave (1); };
        addAndMakeVisible (octaveUpBtn);

        octaveLabel.setText ("C4", juce::dontSendNotification);
        octaveLabel.setFont (juce::Font (10.0f));
        octaveLabel.setColour (juce::Label::textColourId, SynthColours::textSecondary);
        octaveLabel.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (octaveLabel);

        // Wire wheel callbacks
        wheelPanel.onPitchBendChanged = [this] (float val) { pitchBendValue.store (val); };
        wheelPanel.onModWheelChanged  = [this] (float val) { modWheelValue.store (val); };

        juce::Desktop::getInstance().addFocusChangeListener (this);
    }

    ~MainPanel() override
    {
        juce::Desktop::getInstance().removeFocusChangeListener (this);
    }

    void setKeyboardState (juce::MidiKeyboardState* state)
    {
        if (state != nullptr)
        {
            keyboard = std::make_unique<juce::MidiKeyboardComponent> (
                *state, juce::MidiKeyboardComponent::horizontalKeyboard);
            keyboard->setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xff2a2a2a));
            keyboard->setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff111111));
            keyboard->setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff333333));
            keyboard->setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, SynthColours::accent.withAlpha (0.6f));
            keyboard->setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, SynthColours::accent.withAlpha (0.2f));
            keyboard->setVelocity (1.0f, false);
            keyboard->setKeyWidth (18.0f);
            keyboard->setAvailableRange (36, 96);  // C2 to C7
            keyboard->setKeyPressBaseOctave (currentOctave);
            addAndMakeVisible (*keyboard);
            keyboard->grabKeyboardFocus();
            resized();
        }
    }

    void setPresetManager (PresetManager& presets)
    {
        headerPanel.setPresetManager (presets);
        headerPanel.onBrowsePresets = [this] { showPresetBrowser (! presetBrowser->isVisible()); };

        pfs::PresetBrowserPanel::Style style;
        style.background = SynthColours::recessDark;
        style.textBright = SynthColours::silkscreen;
        style.textDim = SynthColours::silkscreenDim;
        style.selection = SynthColours::accent;
        presetBrowser = std::make_unique<pfs::PresetBrowserPanel> (presets, favourites, style);
        addChildComponent (*presetBrowser);
        resized();
    }

    void showPresetBrowser (bool shouldShow)
    {
        presetBrowser->setVisible (shouldShow);
        if (shouldShow)
            presetBrowser->toFront (false);
    }

    void importPresetFiles (const juce::StringArray& paths)
    {
        showPresetBrowser (true);
        presetBrowser->importFiles (paths);
    }

    void setMidiLearnManager (MidiLearnManager* m)
    {
        oscAPanel.setMidiLearnManager (m);
        oscBPanel.setMidiLearnManager (m);
        oscCPanel.setMidiLearnManager (m);
        globalPanel.setMidiLearnManager (m);
        filterPanel.setMidiLearnManager (m);
        mixerPanel.setMidiLearnManager (m);
        tabbedPanel.setMidiLearnManager (m);
    }

    void attach (juce::AudioProcessorValueTreeState& apvts)
    {
        headerPanel.attach (apvts);

        oscAPanel.attach (apvts,
                          ParameterIDs::osc1Waveform,
                          ParameterIDs::osc1Octave,
                          ParameterIDs::osc1Semitone,
                          ParameterIDs::osc1Fine,
                          ParameterIDs::osc1PulseWidth,
                          ParameterIDs::osc1Level);

        oscBPanel.attach (apvts,
                          ParameterIDs::osc2Waveform,
                          ParameterIDs::osc2Octave,
                          ParameterIDs::osc2Semitone,
                          ParameterIDs::osc2Fine,
                          ParameterIDs::osc2PulseWidth,
                          ParameterIDs::osc2Level,
                          ParameterIDs::osc2Sync);

        oscCPanel.attach (apvts,
                          ParameterIDs::osc3Waveform,
                          ParameterIDs::osc3Octave,
                          ParameterIDs::osc3Semitone,
                          ParameterIDs::osc3Fine,
                          ParameterIDs::osc3PulseWidth,
                          ParameterIDs::osc3Level);

        globalPanel.attach (apvts);
        filterPanel.attach (apvts);
        mixerPanel.attach (apvts);
        tabbedPanel.attach (apvts);
    }

    WaveformDisplay& getWaveformDisplay() { return waveformDisplay; }

    void connectDisplayToAPVTS (juce::AudioProcessorValueTreeState& apvts)
    {
        waveformDisplay.connectToAPVTS (&apvts);
    }

    void setEnvelopeLevels (std::atomic<float>* filter, std::atomic<float>* amp,
                            std::atomic<float>* e3, std::atomic<float>* e4)
    {
        tabbedPanel.setEnvelopeLevels (filter, amp, e3, e4);
    }

    float getPitchBend() const { return pitchBendValue.load(); }
    float getModWheel() const  { return modWheelValue.load(); }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();

        // Brushed metal faceplate
        AnalogSynthLookAndFeel::fillBrushedMetal (g, bounds, SynthColours::faceplateMid);

        // Subtle color temperature variation (patina — warm center, cooler edges)
        {
            juce::ColourGradient warmPatch (
                juce::Colour (0x04daa520),
                bounds.getCentreX() * 0.7f, bounds.getCentreY() * 0.6f,
                juce::Colours::transparentBlack,
                bounds.getCentreX() * 0.7f + bounds.getWidth() * 0.4f,
                bounds.getCentreY() * 0.6f + bounds.getHeight() * 0.4f,
                true);
            g.setGradientFill (warmPatch);
            g.fillRect (bounds);

            juce::ColourGradient coolPatch (
                juce::Colour (0x035566aa),
                bounds.getRight() * 0.8f, bounds.getY() + bounds.getHeight() * 0.3f,
                juce::Colours::transparentBlack,
                bounds.getRight() * 0.8f, bounds.getY() + bounds.getHeight() * 0.3f + 200.0f,
                true);
            g.setGradientFill (coolPatch);
            g.fillRect (bounds);
        }

        // Wood end-cheeks
        auto leftWood = juce::Rectangle<float> (bounds.getX(), bounds.getY(), woodCheekWidth, bounds.getHeight());
        auto rightWood = juce::Rectangle<float> (bounds.getRight() - woodCheekWidth, bounds.getY(), woodCheekWidth, bounds.getHeight());
        AnalogSynthLookAndFeel::fillWoodGrain (g, leftWood);
        AnalogSynthLookAndFeel::fillWoodGrain (g, rightWood);

        // Dark border between wood and metal
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRect (leftWood.getRight() - 1.0f, leftWood.getY(), 1.0f, leftWood.getHeight());
        g.fillRect (rightWood.getX(), rightWood.getY(), 1.0f, rightWood.getHeight());

        // Corner screws
        float inset = 20.0f;
        float screwY1 = 30.0f;
        float screwY2 = static_cast<float> (getHeight()) - 30.0f;
        AnalogSynthLookAndFeel::drawScrewHead (g, inset, screwY1, 3.5f);
        AnalogSynthLookAndFeel::drawScrewHead (g, static_cast<float> (getWidth()) - inset, screwY1, 3.5f);
        AnalogSynthLookAndFeel::drawScrewHead (g, inset, screwY2, 3.5f);
        AnalogSynthLookAndFeel::drawScrewHead (g, static_cast<float> (getWidth()) - inset, screwY2, 3.5f);

        // Subtle vignette
        auto fullBounds = getLocalBounds().toFloat();
        juce::ColourGradient vignette (juce::Colours::transparentBlack, fullBounds.getCentreX(), fullBounds.getCentreY(),
                                        juce::Colours::black.withAlpha (0.06f), 0, 0, true);
        g.setGradientFill (vignette);
        g.fillRect (fullBounds);
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();

        // Dust / surface marks — very sparse tiny specs
        {
            for (int i = 0; i < 12; ++i)
            {
                unsigned int h = static_cast<unsigned int> (i * 7919 + 0x1234);
                h ^= 0x27d4eb2d;
                h *= h;
                h ^= h >> 13;

                float dx = (static_cast<float> (h % 10000) / 10000.0f) * bounds.getWidth();
                float dy = (static_cast<float> ((h >> 14) % 10000) / 10000.0f) * bounds.getHeight();
                float specSize = 0.5f + (static_cast<float> ((h >> 7) % 100) / 200.0f);

                if (i % 3 == 0)
                    g.setColour (juce::Colours::white.withAlpha (0.03f));
                else
                    g.setColour (juce::Colours::black.withAlpha (0.04f));

                g.fillEllipse (dx, dy, specSize, specSize);
            }
        }

        // Ambient occlusion around child panels
        auto drawPanelAO = [&] (juce::Component& panel, float aoSize = 3.0f, float aoAlpha = 0.08f)
        {
            if (! panel.isVisible()) return;
            auto pb = panel.getBounds().toFloat();

            juce::ColourGradient topAO (juce::Colours::black.withAlpha (aoAlpha),
                                         pb.getX(), pb.getY(),
                                         juce::Colours::transparentBlack,
                                         pb.getX(), pb.getY() - aoSize, false);
            g.setGradientFill (topAO);
            g.fillRect (pb.getX(), pb.getY() - aoSize, pb.getWidth(), aoSize);

            juce::ColourGradient leftAO (juce::Colours::black.withAlpha (aoAlpha * 0.7f),
                                          pb.getX(), pb.getY(),
                                          juce::Colours::transparentBlack,
                                          pb.getX() - aoSize, pb.getY(), false);
            g.setGradientFill (leftAO);
            g.fillRect (pb.getX() - aoSize, pb.getY(), aoSize, pb.getHeight());

            g.setColour (juce::Colours::white.withAlpha (0.02f));
            g.fillRect (pb.getX() + 4.0f, pb.getBottom(),
                        pb.getWidth() - 8.0f, 1.0f);
        };

        drawPanelAO (oscAPanel);
        drawPanelAO (oscBPanel);
        drawPanelAO (oscCPanel);
        drawPanelAO (globalPanel);
        drawPanelAO (filterPanel);
        drawPanelAO (mixerPanel);
        drawPanelAO (waveformDisplay);

        // Top edge highlight
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.fillRect (bounds.getX(), bounds.getY(), bounds.getWidth(), 1.0f);

        // Bottom shadow gradient
        juce::ColourGradient bottomShadow (juce::Colours::black.withAlpha (0.15f), 0, bounds.getBottom(),
                                            juce::Colours::transparentBlack, 0, bounds.getBottom() - 10.0f, false);
        g.setGradientFill (bottomShadow);
        g.fillRect (bounds.getX(), bounds.getBottom() - 10.0f, bounds.getWidth(), 10.0f);
    }

    void resized() override
    {
        auto bounds = getLocalBounds();

        // Inset for wood cheeks
        bounds.removeFromLeft (static_cast<int> (woodCheekWidth));
        bounds.removeFromRight (static_cast<int> (woodCheekWidth));

        // Header: 50px
        headerPanel.setBounds (bounds.removeFromTop (50));

        // Bottom bar: 60px — wheels | octave | keyboard
        auto bottomBar = bounds.removeFromBottom (60);

        wheelPanel.setBounds (bottomBar.removeFromLeft (70));

        auto octaveStrip = bottomBar.removeFromLeft (30);
        int btnH = 18;
        octaveDownBtn.setBounds (octaveStrip.removeFromTop (btnH).reduced (2, 1));
        octaveUpBtn.setBounds (octaveStrip.removeFromBottom (btnH).reduced (2, 1));
        octaveLabel.setBounds (octaveStrip);

        if (keyboard != nullptr)
            keyboard->setBounds (bottomBar);

        // Bottom tabbed panel: 250px
        tabbedPanel.setBounds (bounds.removeFromBottom (250));

        // Separator line
        bounds.removeFromBottom (2);

        // Top row: OSC A | OSC B | OSC C — 180px
        auto topRow = bounds.removeFromTop (180);
        int oscW = topRow.getWidth() / 3;
        oscAPanel.setBounds (topRow.removeFromLeft (oscW).reduced (6));
        oscBPanel.setBounds (topRow.removeFromLeft (oscW).reduced (6));
        oscCPanel.setBounds (topRow.reduced (6));

        // Voice/Arp strip: 70px
        globalPanel.setBounds (bounds.removeFromTop (70).reduced (6, 2));

        // Middle row: Filter | Mixer | Waveform — signal flow left to right
        auto midRow = bounds.reduced (0, 2);
        int filterW = midRow.getWidth() * 45 / 100;
        int mixerW  = midRow.getWidth() * 25 / 100;

        filterPanel.setBounds (midRow.removeFromLeft (filterW).reduced (6));
        mixerPanel.setBounds (midRow.removeFromLeft (mixerW).reduced (6));
        waveformDisplay.setBounds (midRow.reduced (6));

        if (presetBrowser != nullptr)
            presetBrowser->setBounds (getLocalBounds().withSizeKeepingCentre (460, 0).withTop (54).withBottom (getHeight() - 64));
    }

    bool keyPressed (const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress ('z') || key == juce::KeyPress ('Z'))
        {
            shiftOctave (-1);
            return true;
        }
        if (key == juce::KeyPress ('x') || key == juce::KeyPress ('X'))
        {
            shiftOctave (1);
            return true;
        }
        return false;
    }

    void visibilityChanged() override
    {
        if (isVisible() && keyboard != nullptr)
            keyboard->grabKeyboardFocus();
    }

private:
    void globalFocusChanged (juce::Component* focusedComponent) override
    {
        // Don't steal focus when a modal dialog is active (e.g. preset save/rename)
        if (juce::Component::getCurrentlyModalComponent() != nullptr)
            return;

        // The preset search needs the computer keyboard while one types in it
        if (presetBrowser != nullptr && presetBrowser->isShowing() && focusedComponent != nullptr && presetBrowser->isParentOf (focusedComponent))
            return;

        // Whenever focus moves to something that isn't the keyboard,
        // grab it back so computer keyboard always triggers notes
        if (keyboard != nullptr && focusedComponent != keyboard.get())
        {
            // Disable focus on the newly-focused component (and its subtree)
            // so it won't steal focus again, then return focus to keyboard
            if (focusedComponent != nullptr)
                focusedComponent->setWantsKeyboardFocus (false);

            keyboard->grabKeyboardFocus();
        }
    }

    void shiftOctave (int delta)
    {
        currentOctave = juce::jlimit (1, 7, currentOctave + delta);
        if (keyboard != nullptr)
            keyboard->setKeyPressBaseOctave (currentOctave);
        octaveLabel.setText ("C" + juce::String (currentOctave), juce::dontSendNotification);
    }

    HeaderPanel     headerPanel;
    OscillatorPanel oscAPanel  { "OSC A", SynthColours::sectionOsc };
    OscillatorPanel oscBPanel  { "OSC B", SynthColours::sectionOsc, true };  // showSync
    OscillatorPanel oscCPanel  { "OSC C", SynthColours::sectionOsc };
    WaveformDisplay waveformDisplay;
    GlobalPanel     globalPanel;
    FilterPanel     filterPanel;
    MixerPanel      mixerPanel;
    TabbedBottomPanel tabbedPanel;
    PitchModWheelPanel wheelPanel;
    std::unique_ptr<juce::MidiKeyboardComponent> keyboard;
    pfs::PresetMetadataStore favourites { pfs::PresetMetadataStore::defaultFile ("AnalogSynth") };
    std::unique_ptr<pfs::PresetBrowserPanel> presetBrowser;

    // Octave controls
    juce::TextButton octaveDownBtn;
    juce::TextButton octaveUpBtn;
    juce::Label octaveLabel;
    int currentOctave = 4;

    // Wheel values (read by audio thread)
    std::atomic<float> pitchBendValue { 0.0f };
    std::atomic<float> modWheelValue { 0.0f };

    static constexpr float woodCheekWidth = 12.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};
