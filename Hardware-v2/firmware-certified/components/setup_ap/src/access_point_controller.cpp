// uses-cert: stamp-file GOLD F16E-AD7C-975A-3220
/// @file
/// One step of the access point: observe, decide, act.

#include "setup_ap/access_point_controller.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD A5B9-9910-0A92-5527
AccessPointController::AccessPointController(
    const ControllerParts& parts) noexcept
    : sources_(parts.sources),
      accessPoint_(parts.accessPoint),
      config_(parts.config),
      state_(parts.state),
      policy_(parts.timing)
{
}

// uses-cert: stamp GOLD E47C-6B3F-84DC-6B21
void AccessPointController::tick(core::Instant<core::ms> now)
{
    const ApCommand command =
        policy_.decide(observe(), state_.state(), now);
    if (command == ApCommand::Open) {
        open(now);
    } else if (command == ApCommand::Close) {
        close();
    }
}

// uses-cert: stamp GOLD 9F17-929F-0B44-61F2
NetworkObservation AccessPointController::observe() const
{
    const core::LinkState link = sources_.station.isConnected()
                                     ? core::LinkState::Up
                                     : core::LinkState::Down;
    const UpdateActivity update = sources_.update.inProgress()
                                      ? UpdateActivity::Running
                                      : UpdateActivity::Idle;
    return {link, sources_.presence.get(), update};
}

// uses-cert: stamp GOLD F5E1-DC67-1661-0EA6
void AccessPointController::open(core::Instant<core::ms> now)
{
    const auto config = config_.config();
    if (!config) {
        fail(config.error() == ApError::NoSecret ? ApFault::NoSecret
                                                 : ApFault::Radio,
             now);
    } else if (!accessPoint_.start(*config)) {
        fail(ApFault::Radio, now);
    } else {
        state_.publish(ApState::On, ApFault::None);
    }
}

// uses-cert: stamp GOLD 806C-016B-14C3-DCB4
void AccessPointController::close()
{
    // A refused stop leaves it On: the policy asks to close again.
    if (accessPoint_.stop()) {
        state_.publish(ApState::Off, ApFault::None);
    }
}

// uses-cert: stamp GOLD EFAB-3451-A06F-A08A
void AccessPointController::fail(ApFault fault, core::Instant<core::ms> now)
{
    state_.publish(ApState::Failed, fault);
    policy_.onFailure(now);
}

}  // namespace setup_ap
