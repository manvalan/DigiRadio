// uses-cert: stamp-file GOLD 6FBE-2ADC-D75F-9DFB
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

/// The end of a command of the settings: once they are done, or done but for
/// a role no command sets, the pairing window is closed once.
// uses-cert: stamp GOLD 2E0B-3E7C-6789-4597
void takeSettingsAnswer(const BtCommandAnswer& answer,
                        core::Instant<core::ms> now,
                        BtSettingsSupervisor& settings,
                        BtLinkFeatures& features)
{
    settings.onAnswer(answer.outcome, now);
    if (settings.action() == ReconcileAction::Done ||
        settings.failure() == ReconcileFailure::RoleUnsupported) {
        features.closePairingAtStart();
    }
}

/// The ping, when it is due.
// uses-cert: stamp GOLD E15B-23A0-185E-36B2
std::optional<BtOutgoing> pingLine(const BtLinkWatch& link,
                                   core::Instant<core::ms> now)
{
    if (link.isPingDue(now)) {
        return BtOutgoing{atLine(BtAtCommand::Ping), BtCommandOwner::Ping};
    }
    return std::nullopt;
}

/// The query of the A2DP state when it is due and the settings are done,
/// else the ping when it is due.
// uses-cert: stamp GOLD 09E8-5D4B-17D0-8767
std::optional<BtOutgoing> probeLine(const BtLinkWatch& link,
                                    ReconcileAction action,
                                    core::Instant<core::ms> now)
{
    if (action == ReconcileAction::Done && link.isQueryDue(now)) {
        return BtOutgoing{atLine(BtAtCommand::A2dpStatus),
                          BtCommandOwner::Poll};
    }
    return pingLine(link, now);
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

/// Status of each failure, in the order of ReconcileFailure.
constexpr auto kFailureStatus = std::to_array<boot::BtStatus>(
    {boot::BtStatus::Ready, boot::BtStatus::NoAnswer,
     boot::BtStatus::SettingsRefused, boot::BtStatus::SettingsNotPersisted,
     boot::BtStatus::RoleUnsupported});

/// Status of a powered module that answered, from its settings.
// uses-cert: stamp GOLD B587-8AC5-2F4A-62A2
boot::BtStatus readyStatus(ReconcileAction action, ReconcileFailure failure)
{
    if (action == ReconcileAction::Done) {
        return boot::BtStatus::Ready;
    }
    if (action != ReconcileAction::Failed) {
        return boot::BtStatus::Configuring;
    }
    return kFailureStatus[static_cast<std::size_t>(
        std::to_underlying(failure))];
}

/// Status of each phase before Ready, in the order of BtPhase.
constexpr auto kPhaseStatus = std::to_array<boot::BtStatus>(
    {boot::BtStatus::AnalogOff, boot::BtStatus::Resetting,
     boot::BtStatus::WaitingModule});

}  // namespace

// uses-cert: stamp GOLD 8D99-22CC-5438-88D3
void BtModuleSession::onEvent(const BtEvent& event, core::Instant<core::ms> now)
{
    channel_.onEvent(event);
    routeAnswer(now);
    if (event.kind == BtEventKind::Ok || event.kind == BtEventKind::Banner) {
        link_.hear();
    }
    if (event.kind != BtEventKind::Ok && event.kind != BtEventKind::Error) {
        features_.onEvent(event);
        settings_.onLine(event);
    }
}

// uses-cert: stamp GOLD 233F-BB27-B830-2411
void BtModuleSession::tick(core::Instant<core::ms> now, BtPhase phase)
{
    if (phase != phase_) {
        enterPhase(now, phase);
    }
    channel_.tick(now);
    routeAnswer(now);
    features_.tick(now);
    if (phase_ == BtPhase::Ready) {
        settings_.tick(now);
    } else if (phase_ != BtPhase::WaitingModule) {
        // Unpowered or in reset: a window asked meanwhile is dropped too.
        features_.dropPairing();
    }
    // The first query of the A2DP state comes a period after Ready.
    if (status(phase_) != boot::BtStatus::Ready) {
        link_.deferQuery(now);
    }
}

// uses-cert: stamp GOLD 6D84-E884-285E-95F8
std::optional<BtOutgoing> BtModuleSession::nextLine(
    core::Instant<core::ms> now) const
{
    const bool idle = channel_.isIdle();
    // A module that sends no banner is found by its OK to a ping.
    if (idle && phase_ == BtPhase::WaitingModule) {
        return pingLine(link_, now);
    }
    if (!idle || phase_ != BtPhase::Ready) {
        return std::nullopt;
    }
    if (settings_.action() == ReconcileAction::Send) {
        return BtOutgoing{settings_.lineToSend(), BtCommandOwner::Settings};
    }
    return otherLine(features_.pairing().pending(), settings_.action(),
                     probeLine(link_, settings_.action(), now));
}

// uses-cert: stamp GOLD EA0E-C915-7DE3-48C7
void BtModuleSession::markWritten(BtCommandOwner owner,
                                  core::Instant<core::ms> now)
{
    channel_.submit(owner, now);
    switch (owner) {
        case BtCommandOwner::Settings:
            settings_.markSent(now);
            if (settings_.action() == ReconcileAction::AwaitRestart) {
                link_.schedulePing(now, kBtRestartSettleMs);
            }
            break;
        case BtCommandOwner::Pairing:
            features_.markPairingSent();
            break;
        case BtCommandOwner::Ping:
            link_.pingSent(now, phase_);
            break;
        case BtCommandOwner::Poll:
            link_.querySent(now, phase_);
            break;
        case BtCommandOwner::Audio:
            break;
    }
}

// uses-cert: stamp GOLD 8AE1-413D-E2DF-F7C4
ModuleSignal BtModuleSession::moduleSignal() const noexcept
{
    if (features_.pairing().health() == PairingHealth::Stuck) {
        return ModuleSignal::Lost;
    }
    return link_.signal();
}

// uses-cert: stamp GOLD C629-2163-E8BE-B1B6
void BtModuleSession::consumeSignal() noexcept { link_.consumeHeard(); }

// uses-cert: stamp GOLD 9022-630A-10FD-1602
void BtModuleSession::openPairing(core::Instant<core::ms> now) noexcept
{
    features_.openPairing(now);
}

// uses-cert: stamp GOLD 3A94-A01F-C785-01CC
void BtModuleSession::closePairing() noexcept { features_.closePairing(); }

// uses-cert: stamp GOLD 7304-BEE9-4B82-407F
const BtLinkFeatures& BtModuleSession::features() const noexcept
{
    return features_;
}

// uses-cert: stamp GOLD 06A6-644B-A69E-53B4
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

// uses-cert: stamp GOLD 6948-40F7-2DCB-D3D6
void BtModuleSession::routeAnswer(core::Instant<core::ms> now)
{
    const auto answer = channel_.answer();
    if (!answer) {
        return;
    }
    channel_.consumeAnswer();
    switch (answer->owner) {
        case BtCommandOwner::Settings:
            takeSettingsAnswer(*answer, now, settings_, features_);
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

// uses-cert: stamp GOLD 9C1C-503D-C950-B3B9
void BtModuleSession::enterPhase(core::Instant<core::ms> now, BtPhase phase)
{
    phase_ = phase;
    link_.schedulePing(now, kBtFirstPingMs);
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
