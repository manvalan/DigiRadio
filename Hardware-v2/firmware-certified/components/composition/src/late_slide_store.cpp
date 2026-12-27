// uses-cert: stamp-file GOLD 972F-D3D5-8B32-1269
/// @file
/// The slide store before and after the radio exists.
#include "composition/late_slide_store.hpp"

namespace composition {
namespace {

/// What a call answers while no radio is attached: there is no slide.
constexpr auto kNoSlide = std::unexpected(api::PortFailure::NotFound);

}  // namespace

// uses-cert: stamp GOLD FD62-D9A8-C87C-1075
void LateSlideStore::attach(const api::ISlideStore& store) noexcept
{
    store_.store(&store);
}

// uses-cert: stamp GOLD 8B26-7371-F364-4C03
std::expected<api::SlideInfo, api::PortFailure> LateSlideStore::current()
    const
{
    const api::ISlideStore* store = store_.load();
    if (store == nullptr) {
        return kNoSlide;
    }
    return store->current();
}

// uses-cert: stamp GOLD 752A-FAB4-EF40-689C
std::expected<core::Size<core::bytes>, api::PortFailure> LateSlideStore::read(
    api::SlideId slide, core::Size<core::bytes> offset,
    std::span<std::byte> out) const
{
    const api::ISlideStore* store = store_.load();
    if (store == nullptr) {
        return kNoSlide;
    }
    return store->read(slide, offset, out);
}

}  // namespace composition
