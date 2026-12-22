// uses-cert: stamp-file GOLD 5D97-45DC-8B0D-64DB
/// @file
/// A fake of the mailbox of the sleep.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "svc/sleep_ports.hpp"

namespace api_test {

/// Keeps every request and answers the status the test chose.
// uses-cert: stamp GOLD DF2D-3627-71FC-6642
class FakeSleepMailbox final : public svc::ISleepControl {
public:
    /// Refusal every request gets, when set.
    std::optional<svc::SleepRequestError> refusal;
    /// Status answered.
    svc::SleepStatus said;
    /// Every request taken or refused.
    std::vector<svc::SleepRequest> asked;

    /// Records the request.
    // uses-cert: stamp GOLD 9B36-BEB7-A287-D043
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
    // uses-cert: stamp GOLD FEC5-0E87-AA7D-F10D
    [[nodiscard]] svc::SleepStatus status() const override { return said; }
};

}  // namespace api_test
