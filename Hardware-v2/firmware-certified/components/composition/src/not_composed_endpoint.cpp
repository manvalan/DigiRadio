// uses-cert: stamp-file GOLD E1B3-C016-864A-EA7A
/// @file
/// The answer of a route whose part this image does not compose yet.

#include "composition/not_composed_endpoint.hpp"

#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace composition {

// uses-cert: stamp GOLD ADD2-BF5D-CE2E-8363
boot::HttpResponse NotComposedEndpoint::handle(
    const boot::HttpRequest& /*request*/)
{
    return boot::HttpResponse{boot::HttpStatus::ServiceUnavailable,
                              api::errorAnswer(api::tokens::kNotComposed)};
}

// uses-cert: stamp GOLD 30F2-D172-0EF1-0DAA
std::optional<boot::HttpResponse> NotComposedLongEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    NotComposedEndpoint plain;
    return plain.handle(request);
}

// uses-cert: stamp GOLD E648-1A05-6025-67F3
boot::HttpResponse NotComposedLongEndpoint::complete(
    const boot::HttpRequest& request)
{
    return refusal(request).value_or(
        boot::HttpResponse{boot::HttpStatus::ServiceUnavailable, {}});
}

// uses-cert: stamp GOLD 401D-608A-02F5-6FDE
std::expected<api::SlideInfo, api::PortFailure> NoSlideStore::current() const
{
    return std::unexpected(api::PortFailure::NotFound);
}

// uses-cert: stamp GOLD B567-207A-8B46-1014
std::expected<core::Size<core::bytes>, api::PortFailure> NoSlideStore::read(
    api::SlideId /*slide*/, core::Size<core::bytes> /*offset*/,
    std::span<std::byte> /*out*/) const
{
    return std::unexpected(api::PortFailure::NotFound);
}

}  // namespace composition
