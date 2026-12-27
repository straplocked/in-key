// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#include "FactoryPresets.h"

static PresetData make (const char* category, const char* name, const char* hint, float yinThreshold,
                        float minFrequency, float maxFrequency, float confidence, double minNoteDuration, float strength)
{
    PresetData p;
    p.category = category;
    p.name = name;
    p.hint = hint;
    p.includesSong = false;
    p.yinThreshold = yinThreshold;
    p.minFrequency = minFrequency;
    p.maxFrequency = maxFrequency;
    p.confidenceThreshold = confidence;
    p.minNoteDuration = minNoteDuration;
    p.quantizeStrength = strength;
    return p;
}

// YIN threshold, lowest and highest pitch, confidence, shortest note (s), quantize strength (%)
const std::vector<PresetData>& getFactoryPresets()
{
    static const std::vector<PresetData> presets {
        make ("Vocals", "Natural Vocal", "For most singers. Pulls notes in and keeps the character.",
              0.15f, 80.0f, 800.0f, 0.30f, 0.05, 60.0f),
        make ("Vocals", "Gentle Touch-up", "For a good take: only takes the edge off sour notes.",
              0.15f, 80.0f, 800.0f, 0.30f, 0.05, 30.0f),
        make ("Vocals", "Tight Pop Vocal", "Clearly in tune, with a little movement left.",
              0.15f, 80.0f, 800.0f, 0.30f, 0.05, 90.0f),
        make ("Vocals", "Hard Tune", "The robotic effect. Every note lands on the scale.",
              0.15f, 80.0f, 800.0f, 0.30f, 0.03, 100.0f),
        make ("Vocals", "Backing Vocals", "Tight stacks that sit behind the lead.",
              0.15f, 80.0f, 900.0f, 0.30f, 0.06, 85.0f),
        make ("Vocals", "Low Voice", "For baritones and basses.",
              0.15f, 60.0f, 500.0f, 0.30f, 0.05, 60.0f),
        make ("Vocals", "High Voice", "For sopranos, falsetto and kids.",
              0.15f, 140.0f, 1100.0f, 0.30f, 0.05, 60.0f),
        make ("Vocals", "Breathy Voice", "Finds notes in soft, airy singing.",
              0.25f, 80.0f, 800.0f, 0.20f, 0.05, 50.0f),
        make ("Vocals", "Shouted Vocal", "Finds notes in rough singing and leaves the attitude in.",
              0.30f, 80.0f, 900.0f, 0.20f, 0.08, 45.0f),
        make ("Vocals", "Fast Phrases", "For rap and quick runs: keeps short notes apart.",
              0.15f, 80.0f, 800.0f, 0.30f, 0.02, 40.0f),
        make ("Vocals", "Long Notes", "For ballads: ignores slides and short blips.",
              0.15f, 80.0f, 800.0f, 0.35f, 0.15, 60.0f),
        make ("Vocals", "Jam Mic with Bleed", "For a vocal mic next to drums and amps: only counts clear notes.",
              0.10f, 80.0f, 800.0f, 0.50f, 0.10, 50.0f),
        make ("Talk & Comedy", "Talking to Melody", "Turns speech into a tune. Set a scale, then quantize.",
              0.25f, 70.0f, 600.0f, 0.20f, 0.10, 100.0f),
        make ("Talk & Comedy", "Autotuned Argument", "Quick robotic jumps on every word.",
              0.25f, 70.0f, 700.0f, 0.20f, 0.03, 100.0f),
        make ("Instruments", "Lead Guitar", "For single notes. Leaves bends mostly alone.",
              0.12f, 80.0f, 1200.0f, 0.35f, 0.04, 40.0f),
        make ("Instruments", "Bass Guitar", "For single notes down to low E.",
              0.15f, 40.0f, 400.0f, 0.30f, 0.06, 70.0f),
        make ("Instruments", "Sax and Brass", "For one horn at a time.",
              0.15f, 100.0f, 1200.0f, 0.30f, 0.05, 50.0f),
        make ("Instruments", "Fiddle", "For single notes. Keeps slides.",
              0.15f, 190.0f, 1200.0f, 0.30f, 0.05, 40.0f),
        make ("Instruments", "Mono Synth", "Fixes drifting oscillators.",
              0.10f, 40.0f, 1200.0f, 0.40f, 0.03, 100.0f),
        make ("Instruments", "Whistle", "For whistled hooks and ideas.",
              0.20f, 200.0f, 1200.0f, 0.25f, 0.05, 75.0f),
    };
    return presets;
}
