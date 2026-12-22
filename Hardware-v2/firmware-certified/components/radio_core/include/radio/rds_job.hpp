// uses-cert: stamp-file GOLD 7FFB-880A-3F57-9670
/// @file
/// The periodic read of the RDS of the FM station.
#pragma once

#include "radio/following_work.hpp"
#include "radio/rds_box.hpp"

namespace radio {

/// Empties the RDS FIFO while the chip runs FM and publishes what it says;
/// no byte on the bus otherwise.
// uses-cert: stamp GOLD 095A-8CB5-FBC0-A267
class RdsJob final : public IFollowingWork {
public:
    /// The box must outlive the job.
    explicit RdsJob(RdsBox& box) noexcept;

    [[nodiscard]] RadioStatus run(RadioHardware& radio) override;

    /// Outside FM nothing of a station stays published.
    void follow(const Listening& now) override;

private:
    RdsBox& box_;
};

}  // namespace radio
