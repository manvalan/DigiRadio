// uses-cert: stamp-file GOLD 3764-5895-113A-A597
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 45B6-E8B0-83C0-D2B7
RadioStack::RadioStack(const RadioBoardSeams& board,
                       const RadioSystemSeams& system,
                       radio::SlideShelf* slides)
    : system_(system),
      lines_(board),
      pace_(system),
      crystal_(radio::CrystalResolver(board.records.crystal.store,
                                      board.records.crystal.legacy)
                   .resolve()),
      chip_(board, lines_, pace_, crystal_),
      service_({chip_.loader, chip_.transport, chip_.stc, chip_.images,
                lines_.window, pace_.alive,
                {{crystal_, board.records.crystal.store, pace_.beating,
                  radio::CrystalResolver(board.records.crystal.store,
                                         board.records.crystal.legacy)
                      .fallback()},
                 {pace_.scans.box, pace_.clock, pace_.scans.crystal}}}),
      front_(service_, pace_, {board, system_, slides, crystal_})
{
}

// uses-cert: stamp GOLD 3952-71C6-A4B6-0D1B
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

// uses-cert: stamp GOLD F097-98B4-D9FC-7CE2
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD D8BA-0F14-2022-4668
const radio::IRdsSource& RadioStack::programme() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD 4E6E-C521-3AFE-A813
const radio::IFmTimeSource& RadioStack::fmTime() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD 56A8-3A14-E075-3ED7
api::ITunerControl& RadioStack::tuner(TunerCaller caller) noexcept
{
    if (caller == TunerCaller::Background) {
        return front_.ports.background;
    }
    return front_.ports.tuner;
}

// uses-cert: stamp GOLD FE85-CAF1-99EA-F0F5
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.ports.calibration;
}

// uses-cert: stamp GOLD 2BC5-4AE9-095A-13AB
api::IAfFollow& RadioStack::following() noexcept
{
    return front_.ports.follow;
}

// uses-cert: stamp GOLD EB6C-7AC8-E508-84EB
RadioScanFront& RadioStack::sweeps() noexcept
{
    return front_.scan;
}

// uses-cert: stamp GOLD 1AD4-89B0-7FCE-F432
const RadioReaders& RadioStack::readers() const noexcept
{
    return front_.ports.readers;
}

// uses-cert: stamp GOLD C12E-DCD1-ACE8-9070
const radio::IScanSource& RadioStack::scans() const noexcept
{
    return pace_.scans.box;
}

// uses-cert: stamp GOLD 17DF-3B83-FDF8-10FB
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

}  // namespace radio_shell
