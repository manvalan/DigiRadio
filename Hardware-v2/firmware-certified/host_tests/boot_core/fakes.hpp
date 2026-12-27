// uses-cert: stamp-file GOLD E05F-9BB1-1C00-2F73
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
// uses-cert: stamp GOLD 9E5B-EF48-D13A-1301
class CallLog {
public:
    /// Appends one call, written as "component.method".
    // uses-cert: stamp GOLD 3FE2-3E37-7FDB-F866
    void record(std::string_view call) { calls_.emplace_back(call); }

    /// Every call so far, in the order they happened.
    // uses-cert: stamp GOLD 0EF7-DEAE-75B7-4FA7
    [[nodiscard]] const std::vector<std::string>& calls() const noexcept
    {
        return calls_;
    }

    /// Number of calls equal to the given one.
    // uses-cert: stamp GOLD 9019-516B-0E9B-205E
    [[nodiscard]] std::size_t countOf(std::string_view call) const noexcept
    {
        std::size_t count = 0;
        for (const auto& entry : calls_) {
            count += entry == call ? 1 : 0;
        }
        return count;
    }

    /// Position of the first call equal to the given one, or npos.
    // uses-cert: stamp GOLD B553-D748-99D0-3883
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
// uses-cert: stamp GOLD A1B3-1F5A-8D0B-DA0C
class FakeResetHistory : public boot::IResetHistory {
public:
    /// Binds the history to the shared call log.
    // uses-cert: stamp GOLD 0488-40B6-1FFE-741F
    explicit FakeResetHistory(CallLog& log) noexcept : log_(log) {}

    /// Sets the cause of the reset that the next boot will see.
    // uses-cert: stamp GOLD B113-2AF8-16E2-5984
    void setLastReset(boot::ResetKind kind) noexcept { reset_ = kind; }

    /// Makes every later write of the counter fail.
    // uses-cert: stamp GOLD 6F68-2F76-6E75-BB1A
    void failWrites() noexcept { writesFail_ = true; }

    /// Lets the writes succeed again.
    // uses-cert: stamp GOLD 7457-9123-7788-DD93
    void restoreWrites() noexcept { writesFail_ = false; }

    /// Writes of the counter asked so far.
    // uses-cert: stamp GOLD F179-AE61-6326-E9BB
    [[nodiscard]] std::size_t writes() const noexcept { return writes_; }

    /// Sets the abnormal-reset counter the boot starts with.
    // uses-cert: stamp GOLD 850D-258C-2487-7196
    void setAbnormalCount(std::uint8_t count) noexcept { count_ = count; }

    /// Cause of the reset that started the current boot.
    // uses-cert: stamp GOLD 7DED-621B-F607-277A
    [[nodiscard]] boot::ResetKind lastReset() const noexcept override
    {
        log_.record("history.lastReset");
        return reset_;
    }

    /// Makes every later read of the counter fail.
    // uses-cert: stamp GOLD B23E-1F09-2571-EDF1
    void failReads() noexcept { readsFail_ = true; }

    /// Abnormal resets in a row, as last stored, or a read failure.
    [[nodiscard]] std::expected<std::uint8_t, boot::HistoryError>
    // uses-cert: stamp GOLD 6FA7-E155-847B-A85B
    abnormalCount() const noexcept override
    {
        if (readsFail_) {
            return std::unexpected(boot::HistoryError::ReadFailed);
        }
        return count_;
    }

    /// Stores the counter unless writes were set to fail.
    // uses-cert: stamp GOLD CE37-5559-359F-1184
    [[nodiscard]] std::expected<void, boot::HistoryError> storeAbnormalCount(
        std::uint8_t count) noexcept override
    {
        ++writes_;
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
    std::size_t writes_ = 0;
};

/// BOOT button that always reads the same level.
// uses-cert: stamp GOLD 576A-13A7-23D8-BB2B
class FakeButton : public boot::IButton {
public:
    /// Binds the button to the log and to the level it always reads.
    // uses-cert: stamp GOLD 56DC-956D-D60F-605B
    FakeButton(CallLog& log, boot::ButtonLevel level) noexcept
        : log_(log), level_(level) {}

