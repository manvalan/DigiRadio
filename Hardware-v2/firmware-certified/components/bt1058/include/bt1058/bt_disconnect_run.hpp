// uses-cert: stamp-file GOLD A7FA-1CE2-B34C-BC33
/// @file
/// The end of the connection.
#pragma once

#include <optional>

#include "bt1058/bt_job_run.hpp"

namespace bt1058 {

/// Sends AT+A2DPDISC once: OK and ERROR both leave the module without a
/// connection asked for.
// uses-cert: stamp GOLD 53DA-303E-4F5C-0E49
class BtDisconnectRun final : public IBtJobRun {
public:
    /// AT+A2DPDISC until written.
    [[nodiscard]] std::optional<BtJobLine> nextLine(
        core::Instant<core::ms> now) const override;

    /// Waits for the answer.
    void markSent(core::Instant<core::ms> now) override;

    /// Nothing to follow.
    void onEvent(const BtEvent& event) override;

    /// Ends it.
    void onAnswer(BtAnswerOutcome outcome) override;

    /// Nothing is timed here.
    void tick(core::Instant<core::ms> now) override;

    /// Ends as Aborted when not yet ended.
    void stop() override;

    /// Success, NoAnswer or Aborted.
    [[nodiscard]] std::optional<BtJobReport> report() const override;

private:
    /// Where it is.
    enum class Step { Send, Await };

    Step step_ = Step::Send;
    std::optional<BtJobReport> outcome_;
};

}  // namespace bt1058
