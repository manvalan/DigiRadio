// uses-cert: stamp-file GOLD 9B8E-F92C-0154-0616
/// @file
/// First fill of the image file on U3 from the internal store.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>
#include <span>

#include "boot/update_power.hpp"
#include "radio/flash_reader.hpp"
#include "radio/image_mirror_report.hpp"
#include "radio/image_store_header.hpp"
#include "storage/file_reader.hpp"
#include "storage/file_types.hpp"
#include "storage/file_writer.hpp"
#include "storage/mounted_hook.hpp"

namespace radio_shell {

/// The outcome of a mirror run.
using radio::MirrorOutcome;

/// Copies the bytes of the valid internal store, header first, into the
/// image file on U3, once per boot, on the fs task: the filesystem calls
/// it after the first mount. It reads the file first and writes only when
/// the file is missing or differs, never on a low battery, during an update
/// or without a volume. The internal store is only read; the copy never
/// formats.
// uses-cert: stamp GOLD E465-4FA2-3F98-685F
class ImageMirror final : public storage::IMountedHook,
                          public radio::IMirrorReport {
public:
    /// The internal store and the power, read like an update reads it,
    /// must outlive the mirror.
    ImageMirror(const radio::IFlashReader& internal,
                const boot::IUpdatePower& power) noexcept;

    /// One run, whose outcome is kept.
    void afterMount(storage::IFileWriter& writer,
                    const storage::IFileReader& reader) override;

    /// What the last run did; Pending before the first. Any task may read.
    [[nodiscard]] MirrorOutcome outcome() const noexcept override;

    /// One run after the volume is mounted.
    [[nodiscard]] MirrorOutcome run(storage::IFileWriter& writer,
                                    const storage::IFileReader& reader) const;

private:
    /// Whether the file starts with the header of the internal store.
    [[nodiscard]] bool isThere(const storage::IFileReader& reader,
                               const storage::FileName& name) const;

    /// Streams the store into the file and commits it.
    [[nodiscard]] MirrorOutcome copy(storage::IFileWriter& writer,
                                     const storage::FileName& name,
                                     core::Size<core::bytes> size) const;

    /// Appends every block of the store.
    [[nodiscard]] std::expected<void, storage::FsFileError> stream(
        storage::IFileWriter& writer, core::Size<core::bytes> size) const;

    /// Reads one block of the store at an offset and appends it.
    [[nodiscard]] std::expected<void, storage::FsFileError> copyBlock(
        storage::IFileWriter& writer, core::Size<core::bytes> at,
        std::span<std::uint8_t> block) const;

    const radio::IFlashReader& internal_;
    const boot::IUpdatePower& power_;
    /// Written by the fs task, read by the health route.
    std::atomic<MirrorOutcome> outcome_{MirrorOutcome::Pending};
};

}  // namespace radio_shell
