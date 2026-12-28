// uses-cert: stamp-file GOLD BBF5-7B47-3C91-847B
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD DCB5-8A66-3874-126B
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
      front_(service_, pace_, {board, system_, slides})
{
}

// uses-cert: stamp GOLD 8A15-38CF-A8CE-5FC1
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

// uses-cert: stamp GOLD 90DB-AF53-8688-1E26
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD C4A2-2920-EF07-DB36
const radio::IRdsSource& RadioStack::programme() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD 3593-78EC-902F-95C8
const radio::IFmTimeSource& RadioStack::fmTime() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD 48F8-B819-9629-5644
api::ITunerControl& RadioStack::tuner(TunerCaller caller) noexcept
{
    if (caller == TunerCaller::Background) {
        return front_.ports.background;
    }
    return front_.ports.tuner;
}

// uses-cert: stamp GOLD 2401-0FEF-905C-F778
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.ports.calibration;
}

// uses-cert: stamp GOLD A230-BB6A-8594-2F95
api::IAfFollow& RadioStack::following() noexcept
{
    return front_.ports.follow;
}

// uses-cert: stamp GOLD D604-3D08-8DD7-60AD
RadioScanFront& RadioStack::sweeps() noexcept
{
    return front_.scan;
}

// uses-cert: stamp GOLD FC29-B2DD-FBF1-6A4F
const RadioReaders& RadioStack::readers() const noexcept
{
    return front_.ports.readers;
}

// uses-cert: stamp GOLD 1FF3-4F3D-8BF9-2633
const radio::IScanSource& RadioStack::scans() const noexcept
{
    return pace_.scans.box;
}

// uses-cert: stamp GOLD 6C33-B5CB-9B22-69E5
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

}  // namespace radio_shell
