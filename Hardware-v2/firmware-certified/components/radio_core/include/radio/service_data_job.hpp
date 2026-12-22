// uses-cert: stamp-file GOLD AC12-D835-6FD2-4463
/// @file
/// The periodic read of the data of the service on air.
#pragma once

#include "radio/following_work.hpp"
#include "radio/programme_data.hpp"
#include "radio/service_data_reader.hpp"

namespace radio {

/// Reads the data queue while a service plays; no byte on the bus
/// otherwise.
// uses-cert: stamp GOLD F926-A912-7176-C07D
class ServiceDataJob final : public IFollowingWork {
public:
    /// The buffer and the data must outlive the job.
    ServiceDataJob(ServiceBlockBuffer& buffer, ProgrammeData& data) noexcept;

    [[nodiscard]] RadioStatus run(RadioHardware& radio) override;
    void follow(const Listening& now) override;

private:
    ServiceDataReader reader_;
    ProgrammeData& data_;
};

}  // namespace radio
