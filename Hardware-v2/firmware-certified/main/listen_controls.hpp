// uses-cert: stamp-file GOLD 4EF8-DB41-5461-FCB6
/// @file
/// The listening side as the routes reach it.
#pragma once

#include "api/listen_start.hpp"
#include "api/listen_stop.hpp"
#include "power/listening_types.hpp"

namespace firmware {

/// Start, stop and view of the listening. All of it outlives the routes.
// uses-cert: stamp GOLD 4899-4C1D-E63F-F282
struct ListenControls {
    /// What a listening route asks before it tunes or plays.
    api::IListenStart& start;
    /// The stop of a person.
    api::IListenStop& stop;
    /// What the health card reads.
    const power::IListeningView& view;
};

}  // namespace firmware
