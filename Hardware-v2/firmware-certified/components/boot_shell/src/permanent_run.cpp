// uses-cert: stamp-file GOLD 7103-508C-A5C6-325B
/// @file
/// The board's stop condition: always keep running.

#include "boot_shell/permanent_run.hpp"

namespace boot_shell {

/// Always true. The confirm task must keep deciding for as long as the board
/// runs, and a task that returned would be deleted by the system.
// uses-cert: stamp GOLD 16B6-B3D2-00A4-00F0
bool PermanentRun::keepRunning() const
{
    return true;
}

}  // namespace boot_shell
