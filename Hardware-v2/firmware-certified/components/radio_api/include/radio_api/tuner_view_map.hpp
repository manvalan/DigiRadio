// uses-cert: stamp-file GOLD B191-5E5A-3514-9B8B
/// @file
/// The values of the radio as the HTTP layer shows them.
#pragma once

#include <vector>

#include "api/tuner_views.hpp"
#include "radio/dab_service_list.hpp"
#include "radio/radio_health.hpp"
#include "radio/rds_snapshot.hpp"

namespace radio_api {

/// The tuner status of a health. The volume is the step of the chip
/// attenuator (0 to 63), 0 while nothing is booted. RDS, stereo and the
/// programme on air are left empty: the health has none.
[[nodiscard]] api::TunerStatusView statusViewOf(
    const radio::RadioHealth& health);

/// What the RDS says, as the status shows it; what was not received is
/// left empty.
[[nodiscard]] api::FmRdsView rdsViewOf(const radio::RdsSnapshot& rds);

/// One programme per service, played through its first component, as the
/// legacy firmware lists them. A service without components is left out.
[[nodiscard]] std::vector<api::DabServiceView> serviceViewsOf(
    const radio::ServiceList& list);

}  // namespace radio_api
