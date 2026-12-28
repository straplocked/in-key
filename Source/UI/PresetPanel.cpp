// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#include "PresetPanel.h"
#include "InKeyLookAndFeel.h"
#include "../Presets/FactoryPresets.h"

// Items of the list
static constexpr int kNoPreset = 1;
static constexpr int kFirstFactory = 100;
static constexpr int kFirstUser = 1000;

PresetPanel::PresetPanel (PresetManager& manager)
    : presetManager (manager)
{
    presetSelector.setTooltip ("Select a preset");
    addAndMakeVisible (presetSelector);

    previousButton.setTooltip ("Previous preset");
    previousButton.onClick = [this]() { step (-1); };
    addAndMakeVisible (previousButton);

    nextButton.setTooltip ("Next preset");
    nextButton.onClick = [this]() { step (1); };
    addAndMakeVisible (nextButton);

    menuButton.setTooltip ("Save, rename, delete, import and export presets");
    menuButton.onClick = [this]() { showMenu(); };
    addAndMakeVisible (menuButton);

    refreshPresetList();

    // Set onChange after refreshPresetList to avoid spurious callbacks during init
    presetSelector.onChange = [this]() { loadPreset(); };
}

void PresetPanel::resized()
{
    auto area = getLocalBounds();
    previousButton.setBounds (area.removeFromLeft (26));
    area.removeFromLeft (4);
    menuButton.setBounds (area.removeFromRight (34));
    area.removeFromRight (4);
    nextButton.setBounds (area.removeFromRight (26));
    area.removeFromRight (4);
    presetSelector.setBounds (area);
}

// Skips "No preset" and wraps around at both ends
void PresetPanel::step (int direction)
{
    const int count = presetSelector.getNumItems();
    if (count < 2)
        return;
    int index = presetSelector.getSelectedItemIndex() + direction;
    if (index < 1)
        index = count - 1;
    else if (index >= count)
        index = 1;
    presetSelector.setSelectedItemIndex (index);
}

void PresetPanel::refreshPresetList()
{
    const int selectedId = presetSelector.getSelectedId();
    const auto selectedUserPreset = getSelectedUserPreset();

    presetSelector.clear (juce::dontSendNotification);
    presetSelector.addItem ("No preset", kNoPreset);

    const auto names = presetManager.getPresetNames();
    if (! names.isEmpty())
        presetSelector.addSectionHeading ("My Presets");
    for (int i = 0; i < names.size(); ++i)
        presetSelector.addItem (names[i], kFirstUser + i);

    juce::String category;
    const auto& factory = getFactoryPresets();
    for (size_t i = 0; i < factory.size(); ++i)
    {
        if (factory[i].category != category)
        {
            category = factory[i].category;
            presetSelector.addSectionHeading (category);
        }
        presetSelector.addItem (factory[i].name, kFirstFactory + static_cast<int> (i));
    }

    if (selectedUserPreset.isNotEmpty())
        select (selectedUserPreset);
    else
        presetSelector.setSelectedId (juce::jmax (kNoPreset, selectedId), juce::dontSendNotification);
}

juce::String PresetPanel::getSelectedUserPreset() const
{
    return presetSelector.getSelectedId() >= kFirstUser ? presetSelector.getText() : juce::String();
}

void PresetPanel::select (const juce::String& name)
{
    const int index = presetManager.getPresetNames().indexOf (juce::File::createLegalFileName (name), true);
    presetSelector.setSelectedId (index >= 0 ? kFirstUser + index : kNoPreset, juce::dontSendNotification);
}

void PresetPanel::report (const juce::String& text)
{
    if (onMessage)
        onMessage (text);
}

//==============================================================================
void PresetPanel::loadPreset()
{
    const int selectedId = presetSelector.getSelectedId();
    if (selectedId <= kNoPreset || ! onApplyPreset)
        return;

    if (const auto name = getSelectedUserPreset(); name.isNotEmpty())
    {
        if (! presetManager.presetExists (name))
        {
            refreshPresetList();
            return;
        }
        onApplyPreset (presetManager.loadPreset (name));
        return;
    }

    const auto& preset = getFactoryPresets()[static_cast<size_t> (selectedId - kFirstFactory)];
    onApplyPreset (preset);
}

void PresetPanel::saveUnder (const juce::String& name)
{
    if (! onGatherSettings)
        return;
    auto data = onGatherSettings();
    data.name = name;
    const bool ok = presetManager.savePreset (data);
    refreshPresetList();
    if (ok)
        select (name);
    report (ok ? "Saved the preset " + name.quoted() + "." : juce::String ("The preset could not be saved."));
}

void PresetPanel::save()
{
    const auto name = getSelectedUserPreset();
    if (name.isEmpty())
        saveAs();
    else
        confirm ("Overwrite Preset", "Overwrite preset " + name.quoted() + "?", "Overwrite", [this, name]() { saveUnder (name); });
}

void PresetPanel::saveAs()
{
    askForName ("Save Preset", "Save", {}, [this] (const juce::String& name)
    {
        if (presetManager.presetExists (name))
            confirm ("Overwrite Preset", "A preset named " + name.quoted() + " already exists. Overwrite?", "Overwrite",
                     [this, name]() { saveUnder (name); });
        else
            saveUnder (name);
    });
}

