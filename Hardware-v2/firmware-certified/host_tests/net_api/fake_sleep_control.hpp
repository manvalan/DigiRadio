// uses-cert: stamp-file GOLD EBA6-7B9C-D9B5-E96F
/// @file
/// A fake of the mailbox of the sleep.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "svc/sleep_ports.hpp"

namespace api_test {

/// Keeps every request and answers the status the test chose.
// uses-cert: stamp GOLD 2C23-5E81-CE54-2CC2
class FakeSleepMailbox final : public svc::ISleepControl {
public:
    /// Refusal every request gets, when set.
    std::optional<svc::SleepRequestError> refusal;
    /// Status answered.
    svc::SleepStatus said;
    /// Every request taken or refused.
    std::vector<svc::SleepRequest> asked;

    /// Records the request.
    // uses-cert: stamp GOLD 9BAE-DF7B-E691-EB1D
    [[nodiscard]] std::expected<void, svc::SleepRequestError> request(
        const svc::SleepRequest& wanted) override
    {
        asked.push_back(wanted);
        if (refusal) {
            return std::unexpected(*refusal);
        }
        return {};
    }

    /// The chosen status.
    // uses-cert: stamp GOLD 1075-CA26-1C04-389E
    [[nodiscard]] svc::SleepStatus status() const override { return said; }
};

}  // namespace api_test
