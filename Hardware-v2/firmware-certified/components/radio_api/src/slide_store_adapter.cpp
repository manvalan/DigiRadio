// uses-cert: stamp-file GOLD BEDA-DD00-8CD8-9E5A
#include "radio_api/slide_store_adapter.hpp"

namespace radio_api {

namespace {

// uses-cert: stamp GOLD ECF2-4C17-109A-50F0
api::ImageType imageTypeOf(radio::ImageType image) noexcept
{
    return image == radio::ImageType::Png ? api::ImageType::Png
                                          : api::ImageType::Jpeg;
}

}  // namespace

// uses-cert: stamp GOLD B6C8-4341-6D68-7AF5
SlideStoreAdapter::SlideStoreAdapter(const radio::SlideShelf& shelf) noexcept
    : shelf_(shelf)
{
}

// uses-cert: stamp GOLD ACF9-B305-BD0B-8E39
std::expected<api::SlideInfo, api::PortFailure> SlideStoreAdapter::current()
    const
{
    const auto shown = shelf_.current();
    if (!shown) {
        return std::unexpected(api::PortFailure::NotFound);
    }
    return api::SlideInfo{api::SlideId{shown->id.value()},
                          imageTypeOf(shown->image), shown->size};
}

std::expected<core::Size<core::bytes>, api::PortFailure>
// uses-cert: stamp GOLD 4BE9-C9F9-3CE7-4EC4
SlideStoreAdapter::read(api::SlideId slide, core::Size<core::bytes> offset,
                        std::span<std::byte> out) const
{
    return shelf_.read(radio::SlideId{slide.value()}, offset, out)
        .transform_error(
            [](radio::RadioError) { return api::PortFailure::NotFound; });
}

}  // namespace radio_api
