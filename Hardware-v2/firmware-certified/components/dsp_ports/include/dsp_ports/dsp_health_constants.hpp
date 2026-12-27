// uses-cert: stamp-file GOLD 7FEA-F62C-7C9A-D607
/// @file
/// Words and share of the "dsp" member of the health card. Values only.
#pragma once

#include <cstddef>
#include <string_view>

namespace dsp_ports {

constexpr std::string_view kDspSectionName = "dsp";

/// Present only while the start keeps a stored input closed.
constexpr std::string_view kDspWithheldInputField = "withheld_input";

/// Present only while the start refuses the stored scene for a reason that
/// names no input, with this word.
constexpr std::string_view kDspStartField = "start";
constexpr std::string_view kDspSceneRefusedWord = "scene_refused";

/// Longest value of the member, with room for the command times to come.
constexpr std::size_t kDspSectionBytes = 150;

}  // namespace dsp_ports
