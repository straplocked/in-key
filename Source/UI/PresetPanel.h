// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Presets/PresetManager.h"
#include "../Presets/PresetData.h"

// Preset list with arrows to step through it, and a menu for everything else
class PresetPanel : public juce::Component
{
public:
    explicit PresetPanel (PresetManager& manager);

    void resized() override;

    void refreshPresetList();

    // Adds the presets in these files; says what came of it through onMessage
    void importFiles (const juce::StringArray& paths);

    std::function<PresetData()>               onGatherSettings;
    std::function<void (const PresetData&)>   onApplyPreset;
    std::function<void (const juce::String&)> onMessage;

private:
    void loadPreset();
    void step (int direction);
    void save();
    void saveAs();
    void showMenu();
    void renamePreset();
    void deletePreset();
    void chooseFilesToImport();
    void chooseExportFile (const juce::StringArray& names, const juce::String& suggestedName);

    void askForName (const juce::String& title, const juce::String& button, const juce::String& suggestion,
                     std::function<void (const juce::String&)> done);
    void confirm (const juce::String& title, const juce::String& text, const juce::String& button, std::function<void()> yes);
    void saveUnder (const juce::String& name);
    void select (const juce::String& name);
    void report (const juce::String& text);

    // The user's preset that is selected; empty if there is none or it is a starter
    juce::String getSelectedUserPreset() const;

    PresetManager& presetManager;
    juce::ComboBox presetSelector;
    juce::TextButton previousButton { juce::String::charToString (0x25C0) };
    juce::TextButton nextButton { juce::String::charToString (0x25B6) };
    juce::TextButton menuButton { juce::String::charToString (0x2913) };
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetPanel)
};
