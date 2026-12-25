// uses-cert: stamp-file GOLD AD1A-DDE4-8536-299A
/// @file
/// The radio page from U3: read on the fs task once the volume is mounted,
/// checked, and handed to the server; the built-in copy serves until then
/// and whenever the file cannot be used.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "api/page_source_status.hpp"
#include "net_shell/double_buffered_page.hpp"
#include "net_shell/page_source_cell.hpp"
#include "storage/file_reader.hpp"

namespace composition {

/// What the loader works with; all must outlive it.
// uses-cert: stamp GOLD 90E7-67AC-6087-1B93
struct PageLoaderParts {
    /// The page the server serves.
    net_shell::DoubleBufferedPage& page;
    /// Where the page comes from, for the version.
    net_shell::PageSourceCell& source;
    /// Room for the whole file, kPageFileLimit bytes (PSRAM on the board).
    std::span<std::uint8_t> scratch;
};

/// Reads radio-page.pg block by block and stages it, or reports why the
/// built-in copy stays. It never blocks the boot: it runs on the fs task.
// uses-cert: stamp GOLD 3F4B-E1F8-05DE-2536
class PageLoader {
public:
    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD 1C64-B3D1-FE38-47BB
    explicit PageLoader(const PageLoaderParts& parts) noexcept
        : parts_(parts)
    {
    }

    /// Reads, checks and stages the page file; on the fs task only.
    void load(const storage::IFileReader& reader);

private:
    /// The bytes of the file in the scratch room, or why there are none.
    [[nodiscard]] std::expected<std::span<const std::uint8_t>,
                                api::PageFallback>
    readFile(const storage::IFileReader& reader);

    /// Stages the checked page and reports the outcome.
    void stage(const net_shell::PageImage& image);

    PageLoaderParts parts_;
};

}  // namespace composition
