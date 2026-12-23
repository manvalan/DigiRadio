// uses-cert: stamp-file GOLD 32E3-91C4-CC02-F899
/// @file
/// The atomic cell of the state of the copy.

#include "boot/mirror_status_cell.hpp"

namespace boot {

// uses-cert: stamp GOLD 2A66-AB37-5A92-67B4
void MirrorStatusCell::set(MirrorOutcome outcome) noexcept
{
    outcome_.store(outcome);
}

// uses-cert: stamp GOLD 73D9-1038-42EF-3BF3
MirrorOutcome MirrorStatusCell::get() const noexcept
{
    return outcome_.load();
}

}  // namespace boot
