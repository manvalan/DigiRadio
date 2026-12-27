// uses-cert: stamp-file GOLD 803F-5161-0981-3065
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

namespace {

/// The factory source alone, or the trial wrap over it.
// uses-cert: stamp GOLD 5EC1-36F5-11D1-B263
radio::BootSource sourceOf(radio::IPowerUpWrap* wrap,
                           const radio::IPowerUpSource& factory)
{
    if (wrap == nullptr) {
        return radio::BootSource{factory};
    }
    return wrap->wrap(factory);
}

}  // namespace

// uses-cert: stamp GOLD 4A99-C2F7-CC13-1004
RadioStack::RadioStack(const RadioBoardSeams& board,
                       const RadioSystemSeams& system,
                       radio::SlideShelf* slides,
                       const RadioTrialPorts& trial)
    : system_(system),
      lines_(board),
      pace_(system),
      crystal_(radio::CrystalResolver(board.records.crystal.store,
                                      board.records.crystal.legacy)
                   .resolve()),
      chip_(board, lines_, pace_, sourceOf(trial.powerUp, crystal_)),
      service_({chip_.loader, chip_.transport, chip_.stc, chip_.images,
                lines_.window, pace_.alive,
                {{crystal_, board.records.crystal.store, pace_.beating},
                 {pace_.scans.box, pace_.clock},
                 trial.writes},
                trial.injection}),
      front_(service_, pace_, {board, system_, slides})
{
    chip_.setup.addAfterPlan(trial.writes);
}

// uses-cert: stamp GOLD 3EB6-211C-283D-DCE3
std::expected<void, boot::BootError> RadioStack::start()
{
    const auto registered =
        system_.monitor.registerTask(kRadioTaskId, system_.uptime.now());
    if (!registered) {
        return std::unexpected(boot::BootError::TaskStartFailed);
    }
    // Entry of the radio task: runs the loop, then parks.
    const auto entry = [](void* context) {
        auto* stack = static_cast<RadioStack*>(context);
        stack->front_.task.run(stack->system_.tasking.run);
        stack->system_.tasking.tasks.suspendCurrent();
    };
    const auto created = system_.tasking.tasks.createTask(
        {entry, this, kRadioTaskName, kRadioTaskStackBytes,
         kRadioTaskPriority});
    if (!created) {
        return std::unexpected(boot::BootError::TaskStartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 99CF-8DD5-D2BD-993D
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD 9A5D-FB86-FD91-CD45
const radio::IRdsSource& RadioStack::programme() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD 1525-B41D-FA01-FEB9
const radio::IFmTimeSource& RadioStack::fmTime() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD 4C54-01DB-3CB6-1458
api::ITunerControl& RadioStack::tuner(TunerCaller caller) noexcept
{
    if (caller == TunerCaller::Background) {
        return front_.ports.background;
    }
    return front_.ports.tuner;
}

// uses-cert: stamp GOLD 9E02-87A7-815C-1294
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.ports.calibration;
}

// uses-cert: stamp GOLD FA42-D70F-14B0-53E3
api::IAfFollow& RadioStack::following() noexcept
{
    return front_.ports.follow;
}

// uses-cert: stamp GOLD 09BB-7349-542A-71BE
radio_api::RadioScanAdapter& RadioStack::sweeps() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD D8B8-BAF5-E17D-EAFF
const RadioReaders& RadioStack::readers() const noexcept
{
    return front_.ports.readers;
}

// uses-cert: stamp GOLD F803-1895-3B54-BDCE
const radio::IScanSource& RadioStack::scans() const noexcept
{
    return pace_.scans.box;
}

// uses-cert: stamp GOLD 3EA2-1829-F50F-632E
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

}  // namespace radio_shell
