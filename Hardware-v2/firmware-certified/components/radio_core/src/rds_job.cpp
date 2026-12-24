// uses-cert: stamp-file GOLD 4734-050E-48E2-9DA9
/// @file
/// The periodic read of the RDS.

#include "radio/rds_job.hpp"

#include "radio/radio_hardware.hpp"

namespace radio {

// uses-cert: stamp GOLD 41E0-9445-33B8-DBA1
RdsJob::RdsJob(RdsBox& box) noexcept : box_(box) {}

// uses-cert: stamp GOLD 2386-C93A-261E-9B5A
RadioStatus RdsJob::run(RadioHardware& radio)
{
    const Listening now = radio.tuners.listening();
    if (now.band != Band::Fm) {
        follow(now);
        return {};
    }
    const RadioStatus read = radio.tuners.fm().pollRds();
    box_.publish(radio.tuners.fm().programme(),
                 radio.tuners.fm().reception());
    return read;
}

// uses-cert: stamp GOLD 965B-9F42-6980-8E6C
void RdsJob::follow(const Listening& now)
{
    if (now.band != Band::Fm) {
        box_.publish(RdsSnapshot{});
    }
}

}  // namespace radio
