// uses-cert: stamp-file GOLD 0943-D6D1-76E3-80FA
/// @file
/// The periodic read of the RDS.

#include "radio/rds_job.hpp"

#include "radio/radio_hardware.hpp"

namespace radio {

// uses-cert: stamp GOLD 7593-65C8-57D6-A361
RdsJob::RdsJob(RdsBox& box) noexcept : box_(box) {}

// uses-cert: stamp GOLD AA45-877B-B87A-E790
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

// uses-cert: stamp GOLD DA7A-D13D-0DE6-E0EB
void RdsJob::follow(const Listening& now)
{
    if (now.band != Band::Fm) {
        box_.publish(RdsSnapshot{});
    }
}

}  // namespace radio
