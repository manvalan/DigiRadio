// uses-cert: stamp-file GOLD 1517-8AE4-D3C6-6723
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
// uses-cert: stamp GOLD D168-05B5-5D02-8DC2
class FakeRecord final : public recovery::IInstallRecord {
public:
    /// The record.
    std::optional<recovery::InstallRecord> kept;
    /// True when saves fail.
    bool broken = false;
    /// Records saved.
    std::size_t saves = 0;

    /// What was saved last.
    // uses-cert: stamp GOLD 1821-C4E7-BDB2-CB9B
    std::optional<recovery::InstallRecord> read() const override
    {
        return kept;
    }

    /// Keeps the record, unless broken.
    // uses-cert: stamp GOLD 5EBC-7874-EC3F-C546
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
// uses-cert: stamp GOLD 0B15-227C-DC62-1568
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
    // uses-cert: stamp GOLD 79FC-45AD-9465-6D6B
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
    // uses-cert: stamp GOLD EA8B-7A74-8273-E559
    std::span<const std::byte> image() const override { return buffer; }

    /// Frees the buffer.
    // uses-cert: stamp GOLD C397-A42C-709E-1355
    void discard() override { buffer = Bytes(); }
};

/// The second buffer, which keeps the old image of the slot.
// uses-cert: stamp GOLD E35C-BCD6-0DAD-CDBE
class FakeBackup final : public recovery::ISlotBackup {
public:
    /// True when there is no room.
    bool full = false;

    /// Room in place of what was kept, unless full.
    // uses-cert: stamp GOLD 93ED-B774-D9E9-25F5
    void reserve(std::size_t bytes) override
    {
        discard();
        buffer_.resize(full ? 0 : bytes);
    }

    /// The room reserved.
    // uses-cert: stamp GOLD D49D-AE15-3496-C40A
    std::span<std::byte> room() const override { return buffer_; }

    /// The room holds the file of this digest.
    // uses-cert: stamp GOLD 80E1-F934-647C-C59E
    void keep(const core::Sha256Digest& fileDigest) override
    {
        digest_ = fileDigest;
    }

    /// The file kept.
    // uses-cert: stamp GOLD 7192-225C-1301-329E
    std::optional<recovery::SlotImage> kept() const override
    {
        if (!digest_) {
            return std::nullopt;
        }
        return recovery::SlotImage{buffer_, *digest_};
    }

    /// Frees the buffer.
    // uses-cert: stamp GOLD 6E6D-6586-C3DD-9A21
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
// uses-cert: stamp GOLD 3B90-4A0D-7385-799A
class FakeFacts final : public recovery::IInstallFacts {
public:
    /// The facts now.
    recovery::BoardFacts now = readyBoard();

    /// The facts set by the test.
    // uses-cert: stamp GOLD CA83-B574-EBF0-5550
    recovery::BoardFacts board() const override { return now; }
};

/// A clock that a test moves.
// uses-cert: stamp GOLD 6A86-B62A-F678-E96E
class FakeClock final : public core::IMonotonicClock {
public:
    /// The instant of now.
    core::Instant<core::ms> at{core::Delay<core::ms>{0}};

    /// The instant set by the test.
    // uses-cert: stamp GOLD B10E-98EE-E95E-04B9
    core::Instant<core::ms> now() const override { return at; }
};

/// Production running in the first slot, the flash under test in the second.
// uses-cert: stamp GOLD FFF8-B3D5-0151-0E8D
class FakeSlots final : public boot::ISlotTable {
public:
    /// Reads the second slot from this flash.
    // uses-cert: stamp GOLD 93FE-5A87-143C-43A6
    explicit FakeSlots(const FakeSlotFlash& flash) : flash_(&flash) {}

    /// Content of the second slot, if forced.
    std::optional<boot::SlotContent> forced;

    /// Describes one of the two slots.
    // uses-cert: stamp GOLD 472A-84FB-299B-1ABE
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
    // uses-cert: stamp GOLD 669D-3CC1-6BB4-076B
    boot::SlotNumber runningIndex() const override
    {
        return boot::SlotNumber{0};
    }

private:
    const FakeSlotFlash* flash_;
};

/// The parts of the radio that a restart does not keep, or that keep nothing.
// uses-cert: stamp GOLD 59A8-3181-1B4F-0312
struct RadioRam {
    /// The copy of the old image.
    FakeBackup backup;
    /// The hasher.
    FakeSha256 sha;
    /// Who has the safe slot.
    boot::SafeSlotArbiter arbiter;
};

/// The radio: everything here survives the installer, and all but the backup
/// survives a restart.
// uses-cert: stamp GOLD FC4C-04EC-8977-D367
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
    // uses-cert: stamp GOLD AC82-5ACF-D1C9-177C
    recovery::InstallerPorts ports()
    {
        return portsOver({flash, backup, arbiter});
    }

    /// The same, writing that slot.
    // uses-cert: stamp GOLD 1FAD-5176-80A3-2AA4
    recovery::InstallerPorts portsOver(const recovery::TargetSlot& target)
    {
        return {facts, slots, record, source, target, sha, clock};
    }
};

}  // namespace recovery_test
