/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PEEK) */
#pragma once
#include "PatchFolderIO.h"
#include "PeakSysex.h"
#include "PluginProcessor.h"
#include <vector>

/* "Import..." takes the Peak's own SysEx too (.syx: one patch or a whole bank, as Components or a SysEx tool saves
 * them): every patch in it becomes a patch of your own */
inline pfio::Convert peakSysexImport()
{
    pfio::Convert c;
    c.pattern = "*.syx";
    c.what = "Peak .syx dumps";
    c.fn = [](const juce::String &, const juce::MemoryBlock &data, const juce::File &folder, pfio::Result &r) {
        std::vector<pk::Patch> patches;
        if (pk::peaksx::parse((const uint8_t *)data.getData(), data.getSize(), patches) == 0)
            return false;
        for (auto &p : patches)
            pfio::put(folder, juce::String(p.name) + ".peek", PeekProcessor::patchFileData(p), r);
        return true;
    };
    return c;
}
