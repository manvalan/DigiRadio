// uses-cert: stamp-file GOLD 7589-FA53-7E05-65B5
/// @file
/// The records the user saves in numbered slots, written at once on their
/// command.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <mutex>
#include <optional>
#include <span>

#include "dsp_ports/stored_record.hpp"

namespace dsp_ports {

/// Why a slot was not read or not changed.
enum class SlotError : std::uint8_t {
    /// The slot could not be read, so it is not written either.
    ReadFailed,
    /// A newer firmware wrote it; it is left as it is.
    NewerVersion,
    /// The write failed; what was there stays.
    WriteFailed,
};

/// The slots of one kind of record. Format gives the Value, the Slot with
/// its kFirstSlot, the key of every slot in kKeys and the Record codec.
/// Any task may call it: changes take turns, condition() never waits.
// uses-cert: stamp GOLD 6E77-8A5C-E3D3-8E1A
template <typename Format>
class SlotStore {
public:
    using Value = typename Format::Value;
    using Slot = typename Format::Slot;

    /// Works on that store, which must outlive this one.
    // uses-cert: stamp GOLD E925-3489-A707-CA7C
    explicit SlotStore(svc::IKeyValueStore& store) : store_(store) {}

    /// The value of the slot, or nothing when it is empty or corrupt.
    // uses-cert: stamp GOLD 2E16-A814-4E47-5597
    [[nodiscard]] std::expected<std::optional<Value>, SlotError> load(
        Slot slot)
    {
        const std::lock_guard lock(mutex_);
        const Found<Value> found = look(slot);
        if (const auto refusal = refusalOf(found.condition)) {
            return std::unexpected(*refusal);
        }
        return found.value;
    }

    /// Writes the value in the slot.
    // uses-cert: stamp GOLD C9E2-AADC-F9C0-EA41
    [[nodiscard]] std::expected<void, SlotError> save(Slot slot,
                                                      const Value& value)
    {
        const std::lock_guard lock(mutex_);
        if (const auto refusal = refusalOf(look(slot).condition)) {
            return std::unexpected(*refusal);
        }
        return write(slot, Format::Record::encode(value),
                     StoredCondition::Saved);
    }

    /// Empties the slot; an empty one is not written again.
    // uses-cert: stamp GOLD BA46-348D-2B45-00D5
    [[nodiscard]] std::expected<void, SlotError> clear(Slot slot)
    {
        const std::lock_guard lock(mutex_);
        const StoredCondition condition = look(slot).condition;
        if (const auto refusal = refusalOf(condition)) {
            return std::unexpected(*refusal);
        }
        if (condition == StoredCondition::Empty) {
            return {};
        }
        return write(slot, Format::Record::empty(), StoredCondition::Empty);
    }

    /// What the slot held when last read or written.
    // uses-cert: stamp GOLD F017-BF9F-5D55-F32C
    [[nodiscard]] StoredCondition condition(Slot slot) const
    {
        return conditions_[indexOf(slot)].load();
    }

    /// Reads every slot, so that condition() and worst() tell about all.
    // uses-cert: stamp GOLD 4518-2AC5-FC3C-A722
    void survey()
    {
        const std::lock_guard lock(mutex_);
        for (std::size_t at = 0; at < Format::kKeys.size(); ++at) {
            look(*Slot::make(static_cast<std::uint8_t>(
                Format::kFirstSlot + at)));
        }
    }

    /// The worst condition among the slots, in the order of
    /// StoredCondition; never waits.
    // uses-cert: stamp GOLD C68E-CCBC-C708-54A2
    [[nodiscard]] StoredCondition worst() const
    {
        StoredCondition found = StoredCondition::Unread;
        for (const auto& condition : conditions_) {
            found = std::max(found, condition.load());
        }
        return found;
    }

private:
    /// Why a slot in that condition is neither given nor changed, if so.
    // uses-cert: stamp GOLD CADA-A04D-AC24-E51E
    static std::optional<SlotError> refusalOf(StoredCondition condition)
    {
        if (condition == StoredCondition::NewerVersion) {
            return SlotError::NewerVersion;
        }
        if (condition == StoredCondition::ReadFailed) {
            return SlotError::ReadFailed;
        }
        return std::nullopt;
    }

    // uses-cert: stamp GOLD 513D-9FE7-D1D9-92BD
    static std::size_t indexOf(Slot slot)
    {
        return slot.value() - Format::kFirstSlot;
    }

    /// Reads the slot and remembers its condition.
    // uses-cert: stamp GOLD 7D8C-08AF-7D4C-3AF4
    Found<Value> look(Slot slot)
    {
        const Found<Value> found = readRecord<Value>(
            store_, Format::kKeys[indexOf(slot)], &Format::Record::decode);
        conditions_[indexOf(slot)].store(found.condition);
        return found;
    }

    /// Writes the bytes of the slot, which then is in that condition.
    // uses-cert: stamp GOLD 9571-3AB4-D7B5-6303
    std::expected<void, SlotError> write(Slot slot,
                                         std::span<const std::uint8_t> bytes,
                                         StoredCondition after)
    {
        if (!store_.write(Format::kKeys[indexOf(slot)], bytes)) {
            return std::unexpected(SlotError::WriteFailed);
        }
        conditions_[indexOf(slot)].store(after);
        return {};
    }

    svc::IKeyValueStore& store_;
    std::array<std::atomic<StoredCondition>, Format::kKeys.size()>
        conditions_{};
    std::mutex mutex_;
};

}  // namespace dsp_ports
