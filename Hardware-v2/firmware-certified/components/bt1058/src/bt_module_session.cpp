// uses-cert: stamp-file GOLD 1391-6209-9EB4-248A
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

// uses-cert: stamp GOLD 9D69-A87C-71EF-F5F8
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

// uses-cert: stamp GOLD 7E5E-A2BA-3959-631B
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

// uses-cert: stamp GOLD C60A-01D6-EF2A-06C8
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
    return otherLine(features_.pendingPairing(), settings_.action(),
                     probeLine(link_, settings_.action(), nowMs));
}

// uses-cert: stamp GOLD 54AA-37D5-8861-3A5A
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

// uses-cert: stamp GOLD 27E7-92BC-0E47-7A3D
ModuleSignal BtModuleSession::moduleSignal() const noexcept
{
    return link_.signal();
}

// uses-cert: stamp GOLD 58B3-C098-DCC6-DC0B
void BtModuleSession::consumeSignal() noexcept { link_.consumeHeard(); }

// uses-cert: stamp GOLD 798E-B765-2584-E5BD
void BtModuleSession::openPairing(std::uint32_t nowMs) noexcept
{
    features_.openPairing(nowMs);
}

// uses-cert: stamp GOLD E26E-8519-D9FD-3AA4
void BtModuleSession::closePairing() noexcept { features_.closePairing(); }

// uses-cert: stamp GOLD 7469-C7C2-762F-5ECF
const BtLinkFeatures& BtModuleSession::features() const noexcept
{
    return features_;
}

// uses-cert: stamp GOLD 9F05-0413-7B45-40D0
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

// uses-cert: stamp GOLD E19D-6BBD-43CD-FDD9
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
        case BtCommandOwner::Poll:
            takePingAnswer(answer->outcome, settings_, link_);
            break;
        case BtCommandOwner::Audio:
        case BtCommandOwner::Pairing:
            features_.onAnswer(*answer);
            break;
    }
}

// uses-cert: stamp GOLD 850B-1922-AF66-92AA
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
