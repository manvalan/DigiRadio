// uses-cert: stamp-file GOLD C3A4-33D0-82E8-8436
/// @file
/// Reading the conditions of an installation.

#include "recovery/install_gate.hpp"

#include "recovery/install_preconditions.hpp"
#include "recovery/recovery_target.hpp"
#include "recovery/slot_preservation.hpp"

namespace recovery {

// uses-cert: stamp GOLD 9E72-0B4E-820C-FC59
std::expected<void, InstallRefusal> InstallGate::pass(
    const InstallerPorts& ports, const RecoveryEntry& entry)
{
    const BoardFacts board = ports.facts.board();
    return InstallPreconditions::checkBoard(board)
        .and_then([&ports] { return checkTarget(ports.slots); })
        .and_then([&] {
            return InstallPreconditions::check(
                {board, entry.fileDigest(), ports.record.read(),
                 slotDigest(ports.target.flash, entry.size()),
                 stateOf(ports)});
        });
}

// uses-cert: stamp GOLD C1C2-FB98-6D39-7CFD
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
// uses-cert: stamp GOLD C6BE-1540-434B-7CB9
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

// uses-cert: stamp GOLD 08C6-5190-F298-E51F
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

// uses-cert: stamp GOLD E83A-1334-C5C4-6B8E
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
