// uses-cert: stamp-file GOLD 1C2B-EC11-439A-DB0A
/// @file
/// Where the radio page comes from, published by the loader of the page and
/// read by the version route.
#pragma once

#include <mutex>
#include <optional>

#include "api/page_source_status.hpp"
#include "net_shell/page_tag.hpp"

namespace net_shell {

/// The whole view, copied in and out under a lock, so that a reader never
/// sees a source of one page with the tag of another. Safe between tasks.
// uses-cert: stamp GOLD 8D32-786E-C324-344C
class PageSourceCell final : public api::IPageSourceStatus {
public:
    /// The built-in copy, while U3 has not been read.
    explicit PageSourceCell(PageTag builtIn) noexcept;

    /// The page read from U3, with its tag, is the one served. Called only
    /// once the page is staged, so that the version never says U3 while
    /// the built-in copy is the only one the server can give.
    void servingU3(PageTag tag);

    /// The built-in copy is served, for this reason.
    void servingBuiltIn(api::PageFallback reason);

    /// A copy of the view.
    [[nodiscard]] std::optional<api::PageSourceView> pageSource()
        const override;

private:
    /// Replaces the view.
    void publish(const api::PageSourceView& view);

    mutable std::mutex lock_;
    PageTag builtIn_;
    api::PageSourceView view_;
};

}  // namespace net_shell
