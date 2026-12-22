// uses-cert: stamp-file GOLD 8ACF-4DCF-72FA-19B4
/// @file
/// The values of the radio as the HTTP layer shows them.
#pragma once

#include <vector>

#include "api/tuner_views.hpp"
#include "radio/dab_service_list.hpp"
#include "radio/radio_health.hpp"

namespace radio_api {

/// The tuner status of a health. The volume is 0: the radio has none. RDS,
/// stereo and the programme on air are left empty: the health has none.
[[nodiscard]] api::TunerStatusView statusViewOf(
    const radio::RadioHealth& health);

/// One programme per service, played through its first component, as the
/// legacy firmware lists them. A service without components is left out.
[[nodiscard]] std::vector<api::DabServiceView> serviceViewsOf(
    const radio::ServiceList& list);

}  // namespace radio_api
