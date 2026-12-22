// uses-cert: stamp-file GOLD 66BF-8A16-949D-583C
/// @file
/// In-memory fakes of the boot-path interfaces, shared by the host tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "boot/button.hpp"
#include "boot/boot_constants.hpp"
#include "boot/delay.hpp"
#include "boot/partition_constants.hpp"
#include "boot/reset_history.hpp"
#include "boot/slot_info.hpp"
#include "boot/slot_table.hpp"

namespace fakes {

/// Ordered record of the calls made on every fake, shared by one test.
// uses-cert: stamp GOLD BDA6-BB5F-311C-53E2
class CallLog {
public:
    /// Appends one call, written as "component.method".
    // uses-cert: stamp GOLD 3C98-C681-FD04-B03B
    void record(std::string_view call) { calls_.emplace_back(call); }

    /// Every call so far, in the order they happened.
    // uses-cert: stamp GOLD B038-C74E-11DB-1A02
    [[nodiscard]] const std::vector<std::string>& calls() const noexcept
    {
        return calls_;
    }

    /// Number of calls equal to the given one.
    // uses-cert: stamp GOLD 51BC-B4BB-7D29-B9D5
    [[nodiscard]] std::size_t countOf(std::string_view call) const noexcept
    {
        std::size_t count = 0;
        for (const auto& entry : calls_) {
            count += entry == call ? 1 : 0;
        }
        return count;
    }

    /// Position of the first call equal to the given one, or npos.
    // uses-cert: stamp GOLD 39FD-689F-A4C6-50E5
    [[nodiscard]] std::size_t indexOf(std::string_view call) const noexcept
    {
        for (std::size_t index = 0; index < calls_.size(); ++index) {
            if (calls_[index] == call) {
                return index;
            }
        }
        return std::string::npos;
    }

private:
    std::vector<std::string> calls_;
};

/// Reset history kept in memory, with switchable write failures.
// uses-cert: stamp GOLD 1E62-D5DA-ADE6-FBD3
class FakeResetHistory : public boot::IResetHistory {
public:
    /// Binds the history to the shared call log.
    // uses-cert: stamp GOLD BA77-757D-F880-3DF2
    explicit FakeResetHistory(CallLog& log) noexcept : log_(log) {}

    /// Sets the cause of the reset that the next boot will see.
    // uses-cert: stamp GOLD 2026-7743-AF8B-F830
    void setLastReset(boot::ResetKind kind) noexcept { reset_ = kind; }

    /// Makes every later write of the counter fail.
    // uses-cert: stamp GOLD A7B6-EE4A-11D9-1E78
    void failWrites() noexcept { writesFail_ = true; }

    /// Lets the writes succeed again.
    // uses-cert: stamp GOLD C82B-ED59-8230-E759
    void restoreWrites() noexcept { writesFail_ = false; }

    /// Sets the abnormal-reset counter the boot starts with.
    // uses-cert: stamp GOLD 3176-DFC2-1F46-8757
    void setAbnormalCount(std::uint8_t count) noexcept { count_ = count; }

    /// Cause of the reset that started the current boot.
    // uses-cert: stamp GOLD D526-D62C-006D-133B
    [[nodiscard]] boot::ResetKind lastReset() const noexcept override
    {
        log_.record("history.lastReset");
        return reset_;
    }

    /// Makes every later read of the counter fail.
    // uses-cert: stamp GOLD 2A39-E797-27A1-7F89
    void failReads() noexcept { readsFail_ = true; }

    /// Abnormal resets in a row, as last stored, or a read failure.
    [[nodiscard]] std::expected<std::uint8_t, boot::HistoryError>
    // uses-cert: stamp GOLD 7293-17B3-6326-FFF4
    abnormalCount() const noexcept override
    {
        if (readsFail_) {
            return std::unexpected(boot::HistoryError::ReadFailed);
        }
        return count_;
    }

    /// Stores the counter unless writes were set to fail.
    // uses-cert: stamp GOLD 80D6-1DCB-91DF-2683
    [[nodiscard]] std::expected<void, boot::HistoryError> storeAbnormalCount(
        std::uint8_t count) noexcept override
    {
        if (writesFail_) {
            return std::unexpected(boot::HistoryError::WriteFailed);
        }
        count_ = count;
        return {};
    }

private:
    CallLog& log_;
    boot::ResetKind reset_ = boot::ResetKind::PowerOn;
    std::uint8_t count_ = 0;
    bool writesFail_ = false;
    bool readsFail_ = false;
};

/// BOOT button that always reads the same level.
// uses-cert: stamp GOLD C764-5FAE-28B7-DCA8
class FakeButton : public boot::IButton {
public:
    /// Binds the button to the log and to the level it always reads.
    // uses-cert: stamp GOLD B6BC-7014-2B24-CCD7
    FakeButton(CallLog& log, boot::ButtonLevel level) noexcept
        : log_(log), level_(level) {}

