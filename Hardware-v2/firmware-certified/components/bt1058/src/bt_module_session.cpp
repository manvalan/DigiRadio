// uses-cert: stamp-file GOLD A24F-5812-05D1-2BB1
/// @file
/// Conversation with a powered BT1058.

#include "bt1058/bt_module_session.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

#include "bt1058/bt_at_line.hpp"
#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_session_constants.hpp"

namespace bt1058 {

namespace {

/// The end of a ping: an OK after AT+REBOOT says the module is back, and
/// a ping missed while it restarts counts for nothing.
// uses-cert: stamp GOLD 5CF2-E221-EC17-8382
void takePingAnswer(BtAnswerOutcome outcome, BtSettingsSupervisor& settings,
                    BtLinkWatch& link)
{
    const bool restarting = settings.action() == ReconcileAction::AwaitRestart;
    if (outcome == BtAnswerOutcome::Ok) {
        link.pingAnswered();
        if (restarting) {
            settings.begin();
        }
    } else if (outcome == BtAnswerOutcome::TimedOut && !restarting) {
        link.pingMissed();
    }
}

/// The ping, when it is due.
// uses-cert: stamp GOLD 6D38-9E8B-9C7F-943F
std::optional<BtOutgoing> pingLine(const BtLinkWatch& link,
                                   std::uint32_t nowMs)
{
    if (link.isPingDue(nowMs)) {
        return BtOutgoing{atLine(BtAtCommand::Ping), BtCommandOwner::Ping};
    }
    return std::nullopt;
}

/// The pairing line or the ping, when the settings have nothing to write.
/// A restarting module would lose a pairing line.
// uses-cert: stamp GOLD F9AC-4903-481A-4AD3
std::optional<BtOutgoing> otherLine(const BtPairingWindow& pairing,
                                    const BtLinkWatch& link,
                                    ReconcileAction action,
                                    std::uint32_t nowMs)
{
    const auto pending = pairing.pending();
    if (pending && action != ReconcileAction::AwaitRestart) {
        return BtOutgoing{atLine(*pending), BtCommandOwner::Pairing};
    }
    return pingLine(link, nowMs);
}

/// Status of a powered module that answered, from its settings.
// uses-cert: stamp GOLD 2AFA-1C92-C231-06A4
boot::BtStatus readyStatus(ReconcileAction action, ReconcileFailure failure)
{
    if (action == ReconcileAction::Done) {
        return boot::BtStatus::Ready;
    }
    if (action != ReconcileAction::Failed) {
        return boot::BtStatus::Configuring;
    }
    if (failure == ReconcileFailure::NotPersisted) {
        return boot::BtStatus::SettingsNotPersisted;
    }
    return failure == ReconcileFailure::Refused
               ? boot::BtStatus::SettingsRefused
               : boot::BtStatus::NoAnswer;
}

/// Status of each phase before Ready, in the order of BtPhase.
constexpr auto kPhaseStatus = std::to_array<boot::BtStatus>(
    {boot::BtStatus::AnalogOff, boot::BtStatus::Resetting,
     boot::BtStatus::WaitingModule});

}  // namespace

// uses-cert: stamp GOLD 7BB9-E730-3C82-577F
void BtModuleSession::onEvent(const BtEvent& event, std::uint32_t nowMs)
{
    channel_.onEvent(event);
    routeAnswer(nowMs);
    if (event.kind == BtEventKind::Ok || event.kind == BtEventKind::Banner) {
        link_.hear();
    }
    if (event.kind != BtEventKind::Ok && event.kind != BtEventKind::Error) {
        tracker_.onEvent(event);
        settings_.onLine(event);
    }
}

// uses-cert: stamp GOLD 943A-90A6-592E-B617
void BtModuleSession::tick(std::uint32_t nowMs, BtPhase phase)
{
    if (phase != phase_) {
        enterPhase(nowMs, phase);
    }
    channel_.tick(nowMs);
    routeAnswer(nowMs);
    pairing_.tick(nowMs);
    if (phase_ == BtPhase::Ready) {
        settings_.tick(nowMs);
    } else if (phase_ != BtPhase::WaitingModule) {
        // Unpowered or in reset: a window asked meanwhile is dropped too.
        pairing_.forget();
    }
}

// uses-cert: stamp GOLD A2B3-D944-6B92-6D0E
std::optional<BtOutgoing> BtModuleSession::nextLine(std::uint32_t nowMs) const
{
    const bool idle = channel_.isIdle();
    // A module that sends no banner is found by its OK to a ping.
    if (idle && phase_ == BtPhase::WaitingModule) {
        return pingLine(link_, nowMs);
    }
    if (!idle || phase_ != BtPhase::Ready) {
        return std::nullopt;
    }
    if (settings_.action() == ReconcileAction::Send) {
        return BtOutgoing{settings_.lineToSend(), BtCommandOwner::Settings};
    }
    return otherLine(pairing_, link_, settings_.action(), nowMs);
}

// uses-cert: stamp GOLD 2B3D-E67E-4FC1-0685
void BtModuleSession::markWritten(BtCommandOwner owner, std::uint32_t nowMs)
{
    channel_.submit(owner, nowMs);
    switch (owner) {
        case BtCommandOwner::Settings:
            settings_.markSent(nowMs);
            if (settings_.action() == ReconcileAction::AwaitRestart) {
                link_.schedulePing(nowMs, kBtRestartSettleMs);
            }
            break;
        case BtCommandOwner::Pairing:
            pairing_.markSent();
            break;
        case BtCommandOwner::Ping:
            link_.pingSent(nowMs, phase_);
            break;
        case BtCommandOwner::Audio:
            break;
    }
}

// uses-cert: stamp GOLD DE32-E7A4-E197-5593
ModuleSignal BtModuleSession::moduleSignal() const noexcept
{
    return link_.signal();
}

// uses-cert: stamp GOLD 7062-B5D6-45CF-74A0
void BtModuleSession::consumeSignal() noexcept { link_.consumeHeard(); }

// uses-cert: stamp GOLD 3A57-1850-CE83-4E0A
void BtModuleSession::openPairing(std::uint32_t nowMs) noexcept
{
    pairing_.open(nowMs);
}

// uses-cert: stamp GOLD 18C6-31BF-1021-17C0
void BtModuleSession::closePairing() noexcept { pairing_.close(); }

// uses-cert: stamp GOLD 35C8-378F-5C5F-CB38
std::uint32_t BtModuleSession::pairingRefusals() const noexcept
{
    return pairingRefusals_;
}

// uses-cert: stamp GOLD E8AD-68F6-82A8-A6BF
boot::BtStatus BtModuleSession::status(BtPhase phase) const noexcept
{
    if (phase == BtPhase::Ready) {
        return readyStatus(settings_.action(), settings_.failure());
    }
    if (phase == BtPhase::NoAnswer) {
        return boot::BtStatus::NoAnswer;
    }
    return kPhaseStatus[static_cast<std::size_t>(std::to_underlying(phase))];
}

// uses-cert: stamp GOLD 3470-CA5E-CCE8-C7A9
void BtModuleSession::routeAnswer(std::uint32_t nowMs)
{
    const auto answer = channel_.answer();
    if (!answer) {
        return;
    }
    channel_.consumeAnswer();
    switch (answer->owner) {
        case BtCommandOwner::Settings:
            settings_.onAnswer(answer->outcome, nowMs);
            break;
        case BtCommandOwner::Ping:
            takePingAnswer(answer->outcome, settings_, link_);
            break;
        case BtCommandOwner::Audio:
            tracker_.onAudioAnswer(answer->outcome);
            break;
        case BtCommandOwner::Pairing:
            pairingRefusals_ +=
                answer->outcome == BtAnswerOutcome::Error ? 1 : 0;
            break;
    }
}

// uses-cert: stamp GOLD 72C3-9E4F-5DB9-2585
void BtModuleSession::enterPhase(std::uint32_t nowMs, BtPhase phase)
{
    phase_ = phase;
    link_.schedulePing(nowMs, kBtFirstPingMs);
    if (phase == BtPhase::Ready) {
        settings_.begin();
    } else if (phase != BtPhase::WaitingModule) {
        // Off, ResetLow or NoAnswer: the module keeps nothing.
        channel_.reset();
        tracker_.forgetModule();
    }
    // Only a cut supply is a new power-up, with its one reboot again.
    if (phase == BtPhase::Off) {
        settings_.newPowerUp();
    }
}

}  // namespace bt1058
