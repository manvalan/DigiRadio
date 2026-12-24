// uses-cert: stamp-file GOLD 44AC-1C41-1000-A1B8
/// @file
/// The hook runs without the lock of the volume: each file call takes it.
#include "storage/mounted_hook.hpp"

namespace storage {

// uses-cert: stamp GOLD 3FFE-CABC-6DF7-2171
void MountedHookRunner::tick(core::Instant<core::ms> /*now*/)
{
    if (ran_ || !access_.mounted()) {
        return;
    }
    ran_ = true;
    hook_.afterMount(files_.writer, files_.reader);
}

}  // namespace storage
