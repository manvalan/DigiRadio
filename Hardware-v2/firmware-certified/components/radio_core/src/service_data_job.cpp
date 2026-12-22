// uses-cert: stamp-file GOLD DFF8-C89B-06C7-22B5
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

// uses-cert: stamp GOLD E484-5AF7-6658-766D
RadioStatus ServiceDataJob::run(RadioHardware& radio)
{
    const Listening now = radio.tuners.listening();
    data_.follow(now);
    if (!now.service) {
        return {};
    }
    TunerLink link = radio.tuners.dabLink();
    return reader_.drain(link, data_);
}

// uses-cert: stamp GOLD 2F0C-55EC-3EF1-5212
void ServiceDataJob::follow(const Listening& now)
{
    data_.follow(now);
}

}  // namespace radio
