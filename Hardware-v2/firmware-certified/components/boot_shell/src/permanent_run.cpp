// uses-cert: stamp-file GOLD B4BD-8D2D-04ED-C5F5
/// @file
/// The board's stop condition: always keep running.

#include "boot_shell/permanent_run.hpp"

namespace boot_shell {

/// Always true. The confirm task must keep deciding for as long as the board
/// runs, and a task that returned would be deleted by the system.
// uses-cert: stamp GOLD D407-54F6-4216-74EC
bool PermanentRun::keepRunning() const
{
    return true;
}

}  // namespace boot_shell
