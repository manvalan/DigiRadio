// uses-cert: stamp-file GOLD 4E77-0C86-BDF0-D315
/// @file
/// Rounds of the fs task.
#include "storage/fs_worker.hpp"

#include "storage/fs_task_constants.hpp"

namespace storage {

// uses-cert: stamp GOLD EEBB-43BB-66FF-9294
void FsWorker::tick(core::Instant<core::ms> now)
{
    if (const auto job = jobs_.take(kFsQueueWait)) {
        // The outcome is published in the snapshot of the service.
        static_cast<void>(service_.runFormat(*job, now));
    }
}

}  // namespace storage
