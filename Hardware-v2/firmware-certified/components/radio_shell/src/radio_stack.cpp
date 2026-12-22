// uses-cert: stamp-file GOLD 8B57-5C3E-BE73-9F70
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 0057-1F47-3928-10EE
RadioStack::RadioStack(const RadioBoardSeams& board,
                       const RadioSystemSeams& system)
    : system_(system),
      lines_(board, system.uptime),
      pace_(system),
      chip_(board, lines_, pace_),
      service_({chip_.loader, chip_.transport, chip_.stc, chip_.flash,
                lines_.window, pace_.alive,
                {board.crystal.settings, board.crystal.store, pace_.beating}}),
      front_(service_, pace_, system.signals)
{
}

// uses-cert: stamp GOLD BE05-2B3D-8BBE-7F1F
std::expected<void, boot::BootError> RadioStack::start()
{
    const auto registered =
        system_.monitor.registerTask(kRadioTaskId, system_.uptime.nowMs());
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

// uses-cert: stamp GOLD B2AD-C665-FAC4-D253
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD 721C-F5B8-F006-70F7
api::ITunerControl& RadioStack::tuner() noexcept
{
    return front_.tuner;
}

// uses-cert: stamp GOLD 8B6D-31EA-3AA3-9B4E
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

// uses-cert: stamp GOLD 66D0-A5B7-8851-81AD
void RadioStack::entry(void* context)
{
    auto* stack = static_cast<RadioStack*>(context);
    stack->front_.task.run(stack->system_.run);
    stack->system_.tasks.suspendCurrent();
}

}  // namespace radio_shell
