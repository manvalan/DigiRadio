// uses-cert: stamp-file GOLD F7A7-1CE5-722E-B262
/// @file
/// One step of the access point: observe, decide, act.

#include "setup_ap/access_point_controller.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD A059-BDB5-1F75-81DA
AccessPointController::AccessPointController(
    const ControllerParts& parts) noexcept
    : sources_(parts.sources),
      accessPoint_(parts.accessPoint),
      config_(parts.config),
      state_(parts.state),
      policy_(parts.timing)
{
}

// uses-cert: stamp GOLD BCD5-FEDC-5008-6206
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

// uses-cert: stamp GOLD 3A2C-4F31-5717-E3F7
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

// uses-cert: stamp GOLD 7C26-09BD-82A1-77FC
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

// uses-cert: stamp GOLD 4E40-31BA-69CD-C224
void AccessPointController::close()
{
    // A refused stop leaves it On: the policy asks to close again.
    if (accessPoint_.stop()) {
        state_.publish(ApState::Off, ApFault::None);
    }
}

// uses-cert: stamp GOLD E796-A8C3-DAA2-70E8
void AccessPointController::fail(ApFault fault, core::Instant<core::ms> now)
{
    state_.publish(ApState::Failed, fault);
    policy_.onFailure(now);
}

}  // namespace setup_ap
