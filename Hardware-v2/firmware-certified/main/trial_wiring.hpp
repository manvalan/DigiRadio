// uses-cert: stamp-file GOLD DC51-2168-A8EE-4026
/// @file
/// The seam between the composition and the trial image of the Si4684:
/// trial_wiring.cpp in a trial build, trial_absent.cpp in every release.
#pragma once

#include <memory>

#include "boot/http_listener.hpp"
#include "radio/property_writes.hpp"

namespace firmware {

struct Board;

/// The parts of the trial image; only trial_wiring.cpp defines it.
struct TrialSide;

/// Owner of the parts of the trial image; empty in a release.
using TrialSlot = std::unique_ptr<TrialSide, void (*)(TrialSide*)>;

/// The parts of the trial image, or none in a release.
[[nodiscard]] TrialSlot makeTrialSlot();

/// The writes the radio sends after the plan of their band; none in a
/// release.
[[nodiscard]] radio::IPropertyWrites* trialWrites(const TrialSlot& slot);

/// What serves the application API: its server, and in the trial image the
/// trial routes after it.
[[nodiscard]] boot::IHttpListener& appListener(Board& board);

}  // namespace firmware
