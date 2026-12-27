// uses-cert: stamp-file GOLD 79EF-AE81-EC8D-7757
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 1D1C-5C2C-50BB-00B3
RadioStack::RadioStack(const RadioBoardSeams& board,
                       const RadioSystemSeams& system,
                       radio::SlideShelf* slides,
                       radio::IPropertyWrites* writes)
    : system_(system),
      lines_(board),
      pace_(system),
      crystal_(radio::CrystalResolver(board.records.crystal.store,
                                      board.records.crystal.legacy)
                   .resolve()),
      chip_(board, lines_, pace_, crystal_),
      service_({chip_.loader, chip_.transport, chip_.stc, chip_.images,
                lines_.window, pace_.alive,
                {{crystal_, board.records.crystal.store, pace_.beating},
                 {pace_.scans.box, pace_.clock},
                 writes}}),
      front_(service_, pace_, {board, system_, slides})
{
    chip_.setup.addAfterPlan(writes);
}

// uses-cert: stamp GOLD EE2A-CD5D-6F22-9430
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

// uses-cert: stamp GOLD 7AAE-4CC1-EE0E-5D65
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD 0165-30D9-259A-73F2
const radio::IRdsSource& RadioStack::programme() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD F743-EB01-BE84-BED0
const radio::IFmTimeSource& RadioStack::fmTime() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD 3C7E-C0AD-4FF6-8472
api::ITunerControl& RadioStack::tuner(TunerCaller caller) noexcept
{
    if (caller == TunerCaller::Background) {
        return front_.ports.background;
    }
    return front_.ports.tuner;
}

// uses-cert: stamp GOLD E750-996C-BF69-030D
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.ports.calibration;
}

// uses-cert: stamp GOLD 23F3-97DE-304C-CE26
api::IAfFollow& RadioStack::following() noexcept
{
    return front_.ports.follow;
}

// uses-cert: stamp GOLD 012B-415D-8B5B-7210
radio_api::RadioScanAdapter& RadioStack::sweeps() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD 4EEF-9DDC-7FC0-2E7A
const RadioReaders& RadioStack::readers() const noexcept
{
    return front_.ports.readers;
}

// uses-cert: stamp GOLD 5D6D-E5A2-7C3E-E289
const radio::IScanSource& RadioStack::scans() const noexcept
{
    return pace_.scans.box;
}

// uses-cert: stamp GOLD 8133-1821-246A-1E45
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

}  // namespace radio_shell
