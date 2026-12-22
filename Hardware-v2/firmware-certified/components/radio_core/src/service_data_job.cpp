// uses-cert: stamp-file GOLD 46B2-3CAB-377D-5CB8
/// @file
/// The periodic read of the service data.

#include "radio/service_data_job.hpp"

namespace radio {

// uses-cert: stamp GOLD 1395-BFCC-3AB9-7478
ServiceDataJob::ServiceDataJob(ServiceBlockBuffer& buffer,
                               ProgrammeData& data) noexcept
    : reader_(buffer), data_(data)
{
}

// uses-cert: stamp GOLD FF17-544A-5E05-83D2
RadioStatus ServiceDataJob::run(RadioHardware& radio)
{
    const Listening now = radio.tuners.listening();
    data_.follow(now);
    if (!now.service) {
        return {};
    }
    return reader_.drain(radio.dabLink, data_);
}

// uses-cert: stamp GOLD 2F0C-55EC-3EF1-5212
void ServiceDataJob::follow(const Listening& now)
{
    data_.follow(now);
}

}  // namespace radio
