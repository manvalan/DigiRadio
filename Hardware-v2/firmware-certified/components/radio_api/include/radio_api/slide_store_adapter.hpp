// uses-cert: stamp-file GOLD A7F5-1700-9595-E02C
/// @file
/// The shelf of the slideshow as the slide port of the HTTP layer.
#pragma once

#include <cstddef>
#include <expected>
#include <span>

#include "api/slide_store.hpp"
#include "radio/slide_shelf.hpp"

namespace radio_api {

/// Hands out the picture the radio published. It sends nothing to the radio.
// uses-cert: stamp GOLD 2C57-17A6-746C-7958
class SlideStoreAdapter final : public api::ISlideStore {
public:
    /// @param shelf  Where the radio publishes its pictures.
    explicit SlideStoreAdapter(const radio::SlideShelf& shelf) noexcept;

    /// The picture on show; NotFound without one.
    [[nodiscard]] std::expected<api::SlideInfo, api::PortFailure> current()
        const override;

    /// Copies bytes of a picture; NotFound when it is gone or the offset is
    /// past its end. Nothing is left to copy at its end.
    [[nodiscard]] std::expected<core::Size<core::bytes>, api::PortFailure>
    read(api::SlideId slide, core::Size<core::bytes> offset,
         std::span<std::byte> out) const override;

private:
    const radio::SlideShelf& shelf_;
};

}  // namespace radio_api
