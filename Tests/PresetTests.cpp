// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <limits>
#include <set>
#include "Presets/FactoryPresets.h"
#include "Presets/PresetManager.h"

using Catch::Matchers::WithinAbs;

namespace
{
    struct TemporaryFolder
    {
        TemporaryFolder() : folder (juce::File::createTempFile ("inkey")) { folder.createDirectory(); }
        ~TemporaryFolder() { folder.deleteRecursively(); }
        juce::File folder;
    };

    PresetData makePreset (const juce::String& name, float strength)
    {
        PresetData p;
        p.name = name;
        p.quantizeStrength = strength;
        p.scaleTypeId = 6;
        p.scaleRootNote = 4;
        p.bpm = 97.5;
        return p;
    }
}

TEST_CASE ("Starters are complete and within the ranges of the controls", "[Presets]")
{
    std::set<juce::String> names;
    for (const auto& p : getFactoryPresets())
    {
        INFO (p.name);
        REQUIRE (names.insert (p.name).second);
        REQUIRE (p.category.isNotEmpty());
        REQUIRE (p.hint.isNotEmpty());
        REQUIRE (! p.includesSong);
        // Reading limits the values, so nothing may change
        REQUIRE (PresetData::fromValueTree (p.toValueTree()).toValueTree().toXmlString() == p.toValueTree().toXmlString());
        REQUIRE (p.minFrequency < p.maxFrequency);
    }
    REQUIRE (names.size() >= 15);
}

TEST_CASE ("Presets are saved, renamed and deleted", "[Presets]")
{
    const TemporaryFolder temp;
    PresetManager presets (temp.folder.getChildFile ("Presets"));
    REQUIRE (presets.savePreset (makePreset ("One", 40.0f)));
    REQUIRE (presets.savePreset (makePreset ("Two", 80.0f)));
    REQUIRE (presets.getPresetNames() == juce::StringArray ({ "One", "Two" }));

    const auto one = presets.loadPreset ("One");
    REQUIRE_THAT (one.quantizeStrength, WithinAbs (40.0, 1.0e-4));
    REQUIRE (one.scaleRootNote == 4);
    REQUIRE_THAT (one.bpm, WithinAbs (97.5, 1.0e-9));

    REQUIRE (! presets.renamePreset ("One", "Two"));
    REQUIRE (! presets.renamePreset ("One", " "));
    REQUIRE (presets.renamePreset ("One", "Three"));
    REQUIRE (presets.getPresetNames() == juce::StringArray ({ "Three", "Two" }));
    REQUIRE (presets.loadPreset ("Three").name == "Three");
    REQUIRE (presets.renamePreset ("Three", "THREE"));
    REQUIRE (presets.getPresetNames() == juce::StringArray ({ "THREE", "Two" }));

    REQUIRE (presets.deletePreset ("Two"));
    REQUIRE (! presets.deletePreset ("Two"));
}

TEST_CASE ("Presets travel in one file", "[Presets]")
{
    const TemporaryFolder temp;
    PresetManager mine (temp.folder.getChildFile ("Mine")), theirs (temp.folder.getChildFile ("Theirs"));
    for (const auto* name : { "A", "B", "C" })
        mine.savePreset (makePreset (name, 50.0f));

    const auto bank = temp.folder.getChildFile ("All.inkeypreset"), single = temp.folder.getChildFile ("A only.inkeypreset");
    REQUIRE (mine.exportPresets (mine.getPresetNames(), bank));
    REQUIRE (mine.exportPresets ({ "A" }, single));
    REQUIRE (! mine.exportPresets ({ "Missing" }, temp.folder.getChildFile ("None.inkeypreset")));

    REQUIRE (theirs.importFiles ({ single }).added == juce::StringArray ({ "A" }));
    auto result = theirs.importFiles ({ bank });
    REQUIRE (result.added == juce::StringArray ({ "B", "C" }));
    REQUIRE (result.alreadyThere == 1);

    // Same name, other settings: kept under a new name
    mine.savePreset (makePreset ("A", 10.0f));
    REQUIRE (mine.exportPresets ({ "A" }, single));
    REQUIRE (theirs.importFiles ({ single }).added == juce::StringArray ({ "A 2" }));
    REQUIRE_THAT (theirs.loadPreset ("A").quantizeStrength, WithinAbs (50.0, 1.0e-4));
    REQUIRE_THAT (theirs.loadPreset ("A 2").quantizeStrength, WithinAbs (10.0, 1.0e-4));

    // Files straight from the preset folder, and the folder itself
    REQUIRE (theirs.importFiles ({ mine.getPresetsDirectory() }).added.size() == 0);
}

TEST_CASE ("Files that are not presets change nothing", "[Presets]")
{
    const TemporaryFolder temp;
    PresetManager presets (temp.folder.getChildFile ("Presets"));
    const auto file = temp.folder.getChildFile ("x.inkeypreset");

    for (const auto* text : { "", "hello", "InKeyPresets", "{ \"format\": \"AdvancedEQ\" }" })
    {
        file.replaceWithText (text);
        const auto result = presets.importFiles ({ file });
        INFO (text);
        REQUIRE (result.added.isEmpty());
        REQUIRE (result.describe().contains ("is not an InKey preset"));
    }

    // Every way to cut a preset short, and random bytes after a good start
    juce::MemoryOutputStream good;
    makePreset ("Good", 50.0f).toValueTree().writeToStream (good);
    juce::Random random (1);
    for (size_t size = 0; size < good.getDataSize(); size += 3)
    {
        juce::MemoryBlock data (good.getData(), size);
        for (int i = 0; i < 20; ++i)
        {
            const auto byte = static_cast<char> (random.nextInt (256));
            data.append (&byte, 1);
        }
        file.replaceWithData (data.getData(), data.getSize());
        for (const auto& name : presets.importFiles ({ file }).added)
        {
            const auto p = presets.loadPreset (name);
            REQUIRE (p.minFrequency >= 40.0f);
            REQUIRE (p.scaleTypeId >= 1);
            REQUIRE (p.scaleTypeId <= 9);
        }
    }

    auto tree = makePreset ("Odd", 50.0f).toValueTree();
    tree.setProperty ("minFrequency", -5.0, nullptr);
    tree.setProperty ("bpm", std::numeric_limits<double>::quiet_NaN(), nullptr);
    tree.setProperty ("scaleRootNote", 99, nullptr);
    const auto p = PresetData::fromValueTree (tree);
    REQUIRE_THAT (p.minFrequency, WithinAbs (40.0, 1.0e-4));
    REQUIRE_THAT (p.bpm, WithinAbs (120.0, 1.0e-9));
    REQUIRE (p.scaleRootNote == 11);
}
