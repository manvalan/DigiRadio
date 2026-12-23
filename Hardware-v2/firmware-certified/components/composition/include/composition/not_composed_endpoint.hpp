// uses-cert: stamp-file GOLD 3AEE-21D5-275B-D441
/// @file
/// The answer of a route whose part this image does not compose yet.
#pragma once

#include <cstddef>
#include <expected>
#include <optional>
#include <span>

#include "api/long_endpoint.hpp"
#include "api/slide_store.hpp"
#include "boot/endpoint.hpp"

namespace composition {

/// Answers every request with 503 and
/// {"status":"error","reason":"not_composed"}: the route table is whole, but
/// the part behind this route comes in a later stage. It reads nothing and
/// changes nothing.
// uses-cert: stamp GOLD 223E-8CD4-8EC1-AB33
class NotComposedEndpoint final : public boot::IEndpoint {
public:
    /// 503 not_composed, whatever the request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;
};

/// The long routes whose part comes in a later stage: refused at once with
/// 503 not_composed, so nothing is queued on the worker.
// uses-cert: stamp GOLD 0054-CA64-B29F-53C2
class NotComposedLongEndpoint final : public api::ILongEndpoint {
public:
    /// 503 not_composed, whatever the request.
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& request) const override;

    /// 503 not_composed; never reached, as every request is refused.
    [[nodiscard]] boot::HttpResponse complete(
        const boot::HttpRequest& request) override;
};

/// The slide store of an image without the radio: there is never a slide.
// uses-cert: stamp GOLD 4C0D-8971-1C27-7546
class NoSlideStore final : public api::ISlideStore {
public:
    /// Always NotFound.
    [[nodiscard]] std::expected<api::SlideInfo, api::PortFailure> current()
        const override;

    /// Always NotFound; nothing is copied.
    [[nodiscard]] std::expected<core::Size<core::bytes>, api::PortFailure>
    read(api::SlideId slide, core::Size<core::bytes> offset,
         std::span<std::byte> out) const override;
};

}  // namespace composition
