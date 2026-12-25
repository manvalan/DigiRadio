// uses-cert: stamp-file GOLD 5BDB-C007-8F00-087F
/// @file
/// Reading the conditions of an installation.

#include "recovery/install_gate.hpp"

#include "recovery/install_preconditions.hpp"
#include "recovery/recovery_target.hpp"
#include "recovery/slot_preservation.hpp"

namespace recovery {

// uses-cert: stamp GOLD 8289-AE3E-5601-1E87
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

/// A restart asked by anyone is read from the facts; a choice of the safe
/// slot that has not asked for it yet holds the arbiter.
// uses-cert: stamp GOLD C5BD-ABE5-4657-78F5
std::expected<void, InstallRefusal> InstallGate::reserve(
    const InstallerPorts& ports)
{
    if (ports.facts.board().safeSwitch != SafeSwitch::None ||
        !ports.target.arbiter.claim(boot::SafeSlotUse::Rewrite)) {
        return std::unexpected(InstallRefusal::SafeSwitchInProgress);
    }
    return {};
}

// uses-cert: stamp GOLD E885-132D-084C-E021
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
// uses-cert: stamp GOLD 8906-2791-B6F4-3192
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
// uses-cert: stamp GOLD 1A53-5121-AA2B-9DF1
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

// uses-cert: stamp GOLD D8E8-255F-6234-3519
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

// uses-cert: stamp GOLD 1EA7-8A0C-9172-C665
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
