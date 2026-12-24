// uses-cert: stamp-file GOLD DC59-72B5-C0CA-BC74
/// @file
/// The answer of a route whose part this image does not compose yet.

#include "composition/not_composed_endpoint.hpp"

#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace composition {

// uses-cert: stamp GOLD 7720-B6B5-BCE3-9332
boot::HttpResponse NotComposedEndpoint::handle(
    const boot::HttpRequest& /*request*/)
{
    return boot::HttpResponse{boot::HttpStatus::ServiceUnavailable,
                              api::errorAnswer(api::tokens::kNotComposed)};
}

// uses-cert: stamp GOLD 5A4C-44EE-7B64-6082
std::optional<boot::HttpResponse> NotComposedLongEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    NotComposedEndpoint plain;
    return plain.handle(request);
}

// uses-cert: stamp GOLD 36C5-A03C-B07C-CB4E
boot::HttpResponse NotComposedLongEndpoint::complete(
    const boot::HttpRequest& request)
{
    return refusal(request).value_or(
        boot::HttpResponse{boot::HttpStatus::ServiceUnavailable, {}});
}

// uses-cert: stamp GOLD 7E2D-65AF-50FF-39AF
std::expected<api::SlideInfo, api::PortFailure> NoSlideStore::current() const
{
    return std::unexpected(api::PortFailure::NotFound);
}

// uses-cert: stamp GOLD C81F-D18E-5929-7B65
std::expected<core::Size<core::bytes>, api::PortFailure> NoSlideStore::read(
    api::SlideId /*slide*/, core::Size<core::bytes> /*offset*/,
    std::span<std::byte> /*out*/) const
{
    return std::unexpected(api::PortFailure::NotFound);
}

}  // namespace composition
