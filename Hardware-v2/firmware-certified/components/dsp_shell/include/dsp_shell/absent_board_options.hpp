// uses-cert: stamp-file GOLD 86C5-EDEC-5AFC-0077
/// @file
/// The board options of a board whose options are not stored yet.
#pragma once

#include <optional>

#include "dsp/board_options.hpp"

namespace dsp_shell {

/// Placeholder until the NVS adapter exists: every option is absent. The
/// absent ESP32 I2S option resolves to Off, the safe default, because
/// board 1 has its BCLK and LRCLK lines shorted.
// uses-cert: stamp GOLD ECD8-6840-E5AE-D78F
class AbsentBoardOptions final : public dsp::IBoardOptions {
public:
    /// No value, as for a key that was never written.
    // uses-cert: stamp GOLD A096-0125-B94C-253B
    [[nodiscard]] dsp::StoredEspI2s espI2s() const override
    {
        return std::nullopt;
    }
};

}  // namespace dsp_shell
