// uses-cert: stamp-file GOLD BFD2-14C4-23C8-19AF
/// @file
/// The conditions of an installation.

#include "recovery/install_preconditions.hpp"

#include "recovery/recovery_constants.hpp"

namespace recovery {

// uses-cert: stamp GOLD 3409-BD8D-59C1-48E9
std::expected<void, InstallRefusal> InstallPreconditions::check(
    const InstallInputs& inputs) noexcept
{
    return checkBoard(inputs.board).and_then(
        [&inputs] { return checkHistory(inputs); });
}

// uses-cert: stamp GOLD F7A4-1367-72BD-2C4E
std::expected<void, InstallRefusal> InstallPreconditions::checkBoard(
    const BoardFacts& board) noexcept
{
    return checkImage(board)
        .and_then([&board] { return checkQuiet(board); })
        .and_then([&board] { return checkMeans(board); });
}

// uses-cert: stamp GOLD 74D0-81AE-70B1-63C8
InstallPreconditions::Verdict InstallPreconditions::checkImage(
    const BoardFacts& board) noexcept
{
    if (board.running != ImageTrust::Confirmed ||
        board.hour != ListeningHour::Closed) {
        return std::unexpected(InstallRefusal::NotConfirmed);
    }
    return {};
}

// uses-cert: stamp GOLD 2C0E-77B0-C506-4B77
InstallPreconditions::Verdict InstallPreconditions::checkQuiet(
    const BoardFacts& board) noexcept
{
    if (board.ota != OtaGate::Idle) {
        return std::unexpected(InstallRefusal::OtaBusy);
    }
    if (board.analog != AnalogSection::Off) {
        return std::unexpected(InstallRefusal::AudioOn);
    }
    if (board.safeSwitch != SafeSwitch::None) {
        return std::unexpected(InstallRefusal::SafeSwitchInProgress);
    }
    return {};
}

// uses-cert: stamp GOLD D3D1-C5AF-01FE-B7E8
InstallPreconditions::Verdict InstallPreconditions::checkMeans(
    const BoardFacts& board) noexcept
{
    if (board.power != PowerSupply::Sufficient) {
        return std::unexpected(InstallRefusal::PowerLow);
    }
    if (board.network != NetworkLink::Up) {
        return std::unexpected(InstallRefusal::NoNetwork);
    }
    return {};
}

// uses-cert: stamp GOLD 9026-3762-F53E-A621
InstallPreconditions::Verdict InstallPreconditions::checkHistory(
    const InstallInputs& inputs) noexcept
{
    const auto& record = inputs.record;
    const bool same = record && record->digest == inputs.wanted;
    if (inputs.slotDigest == inputs.wanted ||
        (same && record->stage == InstallStage::Done)) {
        return std::unexpected(InstallRefusal::AlreadyInstalled);
    }
    return checkTries(inputs);
}

/// Only an intact slot has a last try.
// uses-cert: stamp GOLD 985F-6B95-835B-3D64
InstallPreconditions::Verdict InstallPreconditions::checkTries(
    const InstallInputs& inputs) noexcept
{
    const auto& record = inputs.record;
    if (inputs.state == SlotState::Intact && record &&
        record->digest == inputs.wanted &&
        record->attempts.value() >= kInstallAttemptsMax) {
        return std::unexpected(InstallRefusal::AttemptsExhausted);
    }
    return {};
}

}  // namespace recovery
