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
#include <juce_gui_basics/juce_gui_basics.h>
#include "AnalogSynthLookAndFeel.h"
#include "RotaryKnob.h"
#include "../ParameterIDs.h"
#include "../PresetManager.h"

class HeaderPanel : public juce::Component
{
public:
    HeaderPanel()
    {
        titleLabel.setText ("ANALOG SYNTH", juce::dontSendNotification);
        auto displayTypeface = juce::Typeface::createSystemTypefaceFor (
            BinaryData::AudiowideRegular_ttf,
            BinaryData::AudiowideRegular_ttfSize);
        titleLabel.setFont (juce::Font (displayTypeface).withHeight (18.0f));
        titleLabel.setColour (juce::Label::textColourId, SynthColours::silkscreen);
        titleLabel.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (titleLabel);

        subtitleLabel.setText ("Prophet-6 Inspired", juce::dontSendNotification);
        subtitleLabel.setFont (juce::Font (10.0f));
        subtitleLabel.setColour (juce::Label::textColourId, SynthColours::silkscreenDim);
        subtitleLabel.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (subtitleLabel);

        presetLabel.setText ("INIT", juce::dontSendNotification);
        presetLabel.setFont (juce::Font (13.0f));
        presetLabel.setColour (juce::Label::textColourId, SynthColours::lcdText);
        presetLabel.setJustificationType (juce::Justification::centred);
        presetLabel.setTooltip ("Browse presets");
        presetLabel.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        presetLabel.addMouseListener (this, false);
        addAndMakeVisible (presetLabel);

        prevButton.setButtonText ("<");
        nextButton.setButtonText (">");
        prevButton.setColour (juce::TextButton::buttonColourId, SynthColours::panelBg);
        nextButton.setColour (juce::TextButton::buttonColourId, SynthColours::panelBg);
        addAndMakeVisible (prevButton);
        addAndMakeVisible (nextButton);

        saveButton.setButtonText ("SAVE");
        saveButton.setColour (juce::TextButton::buttonColourId, SynthColours::panelBg);
        addAndMakeVisible (saveButton);

        menuButton.setButtonText ("...");
        menuButton.setColour (juce::TextButton::buttonColourId, SynthColours::panelBg);
        addAndMakeVisible (menuButton);

        masterKnob = std::make_unique<RotaryKnob> ("MASTER", "dB");
        addAndMakeVisible (*masterKnob);

        voicesLabel.setText ("6 VOICE POLY", juce::dontSendNotification);
        voicesLabel.setFont (juce::Font (10.0f));
        voicesLabel.setColour (juce::Label::textColourId, SynthColours::textSecondary);
        voicesLabel.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (voicesLabel);
    }

    ~HeaderPanel() override
    {
        presetLabel.removeMouseListener (this);
    }

    void attach (juce::AudioProcessorValueTreeState& apvts)
    {
        masterKnob->attach (apvts, ParameterIDs::masterVol);
    }

    void setPresetManager (PresetManager& presets)
    {
        presetActions = std::make_unique<pfs::PresetActions> (presets, *this);
        presetActions->onTitleChange ([this] (const juce::String& title) { presetLabel.setText (title, juce::dontSendNotification); });

        prevButton.onClick = [&presets] { presets.previousPreset(); };
        nextButton.onClick = [&presets] { presets.nextPreset(); };
        saveButton.onClick = [this] { presetActions->save(); };
        menuButton.onClick = [this] { showMenu(); };
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();

        AnalogSynthLookAndFeel::fillBrushedMetal (g, bounds, SynthColours::faceplateMid.darker (0.05f));

        g.setColour (SynthColours::faceplateEdge.darker (0.2f));
        g.fillRect (0.0f, bounds.getBottom() - 2.0f, bounds.getWidth(), 1.0f);
        g.setColour (SynthColours::faceplateMid.brighter (0.08f));
        g.fillRect (0.0f, bounds.getBottom() - 1.0f, bounds.getWidth(), 1.0f);

        // LCD-style preset display area background
        AnalogSynthLookAndFeel::drawLCDBackground (g, lcdBounds, 2.0f);
    }

    void resized() override
    {
        auto bounds = getLocalBounds().reduced (10, 4);

        auto left = bounds.removeFromLeft (160);
        titleLabel.setBounds (left.removeFromTop (22));
        subtitleLabel.setBounds (left);

        auto right = bounds.removeFromRight (80);
        voicesLabel.setBounds (right);

        auto masterArea = bounds.removeFromRight (60);
        masterKnob->setBounds (masterArea);

        bounds.removeFromRight (10);

        auto menuBtnArea = bounds.removeFromRight (32);
        menuButton.setBounds (menuBtnArea.reduced (2));

        auto saveBtnArea = bounds.removeFromRight (48);
        saveButton.setBounds (saveBtnArea.reduced (2));

        bounds.removeFromRight (6);

        auto presetArea = bounds.withSizeKeepingCentre (260, bounds.getHeight());
        auto prevArea = presetArea.removeFromLeft (30);
        auto nextArea = presetArea.removeFromRight (30);
        prevButton.setBounds (prevArea.reduced (2));
        nextButton.setBounds (nextArea.reduced (2));
        presetLabel.setBounds (presetArea);

        // Store LCD bounds for paint
        lcdBounds = presetArea.toFloat();
    }

    /** The preset name or "Browse" in the menu was clicked. */
    std::function<void()> onBrowsePresets;

private:
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.eventComponent == &presetLabel && onBrowsePresets)
            onBrowsePresets();
    }

    void showMenu()
    {
        juce::PopupMenu menu;
        menu.addItem ("Browse presets", [safe = juce::Component::SafePointer<HeaderPanel> (this)]
        {
            if (safe != nullptr && safe->onBrowsePresets)
                safe->onBrowsePresets();
        });
        presetActions->addMenuItems (menu);
        presetActions->addSettingsItems (menu);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (menuButton));
    }

    juce::Label titleLabel, subtitleLabel, presetLabel, voicesLabel;
    juce::TextButton prevButton, nextButton, saveButton, menuButton;
    std::unique_ptr<RotaryKnob> masterKnob;
    std::unique_ptr<pfs::PresetActions> presetActions;
    juce::Rectangle<float> lcdBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderPanel)
};
