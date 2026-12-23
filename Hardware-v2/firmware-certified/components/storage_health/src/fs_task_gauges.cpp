// uses-cert: stamp-file GOLD 8B71-F135-4390-142A
/// @file
/// Figures of the tasks of the filesystem.
#include "storage_health/fs_task_gauges.hpp"

namespace storage_health {

// uses-cert: stamp GOLD F8C2-4031-1C4D-DB17
FsTaskFigures FsTaskGauges::read() const
{
    return {monitor_.longestSilence(boot::TaskId::Fs), marks_.fsTask.read(),
            marks_.services.read()};
}

}  // namespace storage_health
