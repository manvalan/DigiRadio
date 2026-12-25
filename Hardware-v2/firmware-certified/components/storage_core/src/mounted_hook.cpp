// uses-cert: stamp-file GOLD 0E92-AB17-3A36-4E01
/// @file
/// The hook runs without the lock of the volume: each file call takes it.
#include "storage/mounted_hook.hpp"

namespace storage {

// uses-cert: stamp GOLD 56FB-555C-CA13-CD54
void MountedHookRunner::tick(core::Instant<core::ms> /*now*/)
{
    if (ran_ || !access_.mounted()) {
        return;
    }
    ran_ = true;
    hook_.afterMount(files_.writer, files_.reader);
}

}  // namespace storage
