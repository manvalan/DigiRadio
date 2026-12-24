// uses-cert: stamp-file GOLD 15F3-F2E4-B32A-31C0
/// @file
/// Reading the conditions of an installation.

#include "recovery/install_gate.hpp"

#include "recovery/install_preconditions.hpp"
#include "recovery/recovery_target.hpp"
#include "recovery/slot_preservation.hpp"

namespace recovery {

// uses-cert: stamp GOLD 416D-09E8-51EE-A298
std::expected<void, InstallRefusal> InstallGate::pass(
    const InstallerPorts& ports, const RecoveryEntry& entry)
{
    const BoardFacts board = ports.facts.board();
    return InstallPreconditions::checkBoard(board)
        .and_then([&ports] { return checkTarget(ports); })
        .and_then([&] {
            return InstallPreconditions::check(
                {board, entry.fileDigest(), ports.record.read(),
                 slotDigest(ports.target.flash, entry.size()),
                 stateOf(ports)});
        });
}

// uses-cert: stamp GOLD 21EF-A4F0-3943-377C
std::optional<boot::SlotContent> InstallGate::targetContent(
    boot::ISlotTable& slots)
{
    const boot::SlotNumber first{0};
    const auto other = slots.describe(
        slots.runningIndex() == first ? boot::SlotNumber{1} : first);
    if (!other) {
        return std::nullopt;
    }
    return other->content();
}

/// A slot marked as touched is intact again when the old file reads back.
// uses-cert: stamp GOLD DADD-55DA-1849-E95C
SlotState InstallGate::stateOf(const InstallerPorts& ports)
{
    if (targetContent(ports.slots) == boot::SlotContent::Empty) {
        return SlotState::Touched;
    }
    const auto record = ports.record.read();
    if (!record || record->stage != InstallStage::Erasing) {
        return SlotState::Intact;
    }
    const bool back =
        record->previous &&
        SlotPreservation::holds(ports.target.flash, *record->previous);
    return back ? SlotState::Intact : SlotState::Touched;
}

/// The flash learns the slot here, so no change can come before the rule.
// uses-cert: stamp GOLD 7249-8B37-4FC0-15D4
std::expected<void, InstallRefusal> InstallGate::checkTarget(
    const InstallerPorts& ports)
{
    const auto slot = named(ports.slots);
    if (!slot) {
        ports.target.flash.aim(std::nullopt);
        return std::unexpected(slot.error());
    }
    ports.target.flash.aim(*slot);
    return {};
}

// uses-cert: stamp GOLD 802B-5C36-20AB-333E
std::expected<RecoverySlot, InstallRefusal> InstallGate::named(
    boot::ISlotTable& slots)
{
    const auto first = slots.describe(boot::SlotNumber{0});
    const auto second = slots.describe(boot::SlotNumber{1});
    if (!first || !second) {
        return std::unexpected(InstallRefusal::TargetRunning);
    }
    return RecoveryTarget::select(*first, *second);
}

// uses-cert: stamp GOLD 2899-7DD0-2A68-43A4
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
