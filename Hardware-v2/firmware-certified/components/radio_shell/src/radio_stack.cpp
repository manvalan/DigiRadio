// uses-cert: stamp-file GOLD DB8A-FD8C-2CA1-7A38
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD BB74-5F64-44FA-4BD7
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

// uses-cert: stamp GOLD C1D8-03E1-092B-1D1C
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

// uses-cert: stamp GOLD 4F01-5099-65AF-7F18
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD CEAF-402E-86C0-4D68
api::ITunerControl& RadioStack::tuner() noexcept
{
    return front_.tuner;
}

// uses-cert: stamp GOLD 31F7-72CE-8B03-042F
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.calibration;
}

// uses-cert: stamp GOLD BAA8-8F0B-193E-DBD8
api::IRadioScan& RadioStack::scan() noexcept
{
    return front_.scanPorts;
}

// uses-cert: stamp GOLD C838-C867-C396-2D7C
api::ISpectrum& RadioStack::spectrum() noexcept
{
    return front_.scanPorts;
}

// uses-cert: stamp GOLD 9BDA-436C-13BE-C056
const radio::IScanSource& RadioStack::scans() const noexcept
{
    return pace_.scans.box;
}

// uses-cert: stamp GOLD E18F-6037-0511-E881
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

// uses-cert: stamp GOLD E27F-92A2-32B4-4010
void RadioStack::entry(void* context)
{
    auto* stack = static_cast<RadioStack*>(context);
    stack->front_.task.run(stack->system_.run);
    stack->system_.tasks.suspendCurrent();
}

}  // namespace radio_shell
