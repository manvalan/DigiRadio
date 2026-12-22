// uses-cert: stamp-file GOLD 8BA1-60CC-D2EE-07FA
/// @file
/// Port to the option "ESP32 I2S" of the board, given by the DSP owner.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "dsp/board_options.hpp"
#include "platform/explicit_command.hpp"

namespace api {

/// The option as the app sees it.
// uses-cert: stamp GOLD 184F-9C77-E6BC-0B66
struct EspI2sView {
    /// The value in use since this boot, and where it came from.
    dsp::EspI2sSetting applied;
    /// What the store holds now.
    dsp::StoredEspI2s stored;
};

/// Reads and stores the option. Every call answers within
/// kPortReplyTimeoutMs; no call touches the chip, whose value changes at the
/// next restart.
// uses-cert: stamp GOLD A5A7-6DB2-F80B-A64F
class IEspI2sSetting {
public:
    /// Lets the concrete port release its resources.
    virtual ~IEspI2sSetting() = default;

    /// The option. It writes nothing.
    [[nodiscard]] virtual std::expected<EspI2sView, PortFailure> setting()
        const = 0;

    /// Stores the value, also when the key is absent; a command that is not
    /// a person's is refused.
    [[nodiscard]] virtual std::expected<void, PortFailure> store(
        const platform::ExplicitCommand& command, dsp::Esp32I2s value) = 0;
};

}  // namespace api
