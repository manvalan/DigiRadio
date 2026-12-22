// uses-cert: stamp-file GOLD C73E-60A3-D77C-A87C
#include "radio_api/slide_store_adapter.hpp"

namespace radio_api {

namespace {

// uses-cert: stamp GOLD 3F93-FB78-9F62-166B
api::ImageType imageTypeOf(radio::ImageType image) noexcept
{
    return image == radio::ImageType::Png ? api::ImageType::Png
                                          : api::ImageType::Jpeg;
}

}  // namespace

// uses-cert: stamp GOLD 157B-3485-C916-FFBE
SlideStoreAdapter::SlideStoreAdapter(const radio::SlideShelf& shelf) noexcept
    : shelf_(shelf)
{
}

// uses-cert: stamp GOLD 48E5-75BA-66FE-F092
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
// uses-cert: stamp GOLD 4AB7-82F4-0575-354B
SlideStoreAdapter::read(api::SlideId slide, core::Size<core::bytes> offset,
                        std::span<std::byte> out) const
{
    return shelf_.read(radio::SlideId{slide.value()}, offset, out)
        .transform_error(
            [](radio::RadioError) { return api::PortFailure::NotFound; });
}

}  // namespace radio_api
