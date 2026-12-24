// uses-cert: stamp-file GOLD A957-90E6-A276-4639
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
// uses-cert: stamp GOLD F970-B15E-43B3-1F62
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
// uses-cert: stamp GOLD C5F9-8035-FD75-30BD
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
// uses-cert: stamp GOLD 53E0-0A04-8A23-7219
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
// uses-cert: stamp GOLD 1134-B301-2229-E311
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
// uses-cert: stamp GOLD E9D1-65A8-83DC-6B31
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
// uses-cert: stamp GOLD EC2B-5BB0-F1D2-FD8D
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
// uses-cert: stamp GOLD C182-99F0-96AA-2BBC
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
// uses-cert: stamp GOLD A794-1441-1945-5EBD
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
// uses-cert: stamp GOLD BB23-AFC5-DC3A-9C16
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

// uses-cert: stamp GOLD F794-23E8-EB3B-1386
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

// uses-cert: stamp GOLD FB27-1154-EB69-AE76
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

// uses-cert: stamp GOLD C906-1A8D-042D-19BD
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

// uses-cert: stamp GOLD C797-C9B7-BB4D-BFE4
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

// uses-cert: stamp GOLD 8180-7738-2E7B-7AB6
ModuleSignal BtModuleSession::moduleSignal() const noexcept
{
    if (extras_.link.pairing().health() == PairingHealth::Stuck) {
        return ModuleSignal::Lost;
    }
    return link_.signal();
}

// uses-cert: stamp GOLD 5F6A-9882-0310-1820
void BtModuleSession::consumeSignal() noexcept { link_.consumeHeard(); }

// uses-cert: stamp GOLD A54A-29E3-4B48-C60B
void BtModuleSession::openPairing(core::Instant<core::ms> now) noexcept
{
    extras_.link.openPairing(now);
}

// uses-cert: stamp GOLD ADC1-5980-A7D9-CB71
BtSpeakerJob& BtModuleSession::job() noexcept { return extras_.job; }

// uses-cert: stamp GOLD BCB4-92CB-888D-3F70
const BtLinkFeatures& BtModuleSession::features() const noexcept
{
    return extras_.link;
}

// uses-cert: stamp GOLD BEF5-2A3E-8A34-6804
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

// uses-cert: stamp GOLD 7E21-B0D8-6F39-A28E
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

// uses-cert: stamp GOLD 828E-D7AB-1787-194F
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
