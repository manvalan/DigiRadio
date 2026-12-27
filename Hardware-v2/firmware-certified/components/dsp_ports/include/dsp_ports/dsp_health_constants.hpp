// uses-cert: stamp-file GOLD 7A25-4DE9-A251-0F48
/// @file
/// Words and share of the "dsp" member of the health card. Values only.
#pragma once

#include <cstddef>
#include <string_view>

namespace dsp_ports {

constexpr std::string_view kDspSectionName = "dsp";

/// Present only while the start keeps a stored input closed.
constexpr std::string_view kDspWithheldInputField = "withheld_input";

/// Longest value of the member, with room for the command times to come.
constexpr std::size_t kDspSectionBytes = 150;

}  // namespace dsp_ports
