// uses-cert: stamp-file GOLD 60FF-9449-88DE-EDA6
/// @file
/// The radio page on U3 comes only from the firmware: its built-in copy is
/// written once when the file is missing, and again when the firmware's
/// copy changes. No route writes it.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "net_shell/page_image.hpp"
#include "storage/file_reader.hpp"
#include "storage/file_types.hpp"
#include "storage/file_writer.hpp"

namespace composition {

/// Writes the built-in page into radio-page.pg, inside its envelope, unless
/// the file already holds it. On the fs task, the only writer of U3.
// uses-cert: stamp GOLD 12E6-3E07-1B5F-A733
class PageFirstFill {
public:
    /// The page of this firmware; its bytes must outlive the fill.
    // uses-cert: stamp GOLD 1ADA-23EA-A668-DE12
    explicit PageFirstFill(net_shell::PageImage builtIn) noexcept
        : builtIn_(builtIn)
    {
    }

    /// Unchanged when the file already holds this page (same envelope);
    /// Written after a write that read back whole; otherwise the error,
    /// and the old file, if any, stays.
    [[nodiscard]] std::expected<storage::ReplaceOutcome, storage::FsFileError>
    fill(storage::IFileWriter& writer,
         const storage::IFileReader& reader) const;

private:
    /// Whether the file is this page: its size and its envelope match.
    [[nodiscard]] std::expected<bool, storage::FsFileError> holds(
        const storage::IFileReader& reader, const storage::FileName& name,
        std::span<const std::uint8_t> header) const;

    /// Writes the envelope and the page, or drops what was written.
    [[nodiscard]] std::expected<void, storage::FsFileError> write(
        storage::IFileWriter& writer, const storage::FileName& name,
        std::span<const std::uint8_t> header) const;

    net_shell::PageImage builtIn_;
};

}  // namespace composition
