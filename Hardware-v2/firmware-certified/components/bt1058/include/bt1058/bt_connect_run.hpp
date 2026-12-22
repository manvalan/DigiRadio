// uses-cert: stamp-file GOLD 37D8-F064-F687-D4C3
/// @file
/// One connection to a speaker.
#pragma once

#include <optional>
#include <string>

#include "bt1058/bt_a2dp_probe.hpp"
#include "bt1058/bt_job_run.hpp"

namespace bt1058 {

/// Where a connection is.
enum class BtConnectStep {
    Release,
    AwaitRelease,
    Idle,
    Connect,
    AwaitConnect,
    Waiting,
    Audio,
    AwaitAudio,
    Streaming,
};

/// Drops what is connected, waits for standby, connects the address (seen by
/// a search or not) and, once connected, asks for the audio once, whatever
/// the answer, and waits for state 5 at most kBtStreamWaitMs. The outcome is
/// read from +A2DPSTAT, not from OK.
// uses-cert: stamp GOLD C6E1-3ED7-4277-E109
class BtConnectRun final : public IBtJobRun {
public:
    /// Connects as the order asks.
    explicit BtConnectRun(const BtConnectOrder& order);

    /// The line of the present step.
    [[nodiscard]] std::optional<BtJobLine> nextLine(
        core::Instant<core::ms> now) const override;

    /// The first line starts the time of the order.
    void markSent(core::Instant<core::ms> now) override;

    /// Follows the state.
    void onEvent(const BtEvent& event) override;

    /// ERROR to AT+A2DPCONN refuses; every other answer moves on.
    void onAnswer(BtAnswerOutcome outcome) override;

    /// Moves on with the state and the time.
    void tick(core::Instant<core::ms> now) override;

    /// Ends as Aborted.
    void stop() override;

    /// Success, or why not.
    [[nodiscard]] std::optional<BtJobReport> report() const override;

private:
    using Step = BtConnectStep;

    [[nodiscard]] bool isProbing() const noexcept;
    void expire(core::Instant<core::ms> now);
    void advance(core::Instant<core::ms> now);
    void finish(const BtJobReport& outcome);

    Step step_ = Step::Release;
    std::string line_;
    core::Delay<core::ms> budget_;
    std::optional<core::Instant<core::ms>> started_;
    BtA2dpProbe probe_;
    std::optional<BtJobReport> outcome_;
};

}  // namespace bt1058
