// uses-cert: stamp-file GOLD 3F9C-47BB-58B6-0140
/// @file
/// One search of the speakers around.

#include "bt1058/bt_scan_run.hpp"

#include <algorithm>

#include "bt1058/bt_speaker_constants.hpp"
#include "bt1058/bt_speaker_lines.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD D31D-35F6-6BC3-8EB0
BtScanRun::BtScanRun(const BtScanOrder& order) noexcept
    : listen_(core::convertTo<core::ms>(order.inquiry) +
              core::Delay<core::ms>{kBtScanTailMs})
{
}

// uses-cert: stamp GOLD 9A3D-0701-EA22-067F
std::optional<BtJobLine> BtScanRun::nextLine(core::Instant<core::ms>) const
{
    if (step_ == Step::Start) {
        return BtJobLine{kAtScanStart};
    }
    if (step_ == Step::Stop) {
        return BtJobLine{kAtScanStop};
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD FC43-7DB6-8F72-4FB6
void BtScanRun::markSent(core::Instant<core::ms> now)
{
    if (step_ == Step::Start) {
        since_ = now;
        step_ = Step::AwaitStart;
    } else if (step_ == Step::Stop) {
        step_ = Step::AwaitStop;
    }
}

// uses-cert: stamp GOLD 78A8-2A89-4554-1190
void BtScanRun::onEvent(const BtEvent& event)
{
    if (!isListening() || event.key != kKeyScan) {
        return;
    }
    heard_ = true;
    if (event.text == kListEnd) {
        step_ = Step::Stop;
    } else if (const auto entry = parseScanEntry(event.text)) {
        keep(*entry);
    } else {
        ++discarded_;
    }
}

// uses-cert: stamp GOLD D303-5A88-3A56-4ABB
void BtScanRun::onAnswer(BtAnswerOutcome outcome)
{
    if (step_ == Step::AwaitStop) {
        step_ = Step::Done;
    } else if (step_ != Step::AwaitStart) {
        return;
    } else if (outcome == BtAnswerOutcome::Error) {
        failure_ = BtJobFailure::Refused;
        step_ = Step::Done;
    } else {
        heard_ = heard_ || outcome == BtAnswerOutcome::Ok;
        step_ = Step::Listen;
    }
}

// uses-cert: stamp GOLD 59E8-7070-1286-5184
void BtScanRun::tick(core::Instant<core::ms> now)
{
    if (isListening() && now - since_ >= listen_) {
        step_ = Step::Stop;
    }
}

// uses-cert: stamp GOLD 68E0-3374-292D-DD43
void BtScanRun::stop()
{
    failure_ = BtJobFailure::Aborted;
    if (step_ == Step::Start) {
        step_ = Step::Done;
    } else if (isListening()) {
        step_ = Step::Stop;
    }
}

// uses-cert: stamp GOLD D7CE-667E-18C1-DBE4
std::optional<BtJobReport> BtScanRun::report() const
{
    if (step_ != Step::Done) {
        return std::nullopt;
    }
    if (failure_ || !heard_) {
        return std::unexpected(failure_.value_or(BtJobFailure::NoAnswer));
    }
    return found_;
}

// uses-cert: stamp GOLD 313D-861A-E98D-F56C
std::size_t BtScanRun::discarded() const { return discarded_; }

// uses-cert: stamp GOLD 4BCD-61CC-AA85-AC7B
bool BtScanRun::isListening() const noexcept
{
    return step_ == Step::AwaitStart || step_ == Step::Listen;
}

// uses-cert: stamp GOLD 3B34-7564-5A46-F278
void BtScanRun::keep(const BtScanEntry& entry)
{
    const bool known =
        std::ranges::find(found_, entry.mac, &BtScanEntry::mac) !=
        found_.end();
    if (!known && found_.size() < kBtScanListMax) {
        found_.push_back(entry);
    }
}

}  // namespace bt1058
