// uses-cert: stamp-file GOLD D292-FAF6-D7F0-B887
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 1B92-6C55-C11A-8A87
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
                {crystal_, board.crystal.store, pace_.beating}}),
      front_(service_, pace_, system.signals, board.analog)
{
}

// uses-cert: stamp GOLD BBEA-6ABE-7F79-0349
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

// uses-cert: stamp GOLD E902-7EA0-CB87-157B
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD 0ACA-0096-F562-F13E
const radio::IRdsSource& RadioStack::programme() const noexcept
{
    return front_.programme.rdsBox;
}

// uses-cert: stamp GOLD 20AA-9BA2-5E9F-FAD9
const radio::IFmTimeSource& RadioStack::fmTime() const noexcept
{
    return front_.programme.rdsBox;
}

// uses-cert: stamp GOLD 2BC0-2CD9-C2BD-C4A3
api::ITunerControl& RadioStack::tuner() noexcept
{
    return front_.tuner;
}

// uses-cert: stamp GOLD 6412-775D-73C1-1786
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.calibration;
}

// uses-cert: stamp GOLD 2B60-F3EA-AEBA-BB2C
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

// uses-cert: stamp GOLD 95AF-ED5F-6A9D-AA6B
void RadioStack::entry(void* context)
{
    auto* stack = static_cast<RadioStack*>(context);
    stack->front_.task.run(stack->system_.run);
    stack->system_.tasks.suspendCurrent();
}

}  // namespace radio_shell
