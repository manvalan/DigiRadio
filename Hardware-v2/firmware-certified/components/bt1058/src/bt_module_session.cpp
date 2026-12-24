// uses-cert: stamp-file GOLD 3A45-FB39-B301-4891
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
/// first, unless they wait for the DSP, then the order alone, then the
/// pairing window, the audio, the query and the ping.
// uses-cert: stamp GOLD 1042-D935-FC40-B538
std::optional<BtOutgoing> readyLine(const BtSettingsSupervisor& settings,
                                    const BtSessionFeatures& extras,
                                    const BtLinkWatch& link,
                                    core::Instant<core::ms> now)
{
    // Held for the DSP, they write nothing and the ping goes on.
    if (settings.action() == ReconcileAction::Send && !settings.isHeld()) {
        return BtOutgoing{settings.lineToSend(), BtCommandOwner::Settings};
    }
    const auto own = extras.job.nextLine(now);
    if (extras.job.isExclusive()) {
        return own;
    }
    return otherLine(extras.link.pairing().pending(), settings.action(),
                     own ? own
                         : probeLine(link, settings.action(), now,
                                     extras.link.tracker().state()));
}

/// Records a line of the settings: after AT+REBOOT the ping waits and the
/// format the module told before is forgotten.
// uses-cert: stamp GOLD B21A-85E6-E30C-5E0B
void markSettingsLine(BtSettingsSupervisor& settings, BtLinkWatch& link,
                      BtLinkFeatures& features, core::Instant<core::ms> now)
{
    settings.markSent(now);
    if (settings.action() == ReconcileAction::AwaitRestart) {
        link.schedulePing(now, kBtRestartSettleMs);
        features.forgetFormat();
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

// uses-cert: stamp GOLD E78A-25D3-EA59-417B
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

// uses-cert: stamp GOLD 3BEB-95A6-3596-85E1
void BtModuleSession::tick(core::Instant<core::ms> now, BtConditions at)
{
    if (at.phase != phase_) {
        enterPhase(now, at.phase);
    }
    channel_.tick(now);
    routeAnswer(now);
    extras_.link.tick(now, at.dsp);
    extras_.job.tick(now, extras_.link.tracker().state());
    if (phase_ == BtPhase::Ready) {
        settings_.tick(now, at.dsp);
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

// uses-cert: stamp GOLD 97E7-075B-9FBF-1B2A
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

// uses-cert: stamp GOLD 7F6E-C79F-1CDE-0390
void BtModuleSession::markWritten(const BtOutgoing& written,
                                  core::Instant<core::ms> now)
{
    channel_.submit(written.owner, now, written.budget);
    switch (written.owner) {
        case BtCommandOwner::Settings:
            markSettingsLine(settings_, link_, extras_.link, now);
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

// uses-cert: stamp GOLD 8967-97C7-D9A3-B1A5
ModuleSignal BtModuleSession::moduleSignal() const noexcept
{
    if (extras_.link.pairing().health() == PairingHealth::Stuck) {
        return ModuleSignal::Lost;
    }
    return link_.signal();
}

// uses-cert: stamp GOLD EF91-DE9F-05DB-B09A
void BtModuleSession::consumeSignal() noexcept { link_.consumeHeard(); }

// uses-cert: stamp GOLD 4D06-6B0F-5ABB-AD93
void BtModuleSession::openPairing(core::Instant<core::ms> now) noexcept
{
    extras_.link.openPairing(now);
}

// uses-cert: stamp GOLD F501-26E1-AA26-B69E
BtSpeakerJob& BtModuleSession::job() noexcept { return extras_.job; }

// uses-cert: stamp GOLD 397A-A441-304E-C2D1
const BtLinkFeatures& BtModuleSession::features() const noexcept
{
    return extras_.link;
}

// uses-cert: stamp GOLD EA99-5A1B-4148-4DE7
boot::BtStatus BtModuleSession::status(BtPhase phase) const noexcept
{
    if (phase == BtPhase::Ready && settings_.isHeld()) {
        return boot::BtStatus::WaitingDsp;
    }
    if (phase == BtPhase::Ready) {
        return readyStatus(settings_.action(), settings_.failure());
    }
    if (phase == BtPhase::NoAnswer) {
        return boot::BtStatus::NoAnswer;
    }
    return kPhaseStatus[static_cast<std::size_t>(std::to_underlying(phase))];
}

// uses-cert: stamp GOLD 7FA5-2B90-AB2C-87B6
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

// uses-cert: stamp GOLD 2961-D90B-219A-D775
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
