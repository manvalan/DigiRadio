// uses-cert: stamp-file GOLD A6AD-E57D-9607-EA5A
/// @file
/// First fill of the image file on U3 from the internal store.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "radio/flash_reader.hpp"
#include "radio/image_store_header.hpp"
#include "storage/file_reader.hpp"
#include "storage/file_types.hpp"
#include "storage/file_writer.hpp"
#include "storage/mounted_hook.hpp"

namespace radio_shell {

/// What a mirror run did.
enum class MirrorOutcome : std::uint8_t {
    /// The file was written and read back whole.
    Copied,
    /// The file already holds the header and the size of the store.
    AlreadyThere,
    /// The internal store is not valid: nothing to copy.
    NoSource,
    /// No volume is mounted.
    NotMounted,
    /// An update runs: nothing is written.
    OtaRunning,
    /// The copy failed; the old file, if any, is left.
    Failed,
};

/// Copies the bytes of the valid internal store, header first, into the
/// image file on U3, once per boot, on the fs task: the filesystem calls
/// it after the first mount. The internal store is only read.
// uses-cert: stamp GOLD FF29-7713-F729-A5A4
class ImageMirror final : public storage::IMountedHook {
public:
    /// The internal store must outlive the mirror.
    explicit ImageMirror(const radio::IFlashReader& internal) noexcept;

    /// One run, whose outcome is kept.
    void afterMount(storage::IFileWriter& writer,
                    const storage::IFileReader& reader) override;

    /// What the last run did; empty before the first.
    [[nodiscard]] std::optional<MirrorOutcome> outcome() const noexcept;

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
    std::optional<MirrorOutcome> outcome_;
};

}  // namespace radio_shell
