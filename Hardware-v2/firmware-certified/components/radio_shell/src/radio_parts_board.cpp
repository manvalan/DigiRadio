// uses-cert: stamp-file GOLD EDF5-6586-DBB2-D77A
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

// uses-cert: stamp GOLD 3F4C-E9CA-AED4-A03B
RadioSlides::RadioSlides(radio::SlideShelf* outer,
                         const core::IMonotonicClock& clock)
    : shelf(outer != nullptr ? *outer : none),
      presenter(shelf, time, clock),
      collector(shelf, presenter, counters)
{
}

// uses-cert: stamp GOLD 1F85-48A9-8CCA-6605
RadioLabel::RadioLabel(radio::SlideIntake& slides)
    : data(box, slides), job(buffer, data)
{
}

// uses-cert: stamp GOLD 9409-053F-CCB2-0DFC
RadioRds::RadioRds() : job(box) {}

// uses-cert: stamp GOLD 762D-429F-1A71-F004
RadioProgramme::RadioProgramme(radio::SlideShelf* shelf,
                               const core::IMonotonicClock& clock)
    : slides(shelf, clock),
      dab(slides.collector),
      activities({dab.job, fm.job, slides.presenter}, clock)
{
}

// uses-cert: stamp GOLD 43DD-465C-2DDF-0BEF
RadioScanFront::RadioScanFront(RadioMailbox& mailbox, RadioPace& pace)
    : call({mailbox, pace.scans.box, pace.clock, pace.delay}), ports(call)
{
}

// uses-cert: stamp GOLD 0E9C-74BF-0E88-D24E
RadioFront::RadioFront(radio::RadioService& service, RadioPace& pace,
                       IRadioSignals& signals,
                       const FrontSeams& seams)
    : mailbox(signals, pace.clock),
      programme(seams.slides, pace.clock),
      scan(mailbox, pace),
      tuner({mailbox, service, lists, pace.clock, programme.dab.box,
             programme.fm.box, scan.call}),
      calibration(mailbox, pace.clock, seams.analog),
      task({service, mailbox, lists, pace.clock, programme.activities,
            programme.fm.box})
{
}

}  // namespace radio_shell
