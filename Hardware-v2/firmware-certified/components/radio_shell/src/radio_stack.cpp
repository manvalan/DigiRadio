// uses-cert: stamp-file GOLD 721A-B948-F3F7-A7C8
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD D004-69F4-A161-5C3D
RadioStack::RadioStack(const RadioBoardSeams& board,
                       const RadioSystemSeams& system)
    : system_(system),
      lines_(board),
      pace_(system),
      crystal_(radio::CrystalResolver(board.crystal.store,
                                      board.crystal.legacy)
                   .resolve()),
      chip_(board, lines_, pace_, crystal_),
      service_({chip_.loader, chip_.transport, chip_.stc, chip_.flash,
                lines_.window, pace_.alive,
                {{crystal_, board.crystal.store, pace_.beating},
                 {pace_.scans.box, pace_.clock,
                  pace_.scans.identity}}}),
      front_(service_, pace_, system.signals, board.analog)
{
}

// uses-cert: stamp GOLD 88FA-9C33-D938-EC19
std::expected<void, boot::BootError> RadioStack::start()
{
    const auto registered =
        system_.monitor.registerTask(kRadioTaskId, system_.uptime.now());
    if (!registered) {
        return std::unexpected(boot::BootError::TaskStartFailed);
    }
    const auto created = system_.tasks.createTask(
        {&RadioStack::entry, this, kRadioTaskName, kRadioTaskStackBytes,
         kRadioTaskPriority});
    if (!created) {
        return std::unexpected(boot::BootError::TaskStartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 6E6A-097C-78DA-7F3E
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD 4EA2-57BD-7702-7C4B
api::ITunerControl& RadioStack::tuner() noexcept
{
    return front_.tuner;
}

// uses-cert: stamp GOLD 09B9-2633-276F-6FAE
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.calibration;
}

// uses-cert: stamp GOLD 7A79-9C88-FDA4-F045
api::IRadioScan& RadioStack::scan() noexcept
{
    return front_.scanPorts;
}

// uses-cert: stamp GOLD 8D5D-C1EB-8F19-6A0E
api::ISpectrum& RadioStack::spectrum() noexcept
{
    return front_.scanPorts;
}

// uses-cert: stamp GOLD C0BB-E84E-8687-C39A
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

// uses-cert: stamp GOLD 4E7A-72ED-142B-71EA
void RadioStack::entry(void* context)
{
    auto* stack = static_cast<RadioStack*>(context);
    stack->front_.task.run(stack->system_.run);
    stack->system_.tasks.suspendCurrent();
}

}  // namespace radio_shell
