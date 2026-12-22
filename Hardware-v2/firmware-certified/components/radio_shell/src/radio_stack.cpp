// uses-cert: stamp-file GOLD 367D-C0E6-978C-F2AD
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 7BFD-B6B2-A90F-FE25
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

// uses-cert: stamp GOLD 22DA-AEF7-3226-67ED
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

// uses-cert: stamp GOLD 9A78-50AA-3234-2246
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD 6545-08D9-1BCA-5B0F
const radio::IRdsSource& RadioStack::programme() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD 5003-BADA-FB2A-4572
const radio::IFmTimeSource& RadioStack::fmTime() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD BF16-3167-4FDC-19FA
api::ITunerControl& RadioStack::tuner() noexcept
{
    return front_.ports.tuner;
}

// uses-cert: stamp GOLD BB41-674C-AA2E-BCCC
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.ports.calibration;
}

// uses-cert: stamp GOLD 8F04-64CD-BD1E-F282
api::IAfFollow& RadioStack::following() noexcept
{
    return front_.ports.follow;
}

// uses-cert: stamp GOLD BE83-515B-C2D4-487B
api::IRadioScan& RadioStack::scan() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD DE0B-F1F6-21A2-2659
api::ISpectrum& RadioStack::spectrum() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD B56C-9869-7112-6C13
const radio::IScanSource& RadioStack::scans() const noexcept
{
    return pace_.scans.box;
}

// uses-cert: stamp GOLD 5DC3-DCB5-0487-7FB2
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

}  // namespace radio_shell
