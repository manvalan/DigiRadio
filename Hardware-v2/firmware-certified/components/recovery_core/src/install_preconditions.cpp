// uses-cert: stamp-file GOLD 9FF6-8100-BBF6-62F4
/// @file
/// The conditions of an installation.

#include "recovery/install_preconditions.hpp"

#include "recovery/recovery_constants.hpp"

namespace recovery {

// uses-cert: stamp GOLD 8E3E-2361-AB2B-7A2D
std::expected<void, InstallRefusal> InstallPreconditions::check(
    const InstallInputs& inputs) noexcept
{
    return checkBoard(inputs.board).and_then(
        [&inputs] { return checkHistory(inputs); });
}

// uses-cert: stamp GOLD 8523-AFE8-9CCF-F079
std::expected<void, InstallRefusal> InstallPreconditions::checkBoard(
    const BoardFacts& board) noexcept
{
    return checkImage(board)
        .and_then([&board] { return checkQuiet(board); })
        .and_then([&board] { return checkMeans(board); });
}

// uses-cert: stamp GOLD C5FD-45D6-16AE-A696
InstallPreconditions::Verdict InstallPreconditions::checkImage(
    const BoardFacts& board) noexcept
{
    if (board.running != ImageTrust::Confirmed ||
        board.hour != ListeningHour::Closed) {
        return std::unexpected(InstallRefusal::NotConfirmed);
    }
    return {};
}

// uses-cert: stamp GOLD 68B9-1C88-FD13-9659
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

// uses-cert: stamp GOLD 33F6-31ED-58CF-C0E9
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

// uses-cert: stamp GOLD 3020-6DE8-4F7F-B3DD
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
