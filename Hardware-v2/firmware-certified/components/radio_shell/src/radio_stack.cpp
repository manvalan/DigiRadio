// uses-cert: stamp-file GOLD B438-E354-1867-F26D
/// @file
/// The whole radio over the seams of the board.

#include "radio_shell/radio_stack.hpp"

#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 73EE-B251-BB35-01B4
RadioStack::RadioStack(const RadioBoardSeams& board,
                       const RadioSystemSeams& system,
                       radio::SlideShelf* slides)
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
      front_(service_, pace_, system.signals, {board.analog, slides})
{
}

// uses-cert: stamp GOLD 3BD9-92AD-19B4-80F2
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

// uses-cert: stamp GOLD B88A-628B-5210-C948
const radio::IRadioHealthSource& RadioStack::health() const noexcept
{
    return service_;
}

// uses-cert: stamp GOLD 598F-61E0-67C3-9CE2
const radio::IRdsSource& RadioStack::programme() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD E5E1-B3A2-1C6F-990D
const radio::IFmTimeSource& RadioStack::fmTime() const noexcept
{
    return front_.programme.fm.box;
}

// uses-cert: stamp GOLD DF9E-56C8-BD3A-0541
api::ITunerControl& RadioStack::tuner() noexcept
{
    return front_.tuner;
}

// uses-cert: stamp GOLD 5755-59BA-2E7D-E71B
api::IRadioCalibration& RadioStack::calibration() noexcept
{
    return front_.calibration;
}

// uses-cert: stamp GOLD 0147-84A1-24D6-18E3
api::IRadioScan& RadioStack::scan() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD 0FFF-F3C7-060C-7746
api::ISpectrum& RadioStack::spectrum() noexcept
{
    return front_.scan.ports;
}

// uses-cert: stamp GOLD A18D-48EB-6078-4552
const radio::IScanSource& RadioStack::scans() const noexcept
{
    return pace_.scans.box;
}

// uses-cert: stamp GOLD EC96-C83E-8995-B1AE
RadioTask& RadioStack::task() noexcept
{
    return front_.task;
}

// uses-cert: stamp GOLD 9575-C2A2-7A01-C2AC
void RadioStack::entry(void* context)
{
    auto* stack = static_cast<RadioStack*>(context);
    stack->front_.task.run(stack->system_.run);
    stack->system_.tasks.suspendCurrent();
}

}  // namespace radio_shell
