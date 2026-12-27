// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#pragma once

#include "PresetData.h"

// The user's presets: one .inkeypreset file each. A shared file may hold many.
class PresetManager
{
public:
    PresetManager();
    explicit PresetManager (const juce::File& directory);

    juce::File getPresetsDirectory() const;

    juce::StringArray getPresetNames() const;

    bool savePreset (const PresetData& preset);

    PresetData loadPreset (const juce::String& name) const;

    bool deletePreset (const juce::String& name);

    // False if the new name is taken or the file cannot be written
    bool renamePreset (const juce::String& oldName, const juce::String& newName);

    bool presetExists (const juce::String& name) const;

    // Writes the named presets into one file
    bool exportPresets (const juce::StringArray& names, const juce::File& file) const;

    struct ImportResult
    {
        juce::StringArray added;      // the names they got
        int alreadyThere = 0;         // same name and settings
        juce::StringArray unreadable; // file names

        juce::String describe() const;
    };

    // Adds the presets in files and folders. One that differs from a preset of
    // the same name gets a new name; nothing is overwritten.
    ImportResult importFiles (const juce::Array<juce::File>& files);

    static bool canImport (const juce::StringArray& paths);

private:
    juce::File getPresetFile (const juce::String& name) const;

    static bool writeTree (const juce::ValueTree& tree, const juce::File& file);
    static juce::ValueTree readTree (const juce::File& file);

    juce::File presetsDirectory;
};
