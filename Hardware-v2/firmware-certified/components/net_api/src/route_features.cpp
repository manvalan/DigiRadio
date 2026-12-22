// uses-cert: stamp-file GOLD D8BC-B24A-DCFA-33FF
/// @file
/// The features of the registered route tables.

#include "api/route_features.hpp"

#include <utility>

namespace api {

// uses-cert: stamp GOLD DBCE-24E3-0A7A-4B2F
void ComposedFeatures::add(std::span<const RouteGroup> groups) noexcept
{
    for (const RouteGroup& group : groups) {
        if (!group.routes.empty()) {
            present_.set(std::to_underlying(group.feature));
        }
    }
}

// uses-cert: stamp GOLD 6A1A-C27E-2324-331A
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
