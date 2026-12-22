// uses-cert: stamp-file GOLD 5A1F-E6E8-4763-455F
/// @file
/// The groups a RadioStack is made of.

#include "radio_shell/radio_parts_board.hpp"

#include "radio_shell/radio_board_constants.hpp"
#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 4969-51B5-CF9C-72D5
RadioLines::RadioLines(const RadioBoardSeams& board,
                       const boot::IClock& uptime)
    : analog(board.gate, uptime),
      window(analog),
      modeReset(board.rstb, board.smode),
      rstb(modeReset, window),
      reopening(board.spi, analog),
      spi(reopening, window)
{
}

// uses-cert: stamp GOLD 7B08-4A62-8254-3FCF
RadioPace::RadioPace(const RadioSystemSeams& system)
    : clock(system.timer),
      delay(system.ticks),
      alive(system.monitor, kRadioTaskId, system.uptime),
      beating(delay, alive)
{
}

// uses-cert: stamp GOLD 00CB-E4C7-0E67-2690
RadioChip::RadioChip(const RadioBoardSeams& board, RadioLines& lines,
                     RadioPace& pace)
    : flash(board.flash),
      images(flash),
      cts(lines.spi, pace.clock, pace.beating, &board.intb),
      transport(lines.spi, cts),
      stc(transport, pace.clock, pace.beating),
      setup(transport),
      loader({transport, lines.rstb, pace.beating, pace.clock, setup},
             images.images(),
             board.crystal.settings)
{
}

// uses-cert: stamp GOLD EEC0-2997-4EF8-2307
RadioFront::RadioFront(radio::RadioService& service, RadioPace& pace,
                       IRadioSignals& signals)
    : mailbox(signals, pace.clock),
      tuner({mailbox, service, lists, pace.clock}),
      calibration(mailbox, pace.clock),
      task({service, mailbox, lists, pace.clock})
{
}

}  // namespace radio_shell
