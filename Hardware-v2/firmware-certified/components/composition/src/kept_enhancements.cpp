// uses-cert: stamp-file GOLD 4D09-B9FC-4CF2-A8F0
/// @file
/// The enhancement levels of an image that cannot change them yet.

#include "composition/kept_enhancements.hpp"

namespace composition {

// uses-cert: stamp GOLD 20E8-A011-6239-3EB3
std::expected<void, api::PortFailure> KeptEnhancements::setLevel(
    api::EnhanceKind /*kind*/, api::EnhanceLevel /*level*/)
{
    return {};
}

// uses-cert: stamp GOLD 2D8D-0C37-4D90-D772
std::expected<void, api::PortFailure> KeptEnhancements::setBeep(
    api::BeepState /*state*/)
{
    return std::unexpected(api::PortFailure::Unavailable);
}

// uses-cert: stamp GOLD 1DA3-25B3-955F-D112
std::expected<void, api::PortFailure> KeptEnhancements::resetProfile()
{
    return std::unexpected(api::PortFailure::Unavailable);
}

}  // namespace composition
