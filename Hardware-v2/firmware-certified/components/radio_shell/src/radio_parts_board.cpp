// uses-cert: stamp-file GOLD A063-AFFE-CCD3-8F7C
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

// uses-cert: stamp GOLD 9749-C7B4-E422-009F
RadioPace::RadioPace(const RadioSystemSeams& system)
    : clock(system.timer),
      delay(system.ticks),
      alive(system.monitor, kRadioTaskId, system.uptime),
      beating(delay, alive),
      scans{radio::ScanBox{clock}}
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

// uses-cert: stamp GOLD 31E7-248D-ED2A-FAB8
RadioProgramme::RadioProgramme(const core::IMonotonicClock& clock)
    : data(box), job(buffer, data), rdsJob(rdsBox),
      activities({job, rdsJob}, clock)
{
}

// uses-cert: stamp GOLD 43DD-465C-2DDF-0BEF
RadioScanFront::RadioScanFront(RadioMailbox& mailbox, RadioPace& pace)
    : call({mailbox, pace.scans.box, pace.clock, pace.delay}), ports(call)
{
}

// uses-cert: stamp GOLD 6A13-6F2D-BC84-7FCD
RadioFront::RadioFront(radio::RadioService& service, RadioPace& pace,
                       IRadioSignals& signals,
                       const radio::IAnalogState& analog)
    : mailbox(signals, pace.clock),
      programme(pace.clock),
      scan(mailbox, pace),
      tuner({mailbox, service, lists, pace.clock, programme.box,
             programme.rdsBox, scan.call}),
      calibration(mailbox, pace.clock, analog),
      task({service, mailbox, lists, pace.clock, programme.activities,
            programme.rdsBox})
{
}

}  // namespace radio_shell
