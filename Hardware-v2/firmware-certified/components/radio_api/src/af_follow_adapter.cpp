// uses-cert: stamp-file GOLD 3C70-DDCB-BF49-A0D5
/// @file
/// The following port over its box.

#include "radio_api/af_follow_adapter.hpp"

namespace radio_api {

// uses-cert: stamp GOLD 4C49-2DED-3D4D-3BD5
std::expected<api::AfFollowView, api::PortFailure> AfFollowAdapter::view()
    const
{
    return api::AfFollowView{box_.settings(), box_.stats()};
}

// uses-cert: stamp GOLD 5BFA-B48E-35FA-486A
std::expected<void, api::PortFailure> AfFollowAdapter::apply(
    const radio::AfChange& change)
{
    const auto applied = box_.apply(change);
    if (applied) {
        return {};
    }
    return std::unexpected(applied.error() == radio::AfStoreError::Unavailable
                               ? api::PortFailure::Unavailable
                               : api::PortFailure::StoreFailed);
}

}  // namespace radio_api
