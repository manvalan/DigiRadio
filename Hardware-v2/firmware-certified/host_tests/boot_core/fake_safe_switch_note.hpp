// uses-cert: stamp-file GOLD B495-EFF5-B1E5-57EB
/// @file
/// Fake note of the last switch to the safe image, which logs each write.
#pragma once

#include <expected>
#include <optional>
#include <string>

#include "boot/safe_switch.hpp"
#include "fakes.hpp"

namespace fakes {

/// Note kept in memory; a test can make it fail.
// uses-cert: stamp GOLD FCBD-6C1A-C2D6-1EE8
class FakeSafeSwitchNote : public boot::ISafeSwitchNote {
public:
    /// Binds the note to the shared call log.
    // uses-cert: stamp GOLD 95AA-CA6F-6C31-88DC
    explicit FakeSafeSwitchNote(CallLog& log) noexcept : log_(log) {}

    /// What the read finds; set by a test, or by a write.
    std::optional<boot::SafeSwitchReason> held;

    /// Whether the reads and the writes fail.
    bool broken = false;

    /// The held reason, or a read failure.
    [[nodiscard]] std::expected<std::optional<boot::SafeSwitchReason>,
                                boot::HistoryError>
    // uses-cert: stamp GOLD E3AD-7B70-2733-DA2E
    read() const noexcept override
    {
        if (broken) {
            return std::unexpected(boot::HistoryError::ReadFailed);
        }
        return held;
    }

    /// Logs the write as "note.record.<number>" and keeps the reason.
    // uses-cert: stamp GOLD F0FC-8E23-B86C-9F3D
    [[nodiscard]] std::expected<void, boot::HistoryError> record(
        boot::SafeSwitchReason reason) noexcept override
    {
        log_.record("note.record." +
                    std::to_string(static_cast<int>(reason)));
        if (broken) {
            return std::unexpected(boot::HistoryError::WriteFailed);
        }
        held = reason;
        return {};
    }

private:
    CallLog& log_;
};

}  // namespace fakes
