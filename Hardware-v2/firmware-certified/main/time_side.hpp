// uses-cert: stamp-file GOLD C8A8-5403-A653-35AA
/// @file
/// The time of the services loop: the sleep timer and the clock of Rome,
/// which the alarms will read.
#pragma once

#include <array>

#include "boot/network_stack_status.hpp"
#include "boot/periodic_compose.hpp"
#include "core/monotonic_clock.hpp"
#include "sleep_side.hpp"
#include "svc/clock.hpp"
#include "svc/time_ports.hpp"
#include "svc/time_sync.hpp"
#include "svc_shell/clock_health_part.hpp"
#include "svc_shell/clock_periodic.hpp"
#include "svc_shell/idf_sntp_api.hpp"
#include "svc_shell/sntp_time_source.hpp"

namespace firmware {

struct ServicesViews;

/// The sources the clock is offered, best first. Only the network in this
/// image: the DAB and the time kept over a reset come after their
/// measures (sveglie-timer-ora.md, V12 and V13).
// uses-cert: stamp GOLD 0308-F054-DCD2-3A47
struct ClockSources {
    /// Builds the client; it starts once the network stack is up.
    explicit ClockSources(const core::IMonotonicClock& uptime) noexcept;

    /// The SNTP client of ESP-IDF.
    svc_shell::IdfSntpApi api;
    /// The time of the network.
    svc_shell::SntpTimeSource network;
    /// The sources in the order of their trust.
    std::array<const svc::ITimeSource*, 1> list;
};

/// The clock of Rome: its sources, the sample it keeps, the work that
/// offers it the sources once a second and its part of the health.
// uses-cert: stamp GOLD AEAB-470F-DFDC-3A44
struct ClockSide {
    /// Builds it; starts nothing. Both must outlive it.
    ClockSide(const core::IMonotonicClock& uptime,
              const boot::NetworkStackStatusCell& network);

    /// Where the time comes from.
    ClockSources sources;
    /// The best sample, read by the route and later by the alarms.
    svc::Clock clock;
    /// Offers the sources to the clock.
    svc::TimeSync sync;
    /// Starts the client with the network and steps the sync.
    svc_shell::ClockPeriodic periodic;
    /// The work once a second, one of the steps of the loop.
    boot::ThrottledPeriodic paced;
    /// "clock" in the "services" section of the health.
    svc_shell::ClockHealthPart health;
};

/// What the time of the loop reads. All of it outlives the side.
// uses-cert: stamp GOLD 6E01-980A-585F-9E21
struct TimeSources {
    /// What a sleep acts on.
    SleepSources sleep;
    /// Whether the network stack started, for the SNTP client.
    const boot::NetworkStackStatusCell& network;
};

/// The sources of the time out of the audio side and the views.
[[nodiscard]] TimeSources timeSourcesOf(AudioSide& audio,
                                        const ServicesViews& views) noexcept;

/// The sleep timer and the clock, steps of the services loop.
// uses-cert: stamp GOLD 495F-6D1F-9D2E-2150
struct TimeKeeping {
    /// Builds both; touches nothing. All must outlive it.
    TimeKeeping(const TimeSources& sources, ListenSide& listening,
                svc::SleepDesk& desk, const core::IMonotonicClock& uptime);

    /// The sleep timer.
    SleepSide sleep;
    /// The clock of Rome.
    ClockSide clock;
};

}  // namespace firmware
