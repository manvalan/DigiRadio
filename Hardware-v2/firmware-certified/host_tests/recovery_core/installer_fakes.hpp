// uses-cert: stamp-file GOLD 238E-9F21-53A7-A653
/// @file
/// The ports of the installer in memory: what survives a restart.
#pragma once

#include <optional>
#include <span>

#include "boot/slot_table.hpp"
#include "core/monotonic_clock.hpp"
#include "fake_slot_flash.hpp"
#include "install_fixtures.hpp"
#include "recovery/installer_ports.hpp"

namespace recovery_test {

/// The record kept in NVS.
// uses-cert: stamp GOLD 1F34-0A9A-C430-FAC8
class FakeRecord final : public recovery::IInstallRecord {
public:
    /// The record.
    std::optional<recovery::InstallRecord> kept;
    /// True when saves fail.
    bool broken = false;
    /// Records saved.
    std::size_t saves = 0;

    /// What was saved last.
    // uses-cert: stamp GOLD 90EC-AE33-8451-1583
    std::optional<recovery::InstallRecord> read() const override
    {
        return kept;
    }

    /// Keeps the record, unless broken.
    // uses-cert: stamp GOLD D3CD-2BAF-5120-CD8C
    std::expected<void, recovery::RecordError> save(
        const recovery::InstallRecord& record) override
    {
        if (broken) {
            return std::unexpected(recovery::RecordError::Failed);
        }
        kept = record;
        ++saves;
        return {};
    }
};

/// The site and the buffer the download fills.
// uses-cert: stamp GOLD B067-0DB6-B5F9-6310
class FakeSource final : public recovery::IImageSource {
public:
    /// What the site serves.
    Bytes published = recoveryImage();
    /// The download buffer.
    Bytes buffer;
    /// True when downloads fail.
    bool offline = false;
    /// Downloads asked.
    std::size_t fetches = 0;

    /// Copies the published image into the buffer.
    // uses-cert: stamp GOLD 5C83-C08A-98D4-1F1B
    std::expected<void, recovery::DownloadError> fetch(
        const recovery::RecoveryEntry&) override
    {
        ++fetches;
        if (offline) {
            return std::unexpected(recovery::DownloadError::Failed);
        }
        buffer = published;
        return {};
    }

    /// The bytes downloaded.
    // uses-cert: stamp GOLD 1766-1089-062B-0AA2
    std::span<const std::byte> image() const override { return buffer; }

    /// Frees the buffer.
    // uses-cert: stamp GOLD 490C-7A7D-3976-5857
    void discard() override { buffer = Bytes(); }
};

/// The second buffer, which keeps the old image of the slot.
// uses-cert: stamp GOLD 6D3A-89E7-5108-2A6F
class FakeBackup final : public recovery::ISlotBackup {
public:
    /// True when there is no room.
    bool full = false;

    /// Room in place of what was kept, unless full.
    // uses-cert: stamp GOLD F6A6-6B40-2404-8904
    void reserve(std::size_t bytes) override
    {
        discard();
        buffer_.resize(full ? 0 : bytes);
    }

    /// The room reserved.
    // uses-cert: stamp GOLD CC7B-2258-4DDA-EEDC
    std::span<std::byte> room() const override { return buffer_; }

    /// The room holds the file of this digest.
    // uses-cert: stamp GOLD 6173-6809-DA6C-D1B9
    void keep(const core::Sha256Digest& fileDigest) override
    {
        digest_ = fileDigest;
    }

    /// The file kept.
    // uses-cert: stamp GOLD 6135-2C92-B401-5A41
    std::optional<recovery::SlotImage> kept() const override
    {
        if (!digest_) {
            return std::nullopt;
        }
        return recovery::SlotImage{buffer_, *digest_};
    }

    /// Frees the buffer.
    // uses-cert: stamp GOLD 9A73-4226-1781-E04F
    void discard() override
    {
        buffer_.clear();
        digest_.reset();
    }

private:
    /// The room is written through the port.
    mutable Bytes buffer_;
    std::optional<core::Sha256Digest> digest_;
};

/// The facts of a board that a test can change.
// uses-cert: stamp GOLD A837-A031-EE96-93B5
class FakeFacts final : public recovery::IInstallFacts {
public:
    /// The facts now.
    recovery::BoardFacts now = readyBoard();

    /// The facts set by the test.
    // uses-cert: stamp GOLD 6FA4-3F99-12B3-B2D0
    recovery::BoardFacts board() const override { return now; }
};

/// A clock that a test moves.
// uses-cert: stamp GOLD 320D-0040-0418-8417
class FakeClock final : public core::IMonotonicClock {
public:
    /// The instant of now.
    core::Instant<core::ms> at{core::Delay<core::ms>{0}};

    /// The instant set by the test.
    // uses-cert: stamp GOLD 6631-9F42-820D-03C0
    core::Instant<core::ms> now() const override { return at; }
};

/// Production running in the first slot, the flash under test in the second.
// uses-cert: stamp GOLD 6820-1100-A247-07DF
class FakeSlots final : public boot::ISlotTable {
public:
    /// Reads the second slot from this flash.
    // uses-cert: stamp GOLD 1081-F9A2-8125-67BA
    explicit FakeSlots(const FakeSlotFlash& flash) : flash_(&flash) {}

    /// Content of the second slot, if forced.
    std::optional<boot::SlotContent> forced;

    /// Describes one of the two slots.
    // uses-cert: stamp GOLD 6200-0BFE-C99B-E347
    std::expected<boot::SlotInfo, boot::SlotError> describe(
        boot::SlotNumber number) override
    {
        const bool running = number == runningIndex();
        const auto content = running ? boot::SlotContent::Production
                                     : forced.value_or(flash_->describe());
        return boot::SlotInfo::create(
            number, content,
            running ? boot::RunningState::Running
                    : boot::RunningState::NotRunning);
    }

    /// The first slot runs.
    // uses-cert: stamp GOLD 5F75-19D6-AF22-D09A
    boot::SlotNumber runningIndex() const override
    {
        return boot::SlotNumber{0};
    }

private:
    const FakeSlotFlash* flash_;
};

/// The parts of the radio that a restart does not keep, or that keep nothing.
// uses-cert: stamp GOLD 93D4-D983-4AAE-29B0
struct RadioRam {
    /// The copy of the old image.
    FakeBackup backup;
    /// The hasher.
    FakeSha256 sha;
};

/// The radio: everything here survives the installer, and all but the backup
/// survives a restart.
// uses-cert: stamp GOLD 49F1-FFAF-8719-6EE5
struct Radio : RadioRam {
    /// The board.
    FakeFacts facts;
    /// The NVS record.
    FakeRecord record;
    /// The site.
    FakeSource source;
    /// The second slot.
    FakeSlotFlash flash{oldRecoveryImage()};
    /// The slot table.
    FakeSlots slots{flash};
    /// The time since the start.
    FakeClock clock;

    /// The ports of an installer on this radio.
    // uses-cert: stamp GOLD D98D-231C-5F47-B339
    recovery::InstallerPorts ports() { return portsOver({flash, backup}); }

    /// The same, writing that slot.
    // uses-cert: stamp GOLD FA70-254B-0CF1-6D57
    recovery::InstallerPorts portsOver(const recovery::TargetSlot& target)
    {
        return {facts, slots, record, source, target, sha, clock};
    }
};

}  // namespace recovery_test
