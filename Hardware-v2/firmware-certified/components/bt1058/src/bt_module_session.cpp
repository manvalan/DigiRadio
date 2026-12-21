// uses-cert: stamp-file GOLD 437F-5AD2-C97E-3865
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
// uses-cert: stamp GOLD 207D-66BF-B264-30CE
std::optional<BtOutgoing> otherLine(std::optional<BtAtCommand> pending,
                                    const BtLinkWatch& link,
                                    ReconcileAction action,
                                    std::uint32_t nowMs)
{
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

// uses-cert: stamp GOLD 5867-F068-1AA4-E097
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

// uses-cert: stamp GOLD 4CD3-94AA-B38C-286C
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
}

// uses-cert: stamp GOLD C490-46C4-D863-AB04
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
    return otherLine(features_.pendingPairing(), link_, settings_.action(),
                     nowMs);
}

// uses-cert: stamp GOLD 2ED1-F762-8D9A-9356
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
        case BtCommandOwner::Audio:
            break;
    }
}

// uses-cert: stamp GOLD 24DF-3EC3-8F13-2C53
ModuleSignal BtModuleSession::moduleSignal() const noexcept
{
    return link_.signal();
}

// uses-cert: stamp GOLD 50BD-0B39-4579-0140
void BtModuleSession::consumeSignal() noexcept { link_.consumeHeard(); }

// uses-cert: stamp GOLD C045-DAAC-0F56-2B43
void BtModuleSession::openPairing(std::uint32_t nowMs) noexcept
{
    features_.openPairing(nowMs);
}

// uses-cert: stamp GOLD 5035-C4CB-A0A0-0250
void BtModuleSession::closePairing() noexcept { features_.closePairing(); }

// uses-cert: stamp GOLD F2C6-BB27-465C-2529
const BtLinkFeatures& BtModuleSession::features() const noexcept
{
    return features_;
}

// uses-cert: stamp GOLD F7AE-67F1-AC5F-894E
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

// uses-cert: stamp GOLD 6A0A-CA3B-4AD3-11D2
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
        case BtCommandOwner::Pairing:
            features_.onAnswer(*answer);
            break;
    }
}

// uses-cert: stamp GOLD 0F05-4BCF-5E3E-AD81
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