void PresetPanel::renamePreset()
{
    const auto old = getSelectedUserPreset();
    askForName ("Rename Preset", "Rename", old, [this, old] (const juce::String& name)
    {
        const bool ok = presetManager.renamePreset (old, name);
        refreshPresetList();
        if (ok)
            select (name);
        else
            report ("There is already a preset named " + name.quoted() + ".");
    });
}

void PresetPanel::deletePreset()
{
    const auto name = getSelectedUserPreset();
    confirm ("Delete Preset", "Delete preset " + name.quoted() + "?", "Delete", [this, name]()
    {
        presetManager.deletePreset (name);
        refreshPresetList();
    });
}

//==============================================================================
void PresetPanel::showMenu()
{
    refreshPresetList(); // another instance may have saved one

    const auto selected = getSelectedUserPreset();
    const auto names = presetManager.getPresetNames();
    const bool isOwn = selected.isNotEmpty();

    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    const juce::Component::SafePointer<PresetPanel> safe (this);
    const auto add = [&] (const juce::String& text, bool enabled, std::function<void (PresetPanel&)> action)
    {
        menu.addItem (text, enabled, false, [safe, action = std::move (action)]
        {
            if (safe != nullptr)
                action (*safe);
        });
    };

    add (isOwn ? "Save " + selected.quoted() + "..." : juce::String ("Save..."), true, [] (PresetPanel& p) { p.save(); });
    add ("Save as...", isOwn, [] (PresetPanel& p) { p.saveAs(); });
    add ("Rename...", isOwn, [] (PresetPanel& p) { p.renamePreset(); });
    add ("Delete...", isOwn, [] (PresetPanel& p) { p.deletePreset(); });
    menu.addSeparator();
    add ("Import presets...", true, [] (PresetPanel& p) { p.chooseFilesToImport(); });
    add (isOwn ? "Export " + selected.quoted() + "..." : juce::String ("Export this preset..."), isOwn,
         [selected] (PresetPanel& p) { p.chooseExportFile ({ selected }, selected); });
    add ("Export all my presets...", ! names.isEmpty(),
         [names] (PresetPanel& p) { p.chooseExportFile (names, "My InKey presets"); });
    menu.addSeparator();
    add ("Show my preset folder", true, [] (PresetPanel& p) { p.presetManager.getPresetsDirectory().revealToUser(); });

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (menuButton));
}

void PresetPanel::importFiles (const juce::StringArray& paths)
{
    juce::Array<juce::File> files;
    for (const auto& path : paths)
        files.add (juce::File (path));

    const auto result = presetManager.importFiles (files);
    refreshPresetList();
    report (result.describe());
}

void PresetPanel::chooseFilesToImport()
{
    chooser = std::make_unique<juce::FileChooser> (
        "Import Presets", juce::File::getSpecialLocation (juce::File::userDesktopDirectory), "*.inkeypreset");

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::canSelectMultipleItems,
        [safe = juce::Component::SafePointer<PresetPanel> (this)] (const juce::FileChooser& fc)
        {
            juce::StringArray paths;
            for (const auto& file : fc.getResults())
                paths.add (file.getFullPathName());
            if (safe != nullptr && ! paths.isEmpty())
                safe->importFiles (paths);
        });
}

void PresetPanel::chooseExportFile (const juce::StringArray& names, const juce::String& suggestedName)
{
    chooser = std::make_unique<juce::FileChooser> (
        "Export Presets",
        juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile (suggestedName + ".inkeypreset"),
        "*.inkeypreset");

    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
        [safe = juce::Component::SafePointer<PresetPanel> (this), names] (const juce::FileChooser& fc)
        {
            const auto chosen = fc.getResult();
            if (safe == nullptr || chosen == juce::File())
                return;
            const auto file = chosen.hasFileExtension (".inkeypreset") ? chosen
                                                                       : chosen.getSiblingFile (chosen.getFileName() + ".inkeypreset");
            safe->report (safe->presetManager.exportPresets (names, file) ? "Exported to " + file.getFileName().quoted() + "."
                                                                          : file.getFileName().quoted() + " could not be written.");
        });
}

//==============================================================================
void PresetPanel::askForName (const juce::String& title, const juce::String& button, const juce::String& suggestion,
                              std::function<void (const juce::String&)> done)
{
    auto* aw = new juce::AlertWindow (title, "Enter a name for the preset:", juce::MessageBoxIconType::NoIcon, this);
    aw->setLookAndFeel (&getLookAndFeel());
    aw->addTextEditor ("presetName", suggestion, "Name:");
    aw->addButton (button, 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    aw->enterModalState (true, juce::ModalCallbackFunction::create (
        [safe = juce::Component::SafePointer<PresetPanel> (this), aw, done = std::move (done)] (int result)
        {
            const auto name = aw->getTextEditorContents ("presetName").trim();
            if (result == 1 && safe != nullptr && juce::File::createLegalFileName (name).isNotEmpty())
                done (name);
        }), true);
}

void PresetPanel::confirm (const juce::String& title, const juce::String& text, const juce::String& button, std::function<void()> yes)
{
    auto* aw = new juce::AlertWindow (title, text, juce::MessageBoxIconType::NoIcon, this);
    aw->setLookAndFeel (&getLookAndFeel());
    aw->addButton (button, 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    aw->enterModalState (true, juce::ModalCallbackFunction::create (
        [safe = juce::Component::SafePointer<PresetPanel> (this), yes = std::move (yes)] (int result)
        {
            if (safe != nullptr && result == 1)
                yes();
        }), true);
}
