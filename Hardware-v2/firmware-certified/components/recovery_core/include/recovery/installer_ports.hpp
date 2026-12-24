// uses-cert: stamp-file GOLD 2DE2-8249-5873-4D82
/// @file
/// Everything the installer asks of the radio.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "boot/safe_slot_arbiter.hpp"
#include "boot/slot_table.hpp"
#include "core/monotonic_clock.hpp"
#include "recovery/board_facts.hpp"
#include "recovery/install_record.hpp"
#include "recovery/recovery_entry.hpp"
#include "recovery/sha256.hpp"
#include "recovery/slot_backup.hpp"
#include "recovery/slot_flash.hpp"

namespace recovery {

/// Why the record could not be saved.
enum class RecordError : std::uint8_t { Failed };

/// Why the image could not be downloaded.
enum class DownloadError : std::uint8_t { Failed };

/// The record of the installation, kept across restarts.
// uses-cert: stamp GOLD 2F31-B938-989E-0485
class IInstallRecord {
public:
    /// Lets the concrete store release its resources.
    virtual ~IInstallRecord() = default;

    /// The record saved last, if there is a readable one.
    [[nodiscard]] virtual std::optional<InstallRecord> read() const = 0;

    /// Saves the record in place of the earlier one.
    [[nodiscard]] virtual std::expected<void, RecordError> save(
        const InstallRecord& record) = 0;
};

/// The download of an image into a buffer the source owns.
// uses-cert: stamp GOLD B0CD-B2DE-6CAB-616D
class IImageSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IImageSource() = default;

    /// Fills the buffer with the image of the entry.
    [[nodiscard]] virtual std::expected<void, DownloadError> fetch(
        const RecoveryEntry& entry) = 0;

    /// The bytes downloaded, valid until discard().
    [[nodiscard]] virtual std::span<const std::byte> image() const = 0;

    /// Frees the buffer.
    virtual void discard() = 0;
};

/// The facts of the board, read when they are asked.
// uses-cert: stamp GOLD 9B14-AE93-953A-4CEF
class IInstallFacts {
public:
    /// Lets the concrete source release its resources.
    virtual ~IInstallFacts() = default;

    /// The board now.
    [[nodiscard]] virtual BoardFacts board() const = 0;
};

/// The slot that is written, the memory that keeps what it held and who has
/// the slot.
// uses-cert: stamp GOLD 0F9A-C7E9-DC1F-F496
struct TargetSlot {
    /// Its flash.
    ISlotFlash& flash;
    /// The copy of its old image.
    ISlotBackup& backup;
    /// Taken before the slot is erased.
    boot::SafeSlotArbiter& arbiter;
};

/// The ports of one installer. There is no boot control among them: the
/// installer never changes which slot starts.
// uses-cert: stamp GOLD 6A82-B3BC-D43A-D61E
struct InstallerPorts {
    /// The facts of the board.
    IInstallFacts& facts;
    /// What the two slots hold.
    boot::ISlotTable& slots;
    /// The record kept across restarts.
    IInstallRecord& record;
    /// The download.
    IImageSource& source;
    /// The slot that is written.
    TargetSlot target;
    /// The hasher of the download.
    const ISha256& sha;
    /// The time, to wait between two downloads.
    const core::IMonotonicClock& clock;
};

}  // namespace recovery
