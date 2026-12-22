// uses-cert: stamp-file GOLD 5AF4-5872-4EF7-567E
/// @file
/// The groups a RadioStack is made of.

#include "radio_shell/radio_parts_board.hpp"

#include "radio_shell/radio_board_constants.hpp"
#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 6EA0-63E5-91D6-2A9B
RadioLines::RadioLines(const RadioBoardSeams& board)
    : window(board.analog),
      modeReset(board.rstb, board.smode),
      rstb(modeReset, window),
      reopening(board.spi, board.analog),
      spi(reopening, window)
{
}

// uses-cert: stamp GOLD BE17-D922-C1A7-1F6F
RadioPace::RadioPace(const RadioSystemSeams& system)
    : clock(system.timer),
      delay(system.ticks),
      alive(system.monitor, kRadioTaskId, system.uptime),
      beating(delay, alive)
{
}

// uses-cert: stamp GOLD 3A77-2FEF-B4D8-3340
RadioChip::RadioChip(const RadioBoardSeams& board, RadioLines& lines,
                     RadioPace& pace, const radio::CrystalSettings& crystal)
    : flash(board.flash),
      images(flash),
      cts(lines.spi, pace.clock, pace.beating, &board.intb),
      transport(lines.spi, cts),
      stc(transport, pace.clock, pace.beating),
      setup(transport),
      loader({transport, lines.rstb, pace.beating, pace.clock, setup},
             images.images(),
             crystal)
{
}

// uses-cert: stamp GOLD D98F-1D74-C3E7-A38A
RadioFront::RadioFront(radio::RadioService& service, RadioPace& pace,
                       IRadioSignals& signals,
                       const radio::IAnalogState& analog)
    : mailbox(signals, pace.clock),
      tuner({mailbox, service, lists, pace.clock}),
      calibration(mailbox, pace.clock, analog),
      activities({data}, pace.clock),
      task({service, mailbox, lists, pace.clock, activities})
{
}

}  // namespace radio_shell
