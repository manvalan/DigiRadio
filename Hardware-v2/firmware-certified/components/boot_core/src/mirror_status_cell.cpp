// uses-cert: stamp-file GOLD B6AA-AFC1-E984-3C41
/// @file
/// The atomic cell of the state of the copy.

#include "boot/mirror_status_cell.hpp"

namespace boot {

// uses-cert: stamp GOLD 72B7-3639-8624-5C4B
void MirrorStatusCell::set(MirrorOutcome outcome) noexcept
{
    outcome_.store(outcome);
}

// uses-cert: stamp GOLD 87AE-4118-3CE1-3E5B
MirrorOutcome MirrorStatusCell::get() const noexcept
{
    return outcome_.load();
}

}  // namespace boot
