// uses-cert: stamp-file GOLD B0B2-7E7A-E8CB-2CB5
/// @file
/// One round of the fs task: wait for a job and run it.
#pragma once

#include "core/periodic.hpp"
#include "storage/fs_job.hpp"
#include "storage/fs_service.hpp"

namespace storage {

/// The work of the persistent fs task. The periodic task around it beats
/// before each round; during a format the volume beats between the blocks.
// uses-cert: stamp GOLD 8DF7-D44F-F802-A84A
class FsWorker final : public core::IPeriodic {
public:
    /// The queue and the service must outlive the worker.
    // uses-cert: stamp GOLD 8D61-BEE5-30D8-E7E0
    FsWorker(IFsJobQueue& jobs, FsService& service) noexcept
        : jobs_{jobs}, service_{service}
    {
    }

    /// Waits up to kFsQueueWait for a job and runs it. It blocks for as
    /// long as the format takes.
    void tick(core::Instant<core::ms> now) override;

private:
    IFsJobQueue& jobs_;
    FsService& service_;
};

}  // namespace storage
