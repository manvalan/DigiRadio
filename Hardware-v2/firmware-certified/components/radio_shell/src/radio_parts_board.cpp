// uses-cert: stamp-file GOLD 210B-D5D5-0FBE-BAE4
/// @file
/// The groups a RadioStack is made of.

#include "radio_shell/radio_parts_board.hpp"

#include "radio_shell/radio_board_constants.hpp"
#include "radio_shell/radio_task_constants.hpp"

namespace radio_shell {
namespace {

/// What both tuner ports are over. The members of the front before its
/// ports must be built.
// uses-cert: stamp GOLD F4FA-C9ED-E00D-049A
radio_api::TunerAdapterPorts adapterPortsOf(RadioFront& front,
                                            radio::RadioService& service,
                                            RadioPace& pace)
{
    return {front.mailbox,           service,
            front.lists,             pace.clock,
            front.programme.dab.box, front.programme.fm.box,
            front.scan.call};
}

}  // namespace

// uses-cert: stamp GOLD D35D-C84F-C613-CAFE
RadioLines::RadioLines(const RadioBoardSeams& board)
    : window(board.analog),
      modeReset(board.rstb, board.smode),
      rstb(modeReset, window),
      spi(board.spi, window)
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

// uses-cert: stamp GOLD F62C-78ED-B9B8-E886
RadioChip::RadioChip(const RadioBoardSeams& board, RadioLines& lines,
                     RadioPace& pace, const radio::CrystalSettings& crystal)
    : flash(board.images.flash),
      images({flash, board.images.u3}, kImagePriority),
      cts(lines.spi, pace.clock, pace.beating, &board.intb),
      transport(lines.spi, cts),
      stc(transport, pace.clock, pace.beating),
      setup(transport),
      loader({transport, lines.rstb, pace.beating, pace.clock, setup},
             images.images(),
             crystal)
{
}

// uses-cert: stamp GOLD 2B95-CC5F-54B6-F45D
RadioFollowing::RadioFollowing(radio::IAfSettingsStore& store,
                               const radio::IRadioUse& use, RadioPace& pace)
    : box(store),
      fm(station, box),
      dab(station, box),
      controller({fm, dab, box, use, pace.beating, pace.clock})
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

// uses-cert: stamp GOLD AB45-43A3-EDEB-3667
RadioProgramme::RadioProgramme(radio::SlideShelf* shelf,
                               const core::IMonotonicClock& clock,
                               radio::IFollowingWork& follow)
    : slides(shelf, clock),
      dab(slides.collector),
      activities({dab.job, fm.job, follow, slides.presenter}, clock)
{
}

// uses-cert: stamp GOLD D71E-6597-FF56-4E5B
RadioScanFront::RadioScanFront(RadioMailbox& mailbox, RadioPace& pace,
                               const radio::IAnalogState& analog)
    : call({mailbox, pace.scans.box, pace.clock, pace.delay}),
      ports(call, analog)
{
}

// uses-cert: stamp GOLD E80D-47BB-17B3-D2CA
RadioFront::RadioFront(radio::RadioService& service, RadioPace& pace,
                       const FrontSeams& seams)
    : mailbox(seams.system.signals, pace.clock),
      following(seams.board.records.following, seams.system.use, pace),
      programme(seams.slides, pace.clock, following.controller),
      scan(mailbox, pace, seams.board.analog),
      ports{radio_api::TunerControlAdapter{
                adapterPortsOf(*this, service, pace),
                seams.board.records.antennas},
            radio_api::CalibrationControlAdapter{
                mailbox, pace.clock, seams.board.analog,
                seams.board.records.antennas},
            radio_api::AfFollowAdapter{following.box, seams.board.analog},
            {radio_api::SignalMeterAdapter{service, seams.board.analog},
             radio_api::SlideStoreAdapter{programme.slides.shelf}},
            radio_api::TunerControlAdapter{
                adapterPortsOf(*this, service, pace),
                seams.board.records.antennas,
                radio_api::kBackgroundReplyBudgets}},
      task({service, mailbox, lists, pace.clock, programme.activities,
            programme.fm.box})
{
}

}  // namespace radio_shell
