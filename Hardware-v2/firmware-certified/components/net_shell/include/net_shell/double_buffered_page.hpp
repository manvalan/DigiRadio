// uses-cert: stamp-file GOLD 0C80-5A79-11D6-8501
/// @file
/// The radio page: the copy built into the firmware until a page read from
/// U3 is ready, then that page; a loader never writes the bytes being sent.
#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <span>

#include "net_shell/page_image.hpp"
#include "net_shell/page_source.hpp"
#include "net_shell/tagged_page.hpp"

namespace net_shell {

/// What stage() did with a page.
enum class StageResult : std::uint8_t {
    /// Copied; the server publishes it at its next request.
    Staged,
    /// A staged page has not been published yet: try again later.
    Busy,
    /// The page is larger than a buffer.
    TooLarge
};

/// Where the page that is served lives.
enum class PageSlot : std::uint8_t {
    First,
    Second,
    BuiltIn,
    None
};

/// Two buffers and the built-in copy. One loader task stages pages; one
/// server task serves them. Only the server switches to a staged page, at
/// the start of a request, so the bytes it is sending are never written:
/// the loader writes only the buffer that is not published.
// uses-cert: stamp GOLD 2292-F82F-C9DB-F0CE
class DoubleBufferedPage final : public IPageSource,
                                 public ITaggedPageSource {
public:
    /// Serves builtIn until a page is staged. Both buffers (in PSRAM on
    /// the board) and the built-in bytes must outlive this source.
    DoubleBufferedPage(PageImage builtIn, std::span<std::byte> first,
                       std::span<std::byte> second) noexcept;

    /// Copies the image into the buffer that is not published. On the
    /// loader task only.
    [[nodiscard]] StageResult stage(const PageImage& image) noexcept;

    /// The page to serve. It publishes a staged page first: a query that
    /// also commands, on purpose, because the switch must happen on the
    /// server task, between two requests. On the server task only; the
    /// bytes stay unchanged until its next call.
    [[nodiscard]] TaggedPage current() const noexcept override;

    /// The bytes of current().
    [[nodiscard]] std::span<const std::byte> page() const noexcept override;

private:
    /// One buffer and the page it holds.
    // uses-cert: stamp GOLD D8A9-1A54-E8DA-7FD6
    struct Buffer {
        /// The memory of the buffer.
        std::span<std::byte> room;
        /// Bytes of the page in it.
        std::size_t used = 0;
        /// The tag of the page in it.
        PageTag tag{0};
    };

    [[nodiscard]] TaggedPage pageIn(PageSlot slot) const noexcept;
    [[nodiscard]] PageSlot freeSlot() const noexcept;

    PageImage builtIn_;
    std::array<Buffer, 2> buffers_;
    /// Written by the server task only; read by both.
    mutable std::atomic<PageSlot> published_{PageSlot::BuiltIn};
    /// Set by the loader (release), cleared by the server (release).
    mutable std::atomic<PageSlot> staged_{PageSlot::None};
};

}  // namespace net_shell
