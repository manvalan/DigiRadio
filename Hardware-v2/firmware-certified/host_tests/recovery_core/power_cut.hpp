// uses-cert: stamp-file GOLD CA63-58A9-ED4E-AF5E
/// @file
/// The power of the board, which a test cuts at one persistent operation,
/// and the ports that draw from it.
#pragma once

#include <cstddef>
#include <optional>

#include "installer_fakes.hpp"

namespace recovery_test {

/// What an erase, a write or a save gets: the power, the last of it, which
/// does part of the work, or none.
enum class Supply { Steady, Failing, Off };

/// Whether the operation that loses the power does part of its work.
enum class Tear { Clean, Torn };

/// Counts the persistent operations and cuts the power at one of them.
// uses-cert: stamp GOLD C584-EDC8-5682-06CB
class PowerCut {
public:
    /// Cuts the power at the operation after this many.
    // uses-cert: stamp GOLD 7D48-D447-84D0-391E
    void cutAfter(std::size_t operations, Tear tear)
    {
        left_ = operations;
        tear_ = tear;
    }

    /// Gives the power back, for good.
    // uses-cert: stamp GOLD 205D-392F-5EAD-D713
    void restore() { left_.reset(); }

    /// The supply of the next operation.
    // uses-cert: stamp GOLD 5E8F-F1CA-4574-B57C
    Supply next() const
    {
        if (!left_ || *left_ > 0) {
            return Supply::Steady;
        }
        return tear_ == Tear::Torn ? Supply::Failing : Supply::Off;
    }

    /// Counts one operation.
    // uses-cert: stamp GOLD 7384-53C0-00B7-F0A1
    void spend()
    {
        if (left_ && *left_ > 0) {
            --*left_;
        } else {
            tear_ = Tear::Clean;
        }
    }

private:
    std::optional<std::size_t> left_;
    Tear tear_ = Tear::Clean;
};

/// The slot behind the power: a torn erase leaves the first sector of the
/// block, or the first half of a sector; a torn write stores its first half.
// uses-cert: stamp GOLD ADA9-6AC9-9A71-524A
class CutFlash final : public recovery::ISlotFlash {
public:
    /// This slot, fed by this power.
    // uses-cert: stamp GOLD 3907-0807-2728-AB98
    CutFlash(FakeSlotFlash& slot, PowerCut& power)
        : slot_(&slot), power_(&power)
    {
    }

    /// Makes the first sector be written after a byte of the body went wrong.
    // uses-cert: stamp GOLD 5424-1A3B-DAEE-1EA0
    void wear() { worn_ = true; }

    /// Erases the block, or its far part, or nothing.
    // uses-cert: stamp GOLD A44D-869D-E57D-331F
    Result erase(recovery::SlotOffset at, recovery::EraseChunk chunk) override
    {
        const Supply supply = power_->next();
        power_->spend();
        if (supply == Supply::Steady) {
            return slot_->erase(at, chunk);
        }
        if (supply == Supply::Failing) {
            tornErase(at, chunk);
        }
        return std::unexpected(recovery::SlotFlashError::Failed);
    }

    /// Writes the bytes, or half of them, or nothing.
    // uses-cert: stamp GOLD 3498-7D1D-0D14-4C0F
    Result write(recovery::SlotOffset at,
                 std::span<const std::byte> data) override
    {
        const Supply supply = power_->next();
        power_->spend();
        if (worn_ && at.fromStart.value() == 0) {
            slot_->corrupt(kChunk);
        }
        if (supply == Supply::Steady) {
            return slot_->write(at, data);
        }
        if (supply == Supply::Failing) {
            static_cast<void>(slot_->write(at, data.first(data.size() / 2)));
        }
        return std::unexpected(recovery::SlotFlashError::Failed);
    }

    /// The digest of the slot.
    // uses-cert: stamp GOLD B737-9304-0E42-664A
    std::expected<core::Sha256Digest, recovery::SlotFlashError> fileDigest(
        recovery::ImageSize length) const override
    {
        return slot_->fileDigest(length);
    }

    /// The digest of the image of the slot.
    // uses-cert: stamp GOLD DE20-812C-AFA8-4782
    std::expected<core::Sha256Digest, recovery::SlotFlashError> imageDigest()
        const override
    {
        return slot_->imageDigest();
    }

private:
    /// The part of an erase that the failing power does.
    // uses-cert: stamp GOLD A150-75CE-2858-53D1
    void tornErase(recovery::SlotOffset at, recovery::EraseChunk chunk)
    {
        const auto whole = chunk.length;
        const auto kept = whole > kSector ? kSector
                                          : core::Size<core::bytes>{
                                                whole.value() / 2};
        static_cast<void>(slot_->erase({at.fromStart + kept},
                                       {whole - kept}));
    }

    FakeSlotFlash* slot_;
    PowerCut* power_;
    bool worn_ = false;
};

/// The record behind the power: a save that loses it keeps nothing.
// uses-cert: stamp GOLD DA5C-6048-934B-8076
class CutRecord final : public recovery::IInstallRecord {
public:
    /// This record, fed by this power.
    // uses-cert: stamp GOLD 49C8-C617-2491-5C97
    CutRecord(FakeRecord& record, PowerCut& power)
        : record_(&record), power_(&power)
    {
    }

    /// What was saved last.
    // uses-cert: stamp GOLD E594-9441-49CF-7092
    std::optional<recovery::InstallRecord> read() const override
    {
        return record_->read();
    }

    /// Saves, while there is power.
    // uses-cert: stamp GOLD 91B6-4C7A-2428-20F2
    std::expected<void, recovery::RecordError> save(
        const recovery::InstallRecord& record) override
    {
        const Supply supply = power_->next();
        power_->spend();
        if (supply != Supply::Steady) {
            return std::unexpected(recovery::RecordError::Failed);
        }
        return record_->save(record);
    }

private:
    FakeRecord* record_;
    PowerCut* power_;
};

}  // namespace recovery_test
