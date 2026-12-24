// uses-cert: stamp-file GOLD 4CF9-4291-6C20-1B29
/// @file
/// The shared step of the command owners: ask the core, then carry out the
/// change held by the variant.
#pragma once

#include <expected>
#include <variant>

#include "dsp/core_probe_port.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// Gives the alternative of `command` to `apply`, only while the core runs.
template <typename Command, typename Apply>
// uses-cert: stamp GOLD 097D-1FC1-86A8-B8E0
[[nodiscard]] std::expected<void, DspError> runChange(
    const ICoreProbe& probe, const Command& command, Apply apply)
{
    return requireRunning(probe).and_then(
        [&command, &apply] { return std::visit(apply, command); });
}

}  // namespace dsp
