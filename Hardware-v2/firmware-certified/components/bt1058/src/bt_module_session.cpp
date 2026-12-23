// uses-cert: stamp-file GOLD 6700-158E-3624-A27B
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
/// else the ping when it is due. A streaming module is left alone for the
/// streaming period, unless a miss is to be confirmed or it is restarting.
// uses-cert: stamp GOLD 5995-D09B-8A62-FA65
std::optional<BtOutgoing> probeLine(const BtLinkWatch& link,
                                    ReconcileAction action,
                                    core::Instant<core::ms> now,
                                    A2dpState audio)
{
    if (audio == A2dpState::Streaming &&
        action != ReconcileAction::AwaitRestart && link.isHeldBack(now)) {
        return std::nullopt;
    }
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

/// The line of a ready module with no command in flight: the settings
/// first, then the order alone, then the pairing window, the audio, the
/// query and the ping.
// uses-cert: stamp GOLD F654-0C08-E194-7DA2
std::optional<BtOutgoing> readyLine(const BtSettingsSupervisor& settings,
                                    const BtSessionFeatures& extras,
                                    const BtLinkWatch& link,
                                    core::Instant<core::ms> now)
{
    if (settings.action() == ReconcileAction::Send) {
        return BtOutgoing{settings.lineToSend(), BtCommandOwner::Settings};
    }
    const auto own = extras.job.nextLine(now);
    if (extras.job.isExclusive()) {
        return own;
    }
    return otherLine(extras.link.pairing().pending(), settings.action(),
                     own ? own
                         : probeLine(link, settings.action(), now,
                                     extras.link.a2dp()));
}

/// Records a line of the settings: after AT+REBOOT the ping waits.
// uses-cert: stamp GOLD 71E3-942C-B077-9E39
void markSettingsLine(BtSettingsSupervisor& settings, BtLinkWatch& link,
                      core::Instant<core::ms> now)
{
    settings.markSent(now);
    if (settings.action() == ReconcileAction::AwaitRestart) {
        link.schedulePing(now, kBtRestartSettleMs);
    }
}

/// Ends an order the module can no longer carry out.
// uses-cert: stamp GOLD C9B1-2D77-FED8-EDF0
void superviseJob(BtSpeakerJob& job, boot::BtStatus status, BtPhase phase)
{
    if (status != boot::BtStatus::Ready) {
        job.abort(phase == BtPhase::Off ? BtJobFailure::AnalogOff
                                        : BtJobFailure::NotReady);
    }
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

// uses-cert: stamp GOLD 7305-F7A1-4D97-B2BF
void BtModuleSession::onEvent(const BtEvent& event, core::Instant<core::ms> now)
{
    channel_.onEvent(event);
    routeAnswer(now);
    if (event.kind == BtEventKind::Ok || event.kind == BtEventKind::Banner) {
        link_.hear();
    }
    if (event.kind != BtEventKind::Ok && event.kind != BtEventKind::Error) {
        extras_.link.onEvent(event);
        settings_.onLine(event);
        extras_.job.onEvent(event);
    }
}

// uses-cert: stamp GOLD 2E43-0628-F7F6-6CB1
void BtModuleSession::tick(core::Instant<core::ms> now, BtPhase phase)
{
    if (phase != phase_) {
        enterPhase(now, phase);
    }
    channel_.tick(now);
    routeAnswer(now);
    extras_.link.tick(now);
    extras_.job.tick(now, extras_.link.a2dp());
    if (phase_ == BtPhase::Ready) {
        settings_.tick(now);
    } else if (phase_ != BtPhase::WaitingModule) {
        // Unpowered or in reset: a window asked meanwhile is dropped too.
        extras_.link.dropPairing();
    }
    superviseJob(extras_.job, status(phase_), phase_);
    // The first query of the A2DP state comes a period after Ready, or
    // after the end of an order.
    if (status(phase_) != boot::BtStatus::Ready || extras_.job.isExclusive()) {
        link_.deferQuery(now);
    }
}

// uses-cert: stamp GOLD 6F3C-7A2C-F699-C75E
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
    return readyLine(settings_, extras_, link_, now);
}

// uses-cert: stamp GOLD C1E5-A427-D843-2498
void BtModuleSession::markWritten(const BtOutgoing& written,
                                  core::Instant<core::ms> now)
{
    channel_.submit(written.owner, now, written.budget);
    switch (written.owner) {
        case BtCommandOwner::Settings:
            markSettingsLine(settings_, link_, now);
            break;
        case BtCommandOwner::Pairing:
            extras_.link.markPairingSent();
            break;
        case BtCommandOwner::Ping:
            link_.pingSent(now, phase_);
            break;
        case BtCommandOwner::Poll:
            link_.querySent(now, phase_);
            break;
        default:
            extras_.job.markSent(written.owner, now);
            break;
    }
}

// uses-cert: stamp GOLD 413E-5B7D-1A25-1398
ModuleSignal BtModuleSession::moduleSignal() const noexcept
{
    if (extras_.link.pairing().health() == PairingHealth::Stuck) {
        return ModuleSignal::Lost;
    }
    return link_.signal();
}

// uses-cert: stamp GOLD 358A-DAD9-C566-F390
void BtModuleSession::consumeSignal() noexcept { link_.consumeHeard(); }

// uses-cert: stamp GOLD E5C3-14EC-1FD4-C967
void BtModuleSession::openPairing(core::Instant<core::ms> now) noexcept
{
    extras_.link.openPairing(now);
}

// uses-cert: stamp GOLD 6B31-3C41-B4F8-E3F7
BtSpeakerJob& BtModuleSession::job() noexcept { return extras_.job; }

// uses-cert: stamp GOLD A1E9-BA1B-B9D6-6C25
const BtLinkFeatures& BtModuleSession::features() const noexcept
{
    return extras_.link;
}

// uses-cert: stamp GOLD 6A7F-409D-D1EE-6D8A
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

// uses-cert: stamp GOLD ED68-8DD0-C19D-C677
void BtModuleSession::routeAnswer(core::Instant<core::ms> now)
{
    const auto answer = channel_.answer();
    if (!answer) {
        return;
    }
    channel_.consumeAnswer();
    switch (answer->owner) {
        case BtCommandOwner::Settings:
            takeSettingsAnswer(*answer, now, settings_, extras_.link);
            break;
        case BtCommandOwner::Ping:
        case BtCommandOwner::Poll:
            takePingAnswer(answer->outcome, settings_, link_);
            break;
        case BtCommandOwner::Audio:
        case BtCommandOwner::Pairing:
            extras_.link.onAnswer(*answer);
            break;
        default:
            extras_.job.onAnswer(answer->outcome);
            break;
    }
}

// uses-cert: stamp GOLD 79A7-5944-2462-97D0
void BtModuleSession::enterPhase(core::Instant<core::ms> now, BtPhase phase)
{
    phase_ = phase;
    link_.schedulePing(now, kBtFirstPingMs);
    if (phase == BtPhase::Ready) {
        settings_.begin();
    } else if (phase != BtPhase::WaitingModule) {
        // Off, ResetLow or NoAnswer: the module keeps nothing.
        channel_.reset();
        extras_.link.forgetModule();
    }
    // Only a cut supply is a new power-up, with its one reboot again.
    if (phase == BtPhase::Off) {
        settings_.newPowerUp();
    }
}

}  // namespace bt1058
