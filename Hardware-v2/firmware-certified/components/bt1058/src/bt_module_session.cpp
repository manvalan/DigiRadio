// uses-cert: stamp-file GOLD E6B1-3FF3-BA83-979E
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

/// The end of a ping or of a query: an OK after AT+REBOOT says the module is
/// back, and a ping missed while it restarts counts for nothing.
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

/// The end of a command of the settings: once they are done, the pairing
/// window is closed once.
// uses-cert: stamp GOLD A3B2-F4F6-8FC8-C564
void takeSettingsAnswer(const BtCommandAnswer& answer, std::uint32_t nowMs,
                        BtSettingsSupervisor& settings,
                        BtLinkFeatures& features)
{
    settings.onAnswer(answer.outcome, nowMs);
    if (settings.action() == ReconcileAction::Done) {
        features.closePairingAtStart();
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

/// The query of the A2DP state when it is due and the settings are done,
/// else the ping when it is due.
// uses-cert: stamp GOLD 0831-26F8-4422-575E
std::optional<BtOutgoing> probeLine(const BtLinkWatch& link,
                                    ReconcileAction action,
                                    std::uint32_t nowMs)
{
    if (action == ReconcileAction::Done && link.isQueryDue(nowMs)) {
        return BtOutgoing{atLine(BtAtCommand::A2dpStatus),
                          BtCommandOwner::Poll};
    }
    return pingLine(link, nowMs);
}

/// The pairing line or else the probe, when the settings have nothing to
/// write. A restarting module would lose a pairing line.
// uses-cert: stamp GOLD 3757-A3D2-5AB1-2362
std::optional<BtOutgoing> otherLine(std::optional<BtAtCommand> pending,
                                    ReconcileAction action,
                                    std::optional<BtOutgoing> probe)
{
    if (pending && action != ReconcileAction::AwaitRestart) {
        return BtOutgoing{atLine(*pending), BtCommandOwner::Pairing};
    }
    return probe;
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

// uses-cert: stamp GOLD B6F7-86B1-FC1C-9C8E
void BtModuleSession::onEvent(const BtEvent& event, std::uint32_t nowMs)
{
    channel_.onEvent(event);
    routeAnswer(nowMs);
    if (event.kind == BtEventKind::Ok || event.kind == BtEventKind::Banner) {
        link_.hear();
    }
    if (event.kind != BtEventKind::Ok && event.kind != BtEventKind::Error) {
        features_.onEvent(event);
        settings_.onLine(event);
    }
}

// uses-cert: stamp GOLD 11AB-F4C8-8ED0-1E8D
void BtModuleSession::tick(std::uint32_t nowMs, BtPhase phase)
{
    if (phase != phase_) {
        enterPhase(nowMs, phase);
    }
    channel_.tick(nowMs);
    routeAnswer(nowMs);
    features_.tick(nowMs);
    if (phase_ == BtPhase::Ready) {
        settings_.tick(nowMs);
    } else if (phase_ != BtPhase::WaitingModule) {
        // Unpowered or in reset: a window asked meanwhile is dropped too.
        features_.dropPairing();
    }
    // The first query of the A2DP state comes a period after Ready.
    if (status(phase_) != boot::BtStatus::Ready) {
        link_.deferQuery(nowMs);
    }
}

// uses-cert: stamp GOLD 5191-52E1-7AA1-134E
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
    return otherLine(features_.pairing().pending(), settings_.action(),
                     probeLine(link_, settings_.action(), nowMs));
}

// uses-cert: stamp GOLD ECB8-FD48-C2AF-A7BB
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
            features_.markPairingSent();
            break;
        case BtCommandOwner::Ping:
            link_.pingSent(nowMs, phase_);
            break;
        case BtCommandOwner::Poll:
            link_.querySent(nowMs, phase_);
            break;
        case BtCommandOwner::Audio:
            break;
    }
}

// uses-cert: stamp GOLD 736A-5332-0BCA-04CF
ModuleSignal BtModuleSession::moduleSignal() const noexcept
{
    if (features_.pairing().health() == PairingHealth::Stuck) {
        return ModuleSignal::Lost;
    }
    return link_.signal();
}

// uses-cert: stamp GOLD F343-73C8-B861-7560
void BtModuleSession::consumeSignal() noexcept { link_.consumeHeard(); }

// uses-cert: stamp GOLD 6E81-2FF4-36B7-09FA
void BtModuleSession::openPairing(std::uint32_t nowMs) noexcept
{
    features_.openPairing(nowMs);
}

// uses-cert: stamp GOLD C852-5CF0-3928-151D
void BtModuleSession::closePairing() noexcept { features_.closePairing(); }

// uses-cert: stamp GOLD 9E7B-74C8-F20E-DFBF
const BtLinkFeatures& BtModuleSession::features() const noexcept
{
    return features_;
}

// uses-cert: stamp GOLD 6C13-FE5A-E8DA-814F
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

// uses-cert: stamp GOLD EAD4-3FB7-DD27-CFC6
void BtModuleSession::routeAnswer(std::uint32_t nowMs)
{
    const auto answer = channel_.answer();
    if (!answer) {
        return;
    }
    channel_.consumeAnswer();
    switch (answer->owner) {
        case BtCommandOwner::Settings:
            takeSettingsAnswer(*answer, nowMs, settings_, features_);
            break;
        case BtCommandOwner::Ping:
        case BtCommandOwner::Poll:
            takePingAnswer(answer->outcome, settings_, link_);
            break;
        case BtCommandOwner::Audio:
        case BtCommandOwner::Pairing:
            features_.onAnswer(*answer);
            break;
    }
}

// uses-cert: stamp GOLD E891-F261-7354-4AA3
void BtModuleSession::enterPhase(std::uint32_t nowMs, BtPhase phase)
{
    phase_ = phase;
    link_.schedulePing(nowMs, kBtFirstPingMs);
    if (phase == BtPhase::Ready) {
        settings_.begin();
    } else if (phase != BtPhase::WaitingModule) {
        // Off, ResetLow or NoAnswer: the module keeps nothing.
        channel_.reset();
        features_.forgetModule();
    }
    // Only a cut supply is a new power-up, with its one reboot again.
    if (phase == BtPhase::Off) {
        settings_.newPowerUp();
    }
}

}  // namespace bt1058
