// uses-cert: stamp-file GOLD B8A4-D3BA-BF02-062E
/// @file
/// The conditions of an installation.

#include "recovery/install_preconditions.hpp"

#include "recovery/recovery_constants.hpp"

namespace recovery {

// uses-cert: stamp GOLD 5B78-A0B3-DCD6-BFFF
std::expected<void, InstallRefusal> InstallPreconditions::check(
    const InstallInputs& inputs) noexcept
{
    return checkImage(inputs.board)
        .and_then([&inputs] { return checkQuiet(inputs.board); })
        .and_then([&inputs] { return checkMeans(inputs.board); })
        .and_then([&inputs] { return checkHistory(inputs); });
}

// uses-cert: stamp GOLD 4CEE-1213-309B-A063
InstallPreconditions::Verdict InstallPreconditions::checkImage(
    const BoardFacts& board) noexcept
{
    if (board.running != ImageTrust::Confirmed ||
        board.hour != ListeningHour::Closed) {
        return std::unexpected(InstallRefusal::NotConfirmed);
    }
    return {};
}

// uses-cert: stamp GOLD 2505-8741-3DDD-077F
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

// uses-cert: stamp GOLD 5AB2-4E84-F04A-17B8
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

// uses-cert: stamp GOLD B977-49D0-B47F-0586
InstallPreconditions::Verdict InstallPreconditions::checkHistory(
    const InstallInputs& inputs) noexcept
{
    const auto& record = inputs.record;
    const bool same = record && record->digest == inputs.wanted;
    if (inputs.slotDigest == inputs.wanted ||
        (same && record->stage == InstallStage::Done)) {
        return std::unexpected(InstallRefusal::AlreadyInstalled);
    }
    if (same && record->attempts.value() >= kInstallAttemptsMax) {
        return std::unexpected(InstallRefusal::AttemptsExhausted);
    }
    return {};
}

}  // namespace recovery
