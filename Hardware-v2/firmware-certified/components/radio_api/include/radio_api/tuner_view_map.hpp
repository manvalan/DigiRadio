// uses-cert: stamp-file GOLD 8D6F-F027-A9A9-4C50
/// @file
/// The values of the radio as the HTTP layer shows them.
#pragma once

#include <vector>

#include "api/tuner_views.hpp"
#include "radio/dab_service_list.hpp"
#include "radio/programme_metadata.hpp"
#include "radio/radio_health.hpp"
#include "radio/rds_snapshot.hpp"

namespace radio_api {

/// The tuner status of a health. The volume is the step of the chip
/// attenuator (0 to 63), 0 while nothing is booted. RDS, stereo and the
/// programme on air are left empty: the health has none (addProgramme).
[[nodiscard]] api::TunerStatusView statusViewOf(
    const radio::RadioHealth& health);

/// Writes the service on air, the dynamic label and the DL Plus tags into
/// the DAB part of the view; nothing when the view has no DAB part.
void addProgramme(api::TunerStatusView& view,
                  const radio::ProgrammeMetadata& metadata);

/// What the RDS says, as the status shows it; what was not received is
/// left empty.
[[nodiscard]] api::FmRdsView rdsViewOf(const radio::RdsSnapshot& rds);

/// One programme per service, played through its first component, as the
/// legacy firmware lists them. A service without components is left out.
[[nodiscard]] std::vector<api::DabServiceView> serviceViewsOf(
    const radio::ServiceList& list);

}  // namespace radio_api
