// uses-cert: stamp-file GOLD 61B1-B40A-E34E-4BCB
/// @file
/// The power of the board, which a test cuts at one persistent operation,
/// and the ports that draw from it.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "installer_fakes.hpp"

namespace recovery_test {

/// What an erase, a write or a save gets: the power, the last of it, which
/// does part of the work, or none.
enum class Supply { Steady, Failing, Off };

/// Whether the operation that loses the power does part of its work.
enum class Tear { Clean, Torn };

/// Counts the persistent operations and cuts the power at one of them.
// uses-cert: stamp GOLD 68C5-A718-DD1B-FBCA
class PowerCut {
public:
    /// Cuts the power at the operation after this many.
    // uses-cert: stamp GOLD A3CD-4EB6-EF17-E81D
    void cutAfter(std::size_t operations, Tear tear)
    {
        left_ = operations;
        tear_ = tear;
    }

    /// Gives the power back, for good.
    // uses-cert: stamp GOLD C81A-0A3B-9188-1FB5
    void restore() { left_.reset(); }

    /// The supply of the next operation.
    // uses-cert: stamp GOLD 85BB-B96A-80DB-571E
    Supply next() const
    {
        if (!left_ || *left_ > 0) {
            return Supply::Steady;
        }
        return tear_ == Tear::Torn ? Supply::Failing : Supply::Off;
    }

    /// Counts one operation.
    // uses-cert: stamp GOLD 3982-0BA6-06A8-04BB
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
// uses-cert: stamp GOLD 0CB7-7788-9AD5-E168
class CutFlash final : public recovery::ISlotFlash {
public:
    /// This slot, fed by this power.
    // uses-cert: stamp GOLD EE2D-39AE-739C-6EED
    CutFlash(FakeSlotFlash& slot, PowerCut& power)
        : slot_(&slot), power_(&power)
    {
    }

    /// Makes the first sector be written after a byte of the body went wrong.
    // uses-cert: stamp GOLD 70B2-461C-3E63-91D4
    void wear() { worn_ = true; }

    /// Makes the next write of the first sector fail, with power left.
    // uses-cert: stamp GOLD CBAA-348F-EEC0-4C2F
    void glitch() { failingHead_ = heads_.size() + 1; }

    /// Keeps the named slot; it draws no power.
    // uses-cert: stamp GOLD 22DF-0F7B-01F7-4172
    void aim(const std::optional<recovery::RecoverySlot>& slot) override
    {
        slot_->aim(slot);
    }

    /// The bytes at that place; reading draws no power.
    // uses-cert: stamp GOLD D877-1D21-A132-1A04
    Result read(recovery::SlotOffset at,
                std::span<std::byte> into) const override
    {
        return slot_->read(at, into);
    }

    /// Erases the block, or its far part, or nothing.
    // uses-cert: stamp GOLD AB98-D985-7C11-6970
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
    // uses-cert: stamp GOLD 621A-70D7-D8B2-4936
    Result write(recovery::SlotOffset at,
                 std::span<const std::byte> data) override
    {
        const Supply supply = power_->next();
        power_->spend();
        if (at.fromStart.value() == 0 && headFails(supply)) {
            return std::unexpected(recovery::SlotFlashError::Failed);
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
    // uses-cert: stamp GOLD 99E2-C6BD-026B-331D
    std::expected<core::Sha256Digest, recovery::SlotFlashError> fileDigest(
        recovery::ImageSize length) const override
    {
        return slot_->fileDigest(length);
    }

    /// The digest of the image of the slot.
    // uses-cert: stamp GOLD 9506-7A2B-EC75-B5DC
    std::expected<core::Sha256Digest, recovery::SlotFlashError> imageDigest()
        const override
    {
        return slot_->imageDigest();
    }

private:
    /// A write of the first sector: the slot may go wrong before it, and it
    /// may be the one that glitches.
    // uses-cert: stamp GOLD 24C7-9C53-3AA2-5699
    bool headFails(Supply supply)
    {
        if (worn_) {
            slot_->corrupt(kChunk);
        }
        heads_.push_back(supply);
        return supply == Supply::Steady && heads_.size() == failingHead_;
    }

    /// The part of an erase that the failing power does.
    // uses-cert: stamp GOLD 6EA5-8C1B-0C4B-D2BD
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
    std::size_t failingHead_ = 0;
    std::vector<Supply> heads_;
};

/// The record behind the power: a save that loses it keeps nothing.
// uses-cert: stamp GOLD BDAA-B77C-0571-0BF3
class CutRecord final : public recovery::IInstallRecord {
public:
    /// This record, fed by this power.
    // uses-cert: stamp GOLD 69AE-88D9-AA83-2C2C
    CutRecord(FakeRecord& record, PowerCut& power)
        : record_(&record), power_(&power)
    {
    }

    /// What was saved last.
    // uses-cert: stamp GOLD 3298-C4A7-521B-9B8C
    std::optional<recovery::InstallRecord> read() const override
    {
        return record_->read();
    }

    /// Saves, while there is power.
    // uses-cert: stamp GOLD 6F6D-8372-C6ED-1F98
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
