// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#pragma once

#include "PresetData.h"
#include <vector>

// Starting points for voices and instruments. Always there, never on disk.
const std::vector<PresetData>& getFactoryPresets();
