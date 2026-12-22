// uses-cert: stamp-file GOLD 1ACB-4B45-5B5E-1B76
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 11DF-E24D-F811-0F41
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

// uses-cert: stamp GOLD 04EA-F4D6-9CBE-B3FB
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

// uses-cert: stamp GOLD 3F7D-E8CB-8FDA-B6AD
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD DD45-1EF2-C0DB-CF82
const radio::IRdsSource& RadioStack::programme() const noexcept
{
    return front_.programme.rdsBox;
}

// uses-cert: stamp GOLD 4AB0-81C5-0190-70B6
const radio::IFmTimeSource& RadioStack::fmTime() const noexcept
{
    return front_.programme.rdsBox;
}

// uses-cert: stamp GOLD 8A56-445C-7B3E-CA38
api::ITunerControl& RadioStack::tuner() noexcept
{
    return front_.ports.tuner;
}

// uses-cert: stamp GOLD 50DA-BEF0-76F1-85E6
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.ports.calibration;
}

// uses-cert: stamp GOLD 3A02-A412-84A8-06AA
api::IAfFollow& RadioStack::following() noexcept
{
    return front_.ports.follow;
}

// uses-cert: stamp GOLD 0BF6-6017-0DDC-2523
api::IRadioScan& RadioStack::scan() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD 41DC-5823-28CC-B032
api::ISpectrum& RadioStack::spectrum() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD BA37-99CD-FB81-B86A
const radio::IScanSource& RadioStack::scans() const noexcept
{
    return pace_.scans.box;
}

// uses-cert: stamp GOLD 08D8-F012-22B6-E97E
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

}  // namespace radio_shell
