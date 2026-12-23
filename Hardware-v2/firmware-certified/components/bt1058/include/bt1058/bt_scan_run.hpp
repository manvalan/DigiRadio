// uses-cert: stamp-file GOLD 5A60-3C96-F627-C4B1
/// @file
/// One search of the speakers around.
#pragma once

#include <cstddef>
#include <optional>

#include "bt1058/bt_job_run.hpp"

namespace bt1058 {

/// Starts the search, collects the +SCAN lines until the module says the
/// list ended or the seconds asked and kBtScanTailMs have passed, then stops
/// it. It keeps one entry for each address, at most kBtScanListMax. With
/// neither OK nor a line the module did not answer.
// uses-cert: stamp GOLD A6A1-B104-613E-99EC
class BtScanRun final : public IBtJobRun {
public:
    /// Searches as the order asks.
    explicit BtScanRun(const BtScanOrder& order) noexcept;

    /// AT+SCAN=1 first and AT+SCAN=0 at the end.
    [[nodiscard]] std::optional<BtJobLine> nextLine(
        core::Instant<core::ms> now) const override;

    /// The listening starts with the first line.
    void markSent(core::Instant<core::ms> now) override;

    /// Collects the speakers.
    void onEvent(const BtEvent& event) override;

    /// ERROR to the start refuses the search.
    void onAnswer(BtAnswerOutcome outcome) override;

    /// Ends the listening when its time has passed.
    void tick(core::Instant<core::ms> now) override;

    /// Stops the search in the module and ends as Aborted.
    void stop() override;

    /// The speakers, or why there is no list.
    [[nodiscard]] std::optional<BtJobReport> report() const override;

    /// +SCAN lines that could not be read.
    [[nodiscard]] std::size_t discarded() const override;

private:
    /// Where the search is.
    enum class Step { Start, AwaitStart, Listen, Stop, AwaitStop, Done };

    [[nodiscard]] bool isListening() const noexcept;
    void keep(const BtScanEntry& entry);

    Step step_ = Step::Start;
    core::Delay<core::ms> listen_;
    core::Instant<core::ms> since_{core::Delay<core::ms>{0}};
    BtScanList found_;
    bool heard_ = false;
    std::optional<BtJobFailure> failure_;
    std::size_t discarded_ = 0;
};

}  // namespace bt1058
