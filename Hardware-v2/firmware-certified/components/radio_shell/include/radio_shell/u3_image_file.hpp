// uses-cert: stamp-file GOLD 7F5D-0C8D-CD26-0356
/// @file
/// The image file on U3, read through the file port as an image store.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "radio/u3_store.hpp"
#include "storage/file_reader.hpp"
#include "storage/file_types.hpp"

namespace radio_shell {

/// Offsets of the store are offsets in the file. Safe between tasks as its
/// reader is; it never waits for a format.
// uses-cert: stamp GOLD D5A5-E841-250D-6F8A
class U3ImageFile final : public radio::IU3Store {
public:
    /// The reader must outlive the file.
    explicit U3ImageFile(const storage::IFileReader& files);

    /// Bus for any failure of the file, so that a boot stops at once.
    [[nodiscard]] radio::RadioResult<std::size_t> read(
        radio::StoreOffset offset,
        std::span<std::uint8_t> out) const override;

    /// NotMounted, FileMissing or ReadFailed from the size of the file.
    [[nodiscard]] std::optional<radio::FallbackReason> unavailability()
        const override;

private:
    const storage::IFileReader& files_;
    std::expected<storage::FileName, storage::FsFileError> name_;
};

}  // namespace radio_shell
