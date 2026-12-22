// uses-cert: stamp-file GOLD A789-2270-4353-FFC3
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 4F8E-8B5A-F600-4424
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
                 {pace_.scans.box, pace_.clock}}}),
      front_(service_, pace_, system.signals, board.analog)
{
}

// uses-cert: stamp GOLD 8B7B-BF63-5540-36E4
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

// uses-cert: stamp GOLD D8E3-E447-D745-569F
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD 5D42-DEDB-28AD-6C0E
const radio::IRdsSource& RadioStack::programme() const noexcept
{
    return front_.programme.rdsBox;
}

// uses-cert: stamp GOLD 9D9D-A8F5-DCA1-E636
const radio::IFmTimeSource& RadioStack::fmTime() const noexcept
{
    return front_.programme.rdsBox;
}

// uses-cert: stamp GOLD 6335-AE68-0BCA-78FB
api::ITunerControl& RadioStack::tuner() noexcept
{
    return front_.tuner;
}

// uses-cert: stamp GOLD C8AB-21CD-CE93-5F5D
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.calibration;
}

// uses-cert: stamp GOLD 2732-B366-4262-8F45
api::IRadioScan& RadioStack::scan() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD 7414-06E1-EC34-4D59
api::ISpectrum& RadioStack::spectrum() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD BBDD-9AD7-2059-04FA
const radio::IScanSource& RadioStack::scans() const noexcept
{
    return pace_.scans.box;
}

// uses-cert: stamp GOLD F0F9-BFE3-AA7D-2FA7
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

// uses-cert: stamp GOLD 0A45-7749-A483-FD7C
void RadioStack::entry(void* context)
{
    auto* stack = static_cast<RadioStack*>(context);
    stack->front_.task.run(stack->system_.run);
    stack->system_.tasks.suspendCurrent();
}

}  // namespace radio_shell
