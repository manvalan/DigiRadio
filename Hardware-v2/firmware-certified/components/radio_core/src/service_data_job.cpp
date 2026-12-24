// uses-cert: stamp-file GOLD 044E-D6A6-BB42-B1A0
/// @file
/// The periodic read of the service data.

#include "radio/service_data_job.hpp"

namespace radio {

// uses-cert: stamp GOLD 2E99-46AB-323A-9542
ServiceDataJob::ServiceDataJob(ServiceBlockBuffer& buffer,
                               ProgrammeData& data) noexcept
    : reader_(buffer), data_(data)
{
}

// uses-cert: stamp GOLD 4842-D068-A22D-BAB1
RadioStatus ServiceDataJob::run(RadioHardware& radio)
{
    const Listening now = radio.tuners.listening();
    data_.follow(now);
    if (!now.service) {
        return {};
    }
    return reader_.drain(radio.dabLink, data_);
}

// uses-cert: stamp GOLD 7E9C-8024-F254-BA5B
void ServiceDataJob::follow(const Listening& now)
{
    data_.follow(now);
}

}  // namespace radio
