// uses-cert: stamp-file GOLD B05A-CB9E-FC45-DE81
/// @file
/// The views of the page source, each one written whole.

#include "net_shell/page_source_cell.hpp"

namespace net_shell {

// uses-cert: stamp GOLD 985A-2A09-A985-E7AF
PageSourceCell::PageSourceCell(PageTag builtIn) noexcept
    : builtIn_(builtIn),
      view_{api::PageSource::Internal, api::PageFallback::Loading,
            builtIn.text()}
{
}

// uses-cert: stamp GOLD 3D43-914C-1C5F-1559
void PageSourceCell::servingU3(PageTag tag)
{
    publish({api::PageSource::U3, std::nullopt, tag.text()});
}

// uses-cert: stamp GOLD 679F-CAF7-D278-1247
void PageSourceCell::servingBuiltIn(api::PageFallback reason)
{
    publish({api::PageSource::Internal, reason, builtIn_.text()});
}

// uses-cert: stamp GOLD 7FEA-2B02-655B-286E
std::optional<api::PageSourceView> PageSourceCell::pageSource() const
{
    const std::lock_guard hold{lock_};
    return view_;
}

// uses-cert: stamp GOLD 0DEA-0E7D-8552-C3F5
void PageSourceCell::publish(const api::PageSourceView& view)
{
    const std::lock_guard hold{lock_};
    view_ = view;
}

}  // namespace net_shell