    /// Level of the button; every read is logged.
    // uses-cert: stamp GOLD 5A95-12A5-757D-F3B2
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
// uses-cert: stamp GOLD C392-4ECE-FB15-9564
class FakeDelay : public boot::IDelay {
public:
    /// Binds the delay to the shared call log.
    // uses-cert: stamp GOLD 912D-15F0-A0B0-F9A7
    explicit FakeDelay(CallLog& log) noexcept : log_(log) {}

    /// Records one wait; no time passes.
    // uses-cert: stamp GOLD CB33-43C2-B14C-BF99
    void wait(core::Delay<core::ms> duration) override
    {
        log_.record("delay.wait");
        lastWait_ = duration;
    }

    /// Length of the last wait.
    // uses-cert: stamp GOLD B82D-0861-0E26-B866
    [[nodiscard]] core::Delay<core::ms> lastWait() const noexcept
    {
        return lastWait_;
    }

private:
    CallLog& log_;
    core::Delay<core::ms> lastWait_{0};
};

/// One OTA slot as the fake table describes it.
// uses-cert: stamp GOLD D231-F901-5E7A-FDE0
struct FakeSlot {
    /// Content the slot reports.
    boot::SlotContent content = boot::SlotContent::Empty;
    /// True when reading the slot fails.
    bool readFails = false;
    /// Content the slot takes after its next read, when set.
    std::optional<boot::SlotContent> nextContent;
};

/// Slot table with scripted contents and read failures.
// uses-cert: stamp GOLD B9A0-BC1C-2B63-1484
class FakeSlotTable : public boot::ISlotTable {
public:
    /// Binds the table to the shared call log.
    // uses-cert: stamp GOLD 8712-4799-B93D-49CD
    explicit FakeSlotTable(CallLog& log) noexcept : log_(log) {}

    /// Sets what a slot holds.
    // uses-cert: stamp GOLD F127-26D2-4E6D-3CF4
    void setContent(std::uint8_t index, boot::SlotContent content) noexcept
    {
        slots_[index].content = content;
    }

    /// Makes every read of a slot fail.
    // uses-cert: stamp GOLD BC63-5845-C2A7-DF30
    void failRead(std::uint8_t index) noexcept
    {
        slots_[index].readFails = true;
    }

    /// Makes the slot hold a different content from its next read on.
    // uses-cert: stamp GOLD 3529-9054-DA3A-BA6B
    void changeAfterNextRead(std::uint8_t index, boot::SlotContent content)
    {
        slots_[index].nextContent = content;
    }

    /// Describes the slot; each read is logged.
    // uses-cert: stamp GOLD CAC1-5FB8-374E-3F18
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
    // uses-cert: stamp GOLD AAA6-1FDD-01F1-EAF4
    [[nodiscard]] boot::SlotNumber runningIndex() const override
    {
        return boot::SlotNumber{running_};
    }

    /// Makes the slot with the given index the running one.
    // uses-cert: stamp GOLD 5B62-E1BF-0D95-EC0A
    void setRunning(std::uint8_t index) noexcept { running_ = index; }

private:
    // uses-cert: stamp GOLD 9FA1-5C57-78A1-BF98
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
// uses-cert: stamp GOLD BFFE-C6E1-8444-F3A1
inline void arrangeSafeRunning(FakeSlotTable& slots)
{
    slots.setRunning(1);
    slots.setContent(1, boot::SlotContent::Safe);
    slots.setContent(0, boot::SlotContent::Empty);
}

/// Arranges the board with the production image running from slot 0 and the
/// safe image idle in slot 1.
// uses-cert: stamp GOLD 8B20-2C5F-A9B5-C8A0
inline void arrangeProductionRunningBesideSafe(FakeSlotTable& slots)
{
    slots.setRunning(0);
    slots.setContent(0, boot::SlotContent::Production);
    slots.setContent(1, boot::SlotContent::Safe);
}

}  // namespace fakes
