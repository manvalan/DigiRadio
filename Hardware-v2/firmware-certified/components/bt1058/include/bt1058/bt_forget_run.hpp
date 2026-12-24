// uses-cert: stamp-file GOLD C43A-0708-7005-8F1F
/// @file
/// The removal of the pairing of a speaker from the module.
#pragma once

#include <optional>
#include <string>

#include "bt1058/bt_a2dp_probe.hpp"
#include "bt1058/bt_job_run.hpp"
#include "bt1058/bt_paired_list.hpp"

namespace bt1058 {

/// Where a removal is.
enum class BtForgetStep {
    Drop,
    AwaitDrop,
    Settle,
    Remove,
    AwaitRemove,
    List,
    AwaitList,
};

/// Drops every connection, waits for standby, removes the pairing by address
/// and reads the list back; when it is still there (V2.1.2 says OK and keeps
/// it) removes it by its index and reads again. It succeeds only when a
/// list read back ends without the address.
// uses-cert: stamp GOLD 7F03-96A4-6272-0F8A
class BtForgetRun final : public IBtJobRun {
public:
    /// Removes the pairing of the order.
    explicit BtForgetRun(const BtForgetOrder& order);

    /// The line of the present step.
    [[nodiscard]] std::optional<BtJobLine> nextLine(
        core::Instant<core::ms> now) const override;

    /// Waits for the answer of the line.
    void markSent(core::Instant<core::ms> now) override;

    /// Follows the state and reads the list.
    void onEvent(const BtEvent& event) override;

    /// Moves on; the answer of a reading ends it or removes by index.
    void onAnswer(BtAnswerOutcome outcome) override;

    /// Ends the wait for standby.
    void tick(core::Instant<core::ms> now) override;

    /// Ends as Aborted.
    void stop() override;

    /// Success only for a removal read back.
    [[nodiscard]] std::optional<BtJobReport> report() const override;

private:
    using Step = BtForgetStep;

    void readBack(BtAnswerOutcome outcome);

    Step step_ = Step::Drop;
    std::string line_;
    BtA2dpProbe probe_;
    BtPairedList list_;
    /// Set once the removal by index has been asked.
    bool byIndex_ = false;
    std::optional<BtJobReport> outcome_;
};

}  // namespace bt1058
