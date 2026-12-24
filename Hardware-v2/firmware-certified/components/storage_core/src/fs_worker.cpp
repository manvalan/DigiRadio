// uses-cert: stamp-file GOLD 6013-5CFE-73A5-BE54
/// @file
/// Rounds of the fs task.
#include "storage/fs_worker.hpp"

#include "storage/fs_task_constants.hpp"

namespace storage {

// uses-cert: stamp GOLD B4E9-673B-2EBA-5502
void FsWorker::tick(core::Instant<core::ms>)
{
    if (const auto job = jobs_.take(kFsQueueWait)) {
        // The outcome is published in the snapshot of the service.
        static_cast<void>(service_.runFormat(*job));
    }
}

}  // namespace storage
