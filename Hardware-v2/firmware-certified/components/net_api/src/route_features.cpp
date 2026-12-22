// uses-cert: stamp-file GOLD 36FC-FD4C-3FD2-B600
/// @file
/// The list of features of a set of route tables.

#include "api/route_features.hpp"

#include <algorithm>
#include <utility>

namespace api {

// uses-cert: stamp GOLD CED6-2AA4-889D-B8A1
std::vector<std::string_view> featuresOf(std::span<const RouteGroup> groups)
{
    std::vector<std::string_view> names;
    for (std::size_t value = 0; value < kFeatureNames.size(); ++value) {
        const auto served = [value](const RouteGroup& group) {
            return std::to_underlying(group.feature) == value &&
                   !group.routes.empty();
        };
        if (std::ranges::any_of(groups, served)) {
            names.push_back(kFeatureNames[value]);
        }
    }
    return names;
}

}  // namespace api
