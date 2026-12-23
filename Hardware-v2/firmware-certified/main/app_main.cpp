// uses-cert: stamp-file GOLD F32F-5B9D-470D-E3E1
/// @file
/// Entry point of the certified firmware: builds the board and runs the boot.

#include <memory>

#include "wiring.hpp"

/// Builds the board on the heap and runs the boot, then parks its own task.
/// The stack of app_main is too small for the board; parking keeps the
/// owner alive, so the board lives as long as the tasks that point into it.
// uses-cert: stamp GOLD 3E92-D371-DBCE-5A35
extern "C" void app_main(void)
{
    const auto board = std::make_unique<firmware::Board>();
    firmware::runBoot(*board);
    board->seams.time.tasks.suspendCurrent();
}
