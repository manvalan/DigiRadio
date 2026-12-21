// uses-cert: stamp-file GOLD 72BD-4A13-703C-002F
/// @file
/// Entry point of the certified firmware (chapter 0 skeleton).

#include "core/identity.hpp"

/// Starts the firmware. The skeleton does nothing yet: it does not touch
/// the flash, the OTA state or the recovery slot, and it never confirms
/// the running image (confirmation arrives with the health policy of
/// chapter 1).
// uses-cert: stamp GOLD CA5D-6199-D054-8251
extern "C" void app_main(void)
{
    core::skeleton_name();
}
