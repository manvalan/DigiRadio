// uses-cert: stamp-file GOLD 528C-C7C0-02AB-FF2C
/// @file
/// Rounds of the fs task.
#include "storage/fs_worker.hpp"

#include "storage/fs_task_constants.hpp"

namespace storage {

// uses-cert: stamp GOLD AF41-3202-A226-A34E
void FsWorker::tick(core::Instant<core::ms>)
{
    if (const auto job = jobs_.take(kFsQueueWait)) {
        // The outcome is published in the snapshot of the service.
        static_cast<void>(service_.runFormat(*job));
    }
}

}  // namespace storage
