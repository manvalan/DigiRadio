// uses-cert: stamp-file GOLD D94A-AFA8-FF7A-58EE
/// @file
/// Bodies of the DSP parameter routes.
#pragma once

#include <expected>
#include <string>
#include <string_view>
#include <vector>

#include "api/api_error.hpp"
#include "api/dsp_param_access.hpp"

namespace api {

/// What a write asks for.
// uses-cert: stamp GOLD FEC1-1CA3-466F-BBB2
struct DspParamWrite {
    /// Cell to write.
    DspParamName name;
    /// Value to write.
    DspParamValue value;
};

/// The write of {"name":…,"value":…}.
[[nodiscard]] std::expected<DspParamWrite, ApiError> parseDspParamWrite(
    std::string_view body);

/// {"params":[{"name":…,"address":…}]}.
[[nodiscard]] std::string serializeDspParams(
    const std::vector<DspParamView>& params);

}  // namespace api
