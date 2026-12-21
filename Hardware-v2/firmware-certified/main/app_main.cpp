// uses-cert: stamp-file GOLD E63B-4EC2-19CD-11F4
/// @file
/// Entry point of the certified firmware: builds the board and runs the boot.

#include "wiring.hpp"

/// Builds the board in this frame and runs the boot. The confirm task keeps
/// pointers into the board, so the entry point parks its own task instead of
/// returning: the board stays alive while the other tasks run.
// uses-cert: stamp GOLD C5AB-5326-BA6C-8E16
extern "C" void app_main(void)
{
    firmware::Board board;
    firmware::runBoot(board);
    board.seams.time.tasks.suspendCurrent();
}
