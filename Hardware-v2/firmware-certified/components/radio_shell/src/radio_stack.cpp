// uses-cert: stamp-file GOLD ECB0-A2C5-7984-8F2E
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 6D33-07D7-1665-3291
RadioStack::RadioStack(const RadioBoardSeams& board,
                       const RadioSystemSeams& system)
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
      front_(service_, pace_, system_, board)
{
}

// uses-cert: stamp GOLD 01EC-6CD1-37FE-3815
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

// uses-cert: stamp GOLD 8380-33DA-8DB8-88DB
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD 052F-C05A-0FEC-9FA6
const radio::IRdsSource& RadioStack::programme() const noexcept
{
    return front_.programme.rdsBox;
}

// uses-cert: stamp GOLD C830-CC60-2298-693A
const radio::IFmTimeSource& RadioStack::fmTime() const noexcept
{
    return front_.programme.rdsBox;
}

// uses-cert: stamp GOLD 9C8C-1AC0-BDA6-1966
api::ITunerControl& RadioStack::tuner() noexcept
{
    return front_.ports.tuner;
}

// uses-cert: stamp GOLD AED1-C5D9-44F6-D2A0
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.ports.calibration;
}

// uses-cert: stamp GOLD 0595-A911-34BB-F499
api::IRadioScan& RadioStack::scan() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD 649E-064F-9F36-A9A0
api::ISpectrum& RadioStack::spectrum() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD 2759-9139-DDDE-906B
const radio::IScanSource& RadioStack::scans() const noexcept
{
    return pace_.scans.box;
}

// uses-cert: stamp GOLD 98E1-0080-0115-4E7D
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

}  // namespace radio_shell
