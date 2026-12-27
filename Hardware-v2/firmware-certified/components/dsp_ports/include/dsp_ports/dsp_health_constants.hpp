// uses-cert: stamp-file GOLD 00E3-1BFC-324C-FB1B
/// @file
/// Words and share of the "dsp" member of the health card. Values only.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "core/units.hpp"
#include "dsp/command_clock.hpp"

namespace dsp_ports {

constexpr std::string_view kDspSectionName = "dsp";

/// Present only while the start keeps a stored input closed.
constexpr std::string_view kDspWithheldInputField = "withheld_input";

/// Present only while the start refuses the stored scene for a reason that
/// names no input, with this word.
constexpr std::string_view kDspStartField = "start";
constexpr std::string_view kDspSceneRefusedWord = "scene_refused";

/// The longest time of each kind of command, in milliseconds.
constexpr std::string_view kDspLongestField = "longest_ms";

/// The key of each kind, in the order of dsp::CommandKind; Other has none.
/// Short, so that the worst case of the member fits its share.
constexpr auto kDspLongestKeys = std::to_array<std::string_view>(
    {"curve", "scene", "route", "vol", "corr", "sw", "sound", "prof"});
static_assert(kDspLongestKeys.size() == dsp::kCommandKinds - 1,
    "every kind of command but Other needs a key");

/// The largest time printed; a longer one reads as this.
constexpr core::ms::Rep kDspLongestCapMs = 65535;

/// Longest value of the member.
constexpr std::size_t kDspSectionBytes = 150;

}  // namespace dsp_ports
