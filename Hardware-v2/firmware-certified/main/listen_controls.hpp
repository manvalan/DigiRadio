// uses-cert: stamp-file GOLD 7CEC-561C-5DD0-1A70
/// @file
/// The listening side as the routes reach it.
#pragma once

#include "api/listen_start.hpp"
#include "api/listen_stop.hpp"
#include "power/listening_types.hpp"
#include "svc/sleep_ports.hpp"

namespace firmware {

/// Start, stop, view and sleep timer of the listening. All of it outlives the
/// routes.
// uses-cert: stamp GOLD 2E3E-3A20-93DA-07A4
struct ListenControls {
    /// What a listening route asks before it tunes or plays.
    api::IListenStart& start;
    /// The stop of a person.
    api::IListenStop& stop;
    /// What the health card reads.
    const power::IListeningView& view;
    /// What the sleep route asks.
    svc::ISleepControl& sleep;
};

}  // namespace firmware
