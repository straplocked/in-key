// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#include "PresetManager.h"

static const char* const kExtension = ".inkeypreset";
static const juce::Identifier kPresetType { "InKeyPreset" };
static const juce::Identifier kBankType { "InKeyPresets" };

PresetManager::PresetManager()
    : PresetManager (juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                         .getChildFile ("InKey")
                         .getChildFile ("Presets"))
{
}

PresetManager::PresetManager (const juce::File& directory)
    : presetsDirectory (directory)
{
    if (! presetsDirectory.exists())
        presetsDirectory.createDirectory();
}

juce::File PresetManager::getPresetsDirectory() const
{
    return presetsDirectory;
}

juce::StringArray PresetManager::getPresetNames() const
{
    juce::StringArray names;

    for (const auto& file : presetsDirectory.findChildFiles (juce::File::findFiles, false, juce::String ("*") + kExtension))
        names.add (file.getFileNameWithoutExtension());

    names.sortNatural();
    return names;
}

bool PresetManager::writeTree (const juce::ValueTree& tree, const juce::File& file)
{
    juce::MemoryBlock block;
    juce::MemoryOutputStream stream (block, false);
    tree.writeToStream (stream);
    stream.flush();

    return file.replaceWithData (block.getData(), block.getSize());
}

juce::ValueTree PresetManager::readTree (const juce::File& file)
{
    // Look at the first word before parsing: other files can be read as endless trees
    constexpr juce::int64 maxSize = 10 * 1024 * 1024;
    juce::MemoryBlock block;
    if (! file.existsAsFile() || file.getSize() > maxSize || ! file.loadFileAsData (block))
        return {};

    const auto type = juce::MemoryInputStream (block, false).readString();
    if (type != kPresetType.toString() && type != kBankType.toString())
        return {};

    return juce::ValueTree::readFromData (block.getData(), block.getSize());
}

bool PresetManager::savePreset (const PresetData& preset)
{
    return writeTree (preset.toValueTree(), getPresetFile (preset.name));
}

PresetData PresetManager::loadPreset (const juce::String& name) const
{
    return PresetData::fromValueTree (readTree (getPresetFile (name)));
}

bool PresetManager::deletePreset (const juce::String& name)
{
    const auto file = getPresetFile (name);
    return file.existsAsFile() && file.deleteFile();
}

bool PresetManager::renamePreset (const juce::String& oldName, const juce::String& newName)
{
    if (newName.trim().isEmpty() || ! presetExists (oldName))
        return false;

    const auto from = getPresetFile (oldName), to = getPresetFile (newName.trim());
    const bool onlyCaseDiffers = from.getFileName().equalsIgnoreCase (to.getFileName());
    if (to.existsAsFile() && ! onlyCaseDiffers)
        return false;

    auto preset = loadPreset (oldName);
    preset.name = newName.trim();
    if (onlyCaseDiffers)
        return from.moveFileTo (to) && savePreset (preset);
    return savePreset (preset) && from.deleteFile();
}

bool PresetManager::presetExists (const juce::String& name) const
{
    return getPresetFile (name).existsAsFile();
}

bool PresetManager::exportPresets (const juce::StringArray& names, const juce::File& file) const
{
    juce::ValueTree bank (kBankType);
    for (const auto& name : names)
        if (const auto tree = readTree (getPresetFile (name)); tree.hasType (kPresetType))
        {
            auto copy = tree.createCopy();
            copy.setProperty ("name", name, nullptr);
            bank.appendChild (copy, nullptr);
        }

    if (bank.getNumChildren() == 0)
        return false;
    return writeTree (bank.getNumChildren() == 1 ? bank.getChild (0).createCopy() : bank, file);
}

bool PresetManager::canImport (const juce::StringArray& paths)
{
    for (const auto& path : paths)
        if (const juce::File file (path); file.hasFileExtension (kExtension) || file.isDirectory())
            return true;
    return false;
}

static bool sameSettings (PresetData a, const PresetData& b)
{
    a.name = b.name;
    return a.toValueTree().toXmlString() == b.toValueTree().toXmlString();
}

PresetManager::ImportResult PresetManager::importFiles (const juce::Array<juce::File>& chosen)
{
    juce::Array<juce::File> files;
    for (const auto& file : chosen)
    {
        if (file.isDirectory())
            files.addArray (file.findChildFiles (juce::File::findFiles, true, juce::String ("*") + kExtension));
        else
            files.add (file);
    }

    ImportResult result;
    const auto add = [&] (const juce::ValueTree& tree, const juce::String& fallbackName)
    {
        auto preset = PresetData::fromValueTree (tree);
        if (preset.name.trim().isEmpty())
            preset.name = fallbackName;
        // The file name is the name, so it must be one
        const auto name = juce::File::createLegalFileName (preset.name.trim());
        preset.name = name.isEmpty() ? juce::String ("Preset") : name;

        const auto wanted = preset.name;
        for (int n = 2; presetExists (preset.name); ++n)
        {
            if (sameSettings (loadPreset (preset.name), preset))
            {
                ++result.alreadyThere;
                return;
            }
            preset.name = wanted + " " + juce::String (n);
        }
        if (savePreset (preset))
            result.added.add (preset.name);
        else
            result.unreadable.add (preset.name);
    };

    for (const auto& file : files)
    {
        const auto tree = readTree (file);
        const auto name = file.getFileNameWithoutExtension();
        bool any = false;
        if (tree.hasType (kPresetType))
        {
            add (tree, name);
            any = true;
        }
        for (const auto& child : tree)
            if (tree.hasType (kBankType) && child.hasType (kPresetType))
            {
                add (child, name);
                any = true;
            }
        if (! any)
            result.unreadable.add (file.getFileName());
    }
    return result;
}

juce::String PresetManager::ImportResult::describe() const
{
    juce::StringArray parts;
    if (added.size() == 1)
        parts.add ("Added the preset " + added[0].quoted() + ".");
    else if (added.size() > 1)
        parts.add ("Added " + juce::String (added.size()) + " presets.");
    if (alreadyThere > 0)
        parts.add ("You already had " + juce::String (alreadyThere) + ".");
    if (unreadable.size() == 1)
        parts.add (unreadable[0].quoted() + " is not an InKey preset.");
    else if (unreadable.size() > 1)
        parts.add (juce::String (unreadable.size()) + " files are not InKey presets.");
    return parts.isEmpty() ? juce::String ("There are no InKey presets in there.") : parts.joinIntoString (" ");
}

juce::File PresetManager::getPresetFile (const juce::String& name) const
{
    auto safeName = juce::File::createLegalFileName (name);
    return presetsDirectory.getChildFile (safeName + kExtension);
}
