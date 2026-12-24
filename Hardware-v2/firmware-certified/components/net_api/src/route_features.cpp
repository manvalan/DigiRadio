// uses-cert: stamp-file GOLD 241D-21B8-B3AE-9541
/// @file
/// The features of the registered route tables.

#include "api/route_features.hpp"

#include <utility>

namespace api {

// uses-cert: stamp GOLD DB31-2185-14F6-F7B4
void ComposedFeatures::add(std::span<const RouteGroup> groups) noexcept
{
    for (const RouteGroup& group : groups) {
        if (!group.routes.empty()) {
            present_.set(std::to_underlying(group.feature));
        }
    }
}

// uses-cert: stamp GOLD BB09-9630-AFAA-7241
std::vector<std::string_view> ComposedFeatures::names() const
{
    std::vector<std::string_view> names;
    for (std::size_t value = 0; value < kFeatureNames.size(); ++value) {
        if (present_.test(value)) {
            names.push_back(kFeatureNames[value]);
        }
    }
    return names;
}

}  // namespace api
