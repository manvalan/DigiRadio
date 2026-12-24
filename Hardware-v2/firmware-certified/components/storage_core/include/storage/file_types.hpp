// uses-cert: stamp-file GOLD FE21-8DD5-05BA-2237
/// @file
/// Names, counts and outcomes of the files of the volume.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

namespace storage {

/// Why a file operation failed.
enum class FsFileError : std::uint8_t {
    /// No volume is mounted.
    NotMounted,
    /// There is no such file.
    NotFound,
    /// The name is not one the store takes.
    BadName,
    /// More bytes than the writer was told to expect.
    TooLarge,
    /// No slot or no room is left.
    Full,
    /// The buffer of the caller does not hold the file.
    BufferTooSmall,
    /// The volume failed.
    Io,
    /// A written file did not read back as it was written; it was dropped.
    VerifyFailed,
    /// A firmware update is running, so nothing is written.
    OtaRunning,
    /// The writer already has a file open.
    WriterBusy,
    /// The writer has no file open.
    NotOpen,
};

/// What replace did.
enum class ReplaceOutcome : std::uint8_t {
    /// The content was written.
    Written,
    /// The file already held it, so nothing was written.
    Unchanged,
};

/// A name of one to kMaxFileNameBytes characters of kFileNameChars that does
/// not start with a dot and does not end as a temporary file.
// uses-cert: stamp GOLD 5829-DD14-B754-4CC9
class FileName {
public:
    /// The name, or BadName.
    [[nodiscard]] static std::expected<FileName, FsFileError> make(
        std::string_view text);

    /// The characters.
    // uses-cert: stamp GOLD D0D2-A353-EA51-E23C
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

private:
    // uses-cert: stamp GOLD C0FC-5057-838D-3204
    explicit FileName(std::string_view text) : text_{text} {}

    std::string text_;
};

/// How many files the volume holds.
// uses-cert: stamp GOLD C333-82FC-AE3C-C6AA
class FileCount {
public:
    /// The count.
    // uses-cert: stamp GOLD 32FF-5BB8-E7EE-9B19
    explicit constexpr FileCount(std::size_t value) noexcept : value_{value}
    {
    }

    /// The count.
    // uses-cert: stamp GOLD 702C-D3F0-91E4-C94C
    [[nodiscard]] constexpr std::size_t value() const noexcept
    {
        return value_;
    }

private:
    std::size_t value_;
};

}  // namespace storage
