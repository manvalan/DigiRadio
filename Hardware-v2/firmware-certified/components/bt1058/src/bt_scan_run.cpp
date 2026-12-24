// uses-cert: stamp-file GOLD 3E09-F026-D0F9-D565
/// @file
/// One search of the speakers around.

#include "bt1058/bt_scan_run.hpp"

#include <algorithm>

#include "bt1058/bt_speaker_constants.hpp"
#include "bt1058/bt_speaker_lines.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD D7E8-79AD-5E01-F0EC
BtScanRun::BtScanRun(const BtScanOrder& order) noexcept
    : listen_(core::convertTo<core::ms>(order.inquiry) +
              core::Delay<core::ms>{kBtScanTailMs})
{
}

// uses-cert: stamp GOLD 7F44-10F6-49B2-1B46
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

// uses-cert: stamp GOLD 7A31-0AE5-3CEE-CAD0
void BtScanRun::markSent(core::Instant<core::ms> now)
{
    if (step_ == Step::Start) {
        since_ = now;
        step_ = Step::AwaitStart;
    } else if (step_ == Step::Stop) {
        step_ = Step::AwaitStop;
    }
}

// uses-cert: stamp GOLD CEF9-D160-D195-797D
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

// uses-cert: stamp GOLD E3D1-6A44-8D47-82D6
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

// uses-cert: stamp GOLD DD15-57A0-4944-4BFC
void BtScanRun::tick(core::Instant<core::ms> now)
{
    if (isListening() && now - since_ >= listen_) {
        step_ = Step::Stop;
    }
}

// uses-cert: stamp GOLD F358-8608-9D52-4772
void BtScanRun::stop()
{
    failure_ = BtJobFailure::Aborted;
    if (step_ == Step::Start) {
        step_ = Step::Done;
    } else if (isListening()) {
        step_ = Step::Stop;
    }
}

// uses-cert: stamp GOLD 8029-484A-828D-85A5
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

// uses-cert: stamp GOLD 14FC-CAE6-3A36-21D7
std::size_t BtScanRun::discarded() const { return discarded_; }

// uses-cert: stamp GOLD C1AF-1ACC-15FC-9465
bool BtScanRun::isListening() const noexcept
{
    return step_ == Step::AwaitStart || step_ == Step::Listen;
}

// uses-cert: stamp GOLD A8BD-E3DB-BCDE-0BF7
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
