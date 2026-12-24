// uses-cert: stamp-file GOLD C78A-6373-8BD0-FDA5
/// @file
/// Reading the conditions of an installation.

#include "recovery/install_gate.hpp"

#include "recovery/install_preconditions.hpp"
#include "recovery/recovery_target.hpp"

namespace recovery {

// uses-cert: stamp GOLD 70B9-77CD-E4FC-3709
std::expected<void, InstallRefusal> InstallGate::pass(
    const InstallerPorts& ports, const RecoveryEntry& entry)
{
    const BoardFacts board = ports.facts.board();
    return InstallPreconditions::checkBoard(board)
        .and_then([&ports] { return checkTarget(ports.slots); })
        .and_then([&] {
            return InstallPreconditions::check(
                {board, entry.fileDigest(), ports.record.read(),
                 slotDigest(ports.flash, entry.size())});
        });
}

// uses-cert: stamp GOLD 3598-E53A-8E82-C838
std::expected<void, InstallRefusal> InstallGate::checkTarget(
    boot::ISlotTable& slots)
{
    const auto first = slots.describe(boot::SlotNumber{0});
    const auto second = slots.describe(boot::SlotNumber{1});
    if (!first || !second) {
        return std::unexpected(InstallRefusal::TargetRunning);
    }
    return RecoveryTarget::select(*first, *second)
        .transform([](core::SlotIndex) {});
}

// uses-cert: stamp GOLD 620C-8A11-53CB-FF04
std::optional<core::Sha256Digest> InstallGate::slotDigest(
    const ISlotFlash& flash, ImageSize length)
{
    const auto held = flash.fileDigest(length);
    if (!held) {
        return std::nullopt;
    }
    return *held;
}

}  // namespace recovery
