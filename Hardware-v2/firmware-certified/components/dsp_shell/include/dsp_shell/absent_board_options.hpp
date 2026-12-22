// uses-cert: stamp-file GOLD 5C64-8D67-DA95-BBFB
/// @file
/// The board options of a board whose options are not stored yet.
#pragma once

#include <optional>

#include "dsp/board_options.hpp"

namespace dsp_shell {

/// Placeholder until the NVS adapter exists: every option is absent. The
/// absent ESP32 I2S option resolves to Off, the safe default, because
/// board 1 has its BCLK and LRCLK lines shorted.
// uses-cert: stamp GOLD B7D7-7746-9142-8F14
class AbsentBoardOptions final : public dsp::IBoardOptions {
public:
    /// No value, as for a key that was never written.
    // uses-cert: stamp GOLD A532-6B6B-B413-88AA
    [[nodiscard]] dsp::StoredEspI2s espI2s() const override
    {
        return std::nullopt;
    }
};

}  // namespace dsp_shell
