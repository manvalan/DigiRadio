// uses-cert: stamp-file GOLD F895-F9EE-0452-2925
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 5824-329B-9968-A24A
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
      service_({chip_.loader, chip_.transport, chip_.stc, chip_.flash,
                lines_.window, pace_.alive,
                {{crystal_, board.records.crystal.store, pace_.beating},
                 {pace_.scans.box, pace_.clock}}}),
      front_(service_, pace_, {board, system_, slides})
{
}

// uses-cert: stamp GOLD 1927-9F25-CFF4-45BE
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

// uses-cert: stamp GOLD 39DB-F6D6-1EFD-02E9
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD 705E-D87D-E35E-FE94
const radio::IRdsSource& RadioStack::programme() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD A9EB-9FB4-836A-AF46
const radio::IFmTimeSource& RadioStack::fmTime() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD CF78-DDD6-E933-110C
api::ITunerControl& RadioStack::tuner() noexcept
{
    return front_.ports.tuner;
}

// uses-cert: stamp GOLD DF8E-4358-09BE-6EA6
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.ports.calibration;
}

// uses-cert: stamp GOLD D08F-773A-9614-3660
api::IAfFollow& RadioStack::following() noexcept
{
    return front_.ports.follow;
}

// uses-cert: stamp GOLD D7AC-835E-08B1-F30C
radio_api::RadioScanAdapter& RadioStack::sweeps() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD 3F40-4646-4285-A760
const RadioReaders& RadioStack::readers() const noexcept
{
    return front_.ports.readers;
}

// uses-cert: stamp GOLD 4243-01C6-4B9B-7F06
const radio::IScanSource& RadioStack::scans() const noexcept
{
    return pace_.scans.box;
}

// uses-cert: stamp GOLD 9410-5F83-1E53-3DB9
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

}  // namespace radio_shell