    /// Level of the button; every read is logged.
    // uses-cert: stamp GOLD 0BE6-03F2-B96C-42CF
    [[nodiscard]] boot::ButtonLevel read() const override
    {
        log_.record("button.read");
        return level_;
    }

private:
    CallLog& log_;
    boot::ButtonLevel level_;
};

/// Delay that records how long each wait lasts, without waiting.
// uses-cert: stamp GOLD 2455-911D-0388-9DFA
class FakeDelay : public boot::IDelay {
public:
    /// Binds the delay to the shared call log.
    // uses-cert: stamp GOLD 0A6F-0786-EF5B-D0C7
    explicit FakeDelay(CallLog& log) noexcept : log_(log) {}

    /// Records one wait; no time passes.
    // uses-cert: stamp GOLD 5A7B-84F4-B20A-9D1D
    void wait(core::Delay<core::ms> duration) override
    {
        log_.record("delay.wait");
        lastWait_ = duration;
    }

    /// Length of the last wait.
    // uses-cert: stamp GOLD AC0C-945F-CB73-8FF5
    [[nodiscard]] core::Delay<core::ms> lastWait() const noexcept
    {
        return lastWait_;
    }

private:
    CallLog& log_;
    core::Delay<core::ms> lastWait_{0};
};

/// One OTA slot as the fake table describes it.
// uses-cert: stamp GOLD 49EE-FF38-CC88-B777
struct FakeSlot {
    /// Content the slot reports.
    boot::SlotContent content = boot::SlotContent::Empty;
    /// True when reading the slot fails.
    bool readFails = false;
    /// Content the slot takes after its next read, when set.
    std::optional<boot::SlotContent> nextContent;
};

/// Slot table with scripted contents and read failures.
// uses-cert: stamp GOLD 1BE7-859C-8334-9E62
class FakeSlotTable : public boot::ISlotTable {
public:
    /// Binds the table to the shared call log.
    // uses-cert: stamp GOLD 995C-2C06-D59C-97BC
    explicit FakeSlotTable(CallLog& log) noexcept : log_(log) {}

    /// Sets what a slot holds.
    // uses-cert: stamp GOLD BA5C-5B71-9397-9C65
    void setContent(std::uint8_t index, boot::SlotContent content) noexcept
    {
        slots_[index].content = content;
    }

    /// Makes every read of a slot fail.
    // uses-cert: stamp GOLD 6991-28B8-B7C4-5602
    void failRead(std::uint8_t index) noexcept
    {
        slots_[index].readFails = true;
    }

    /// Makes the slot hold a different content from its next read on.
    // uses-cert: stamp GOLD D587-670F-C533-5AC5
    void changeAfterNextRead(std::uint8_t index, boot::SlotContent content)
    {
        slots_[index].nextContent = content;
    }

    /// Describes the slot; each read is logged.
    // uses-cert: stamp GOLD 5CE3-B3F9-2782-D34E
    [[nodiscard]] std::expected<boot::SlotInfo, boot::SlotError> describe(
        boot::SlotNumber number) override
    {
        const std::uint8_t index = number.value();
        log_.record("slots.describe");
        if (index >= boot::kOtaSlotCount) {
            return std::unexpected(boot::SlotError::IndexOutOfRange);
        }
        return describeSlot(index);
    }

    /// Index of the slot the running image came from.
    // uses-cert: stamp GOLD 3E95-7FA5-D257-CC5C
    [[nodiscard]] boot::SlotNumber runningIndex() const override
    {
        return boot::SlotNumber{running_};
    }

    /// Makes the slot with the given index the running one.
    // uses-cert: stamp GOLD 3E93-9297-8247-D433
    void setRunning(std::uint8_t index) noexcept { running_ = index; }

private:
    // uses-cert: stamp GOLD 2BA0-96CA-6DE1-A8C5
    [[nodiscard]] std::expected<boot::SlotInfo, boot::SlotError> describeSlot(
        std::uint8_t index) noexcept
    {
        FakeSlot& slot = slots_[index];
        if (slot.readFails) {
            return std::unexpected(boot::SlotError::ReadFailed);
        }
        const boot::SlotContent content = slot.content;
        if (slot.nextContent) {
            slot.content = *slot.nextContent;
            slot.nextContent.reset();
        }
        const auto state = index == running_ ? boot::RunningState::Running
                                             : boot::RunningState::NotRunning;
        return boot::SlotInfo::create(boot::SlotNumber{index}, content, state);
    }

    CallLog& log_;
    std::array<FakeSlot, boot::kOtaSlotCount> slots_{};
    std::uint8_t running_ = 0;
};

/// Arranges the board as it is after a boot from the safe image: the safe
/// image runs from slot 1 and slot 0 holds nothing.
// uses-cert: stamp GOLD 5415-1BFA-E4E4-1DD4
inline void arrangeSafeRunning(FakeSlotTable& slots)
{
    slots.setRunning(1);
    slots.setContent(1, boot::SlotContent::Safe);
    slots.setContent(0, boot::SlotContent::Empty);
}

/// Arranges the board with the production image running from slot 0 and the
/// safe image idle in slot 1.
// uses-cert: stamp GOLD 06FA-5DD0-6003-4133
inline void arrangeProductionRunningBesideSafe(FakeSlotTable& slots)
{
    slots.setRunning(0);
    slots.setContent(0, boot::SlotContent::Production);
    slots.setContent(1, boot::SlotContent::Safe);
}

}  // namespace fakes
