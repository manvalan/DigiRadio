// uses-cert: stamp-file GOLD DC73-DB36-E42E-8D92
/// @file
/// The groups a RadioStack is made of.

#include "radio_shell/radio_parts_board.hpp"

#include "radio_shell/radio_board_constants.hpp"
#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {
namespace {

/// What both tuner ports are over. The members of the front before its
/// ports must be built.
// uses-cert: stamp GOLD 0956-F64B-9A34-DC34
radio_api::TunerAdapterPorts adapterPortsOf(RadioFront& front,
                                            radio::RadioService& service,
                                            RadioPace& pace)
{
    return {front.mailbox,           service,
            front.lists,             pace.clock,
            front.programme.dab.box, front.programme.fm.box,
            front.scan.call};
}

/// The ports that only read what the radio left. The programme of the
/// front must be built.
// uses-cert: stamp GOLD 4778-E92B-4991-673C
RadioReaders readersOf(const RadioFront& front,
                       const radio::RadioService& service,
                       const RadioPace& pace, const FrontSeams& seams)
{
    return {radio_api::SignalMeterAdapter{service, seams.board.analog,
                                          pace.tunes},
            radio_api::SlideStoreAdapter{front.programme.slides.shelf}};
}

}  // namespace

// uses-cert: stamp GOLD 44DE-68FD-9E94-86CF
RadioLines::RadioLines(const RadioBoardSeams& board)
    : window(board.analog),
      modeReset(board.rstb, board.smode),
      rstb(modeReset, window),
      spi(board.spi, window)
{
}

// uses-cert: stamp GOLD 0F25-7113-3F08-6917
RadioPace::RadioPace(const RadioSystemSeams& system)
    : clock(system.timer),
      delay(system.ticks),
      alive(system.monitor, kRadioTaskId, system.uptime),
      beating(delay, alive),
      scans{radio::ScanBox{clock}},
      tunes(clock)
{
}

// uses-cert: stamp GOLD 126B-63AE-CCFD-4007
RadioChip::RadioChip(const RadioBoardSeams& board, RadioLines& lines,
                     RadioPace& pace, const radio::CrystalSettings& crystal)
    : flash(board.images.flash),
      images({flash, board.images.u3}, kImagePriority),
      cts(lines.spi, pace.clock, pace.beating, &board.intb),
      transport(lines.spi, cts),
      stc(transport, pace.clock, pace.beating),
      setup(transport, board.records.varactor),
      loader({transport, lines.rstb, pace.beating, pace.clock, setup},
             images.images(),
             crystal)
{
}

// uses-cert: stamp GOLD 285A-8DB7-B985-D667
RadioFollowing::RadioFollowing(radio::IAfSettingsStore& store,
                               const radio::IRadioUse& use, RadioPace& pace)
    : box(store),
      fm(station, box),
      dab(station, box),
      controller({fm, dab, box, use, pace.beating, pace.clock})
{
}

// uses-cert: stamp GOLD 54E4-F546-7F9F-E10D
RadioSlides::RadioSlides(radio::SlideShelf* outer,
                         const core::IMonotonicClock& clock)
    : shelf(outer != nullptr ? *outer : none),
      presenter(shelf, time, clock),
      collector(shelf, presenter, counters)
{
}

// uses-cert: stamp GOLD A6FF-E1CD-9974-42BE
RadioLabel::RadioLabel(radio::SlideIntake& slides)
    : data(box, slides), job(buffer, data)
{
}

// uses-cert: stamp GOLD B90D-EA79-508E-E7A6
RadioRds::RadioRds() : job(box) {}

// uses-cert: stamp GOLD DD10-AE22-A3FD-2BE0
RadioProgramme::RadioProgramme(radio::SlideShelf* shelf,
                               const core::IMonotonicClock& clock,
                               radio::IFollowingWork& follow)
    : slides(shelf, clock),
      dab(slides.collector),
      activities({dab.job, fm.job, follow, slides.presenter}, clock)
{
}

// uses-cert: stamp GOLD 29D3-D358-70DE-D09F
RadioScanFront::RadioScanFront(RadioMailbox& mailbox, RadioPace& pace,
                               const RadioBoardSeams& board,
                               const radio::CrystalSettings& crystal)
    : call({mailbox, pace.scans.box, pace.clock, pace.delay}),
      ports(call, board.analog),
      curve({call, board.analog, board.records.dabLine}),
      proposal({pace.scans.box, crystal, pace.scans.crystal}),
      crystal({call, board.analog, crystal, pace.scans.crystal, mailbox,
               pace.clock})
{
}

// uses-cert: stamp GOLD 331E-FABE-E8BE-EFCC
RadioFront::RadioFront(radio::RadioService& service, RadioPace& pace,
                       const FrontSeams& seams)
    : mailbox(seams.system.signals, pace.clock),
      following(seams.board.records.following, seams.system.use, pace),
      programme(seams.slides, pace.clock, following.controller),
      scan(mailbox, pace, seams.board, seams.crystal),
      ports{radio_api::TunerControlAdapter{
                adapterPortsOf(*this, service, pace),
                seams.board.records.antennas, radio_api::kRouteReplyBudgets,
                radio::TuneOrigin::Person},
            radio_api::CalibrationControlAdapter{
                {mailbox, pace.clock, seams.board.analog,
                 seams.board.records.antennas, scan.proposal,
                 pace.scans.box}},
            radio_api::AfFollowAdapter{following.box, seams.board.analog},
            readersOf(*this, service, pace, seams),
            radio_api::TunerControlAdapter{
                adapterPortsOf(*this, service, pace),
                seams.board.records.antennas,
                radio_api::kBackgroundReplyBudgets, radio::TuneOrigin::Resume}},
      task({service, mailbox, lists, pace.clock, programme.activities,
            programme.fm.box, pace.tunes})
{
}

}  // namespace radio_shell
