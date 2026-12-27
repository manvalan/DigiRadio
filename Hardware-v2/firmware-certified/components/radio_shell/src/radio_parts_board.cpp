// uses-cert: stamp-file GOLD 72A9-B387-CD18-6EF8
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

/// Where the pictures are kept: in the PSRAM when the composition gave a
/// shelf, which it builds over the PSRAM only; nowhere without one.
// uses-cert: stamp GOLD AA18-109B-9AF0-0624
radio::SlideMemoryState slideMemoryOf(const radio::SlideShelf* outer)
{
    return outer != nullptr ? radio::SlideMemoryState::Psram
                            : radio::SlideMemoryState::None;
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

// uses-cert: stamp GOLD 3C01-BCCC-3DBC-2066
RadioPace::RadioPace(const RadioSystemSeams& system)
    : clock(system.timer),
      delay(system.ticks),
      alive(system.monitor, kRadioTaskId, system.uptime),
      beating(delay, alive),
      scans{radio::ScanBox{clock}}
{
}

// uses-cert: stamp GOLD D467-E251-8095-F093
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

// uses-cert: stamp GOLD 285A-8DB7-B985-D667
RadioFollowing::RadioFollowing(radio::IAfSettingsStore& store,
                               const radio::IRadioUse& use, RadioPace& pace)
    : box(store),
      fm(station, box),
      dab(station, box),
      controller({fm, dab, box, use, pace.beating, pace.clock})
{
}

// uses-cert: stamp GOLD AE1B-DA0A-9917-5E0E
RadioSlideHealth::RadioSlideHealth(const radio::SlideCounters& counters,
                                   radio::SlideMemoryState memory)
    : feed(counters, memory, box)
{
}

// uses-cert: stamp GOLD C70A-D02B-E009-F522
RadioSlides::RadioSlides(radio::SlideShelf* outer,
                         const core::IMonotonicClock& clock)
    : shelf(outer != nullptr ? *outer : none),
      presenter(shelf, time, clock),
      collector(shelf, presenter, counters),
      health(counters, slideMemoryOf(outer))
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

// uses-cert: stamp GOLD 6B82-F4A6-A065-3F72
RadioScanFront::RadioScanFront(RadioMailbox& mailbox, RadioPace& pace,
                               const radio::IAnalogState& analog)
    : call({mailbox, pace.scans.box, pace.clock, pace.delay}),
      ports(call, analog)
{
}

// uses-cert: stamp GOLD 3561-BC04-919F-98C7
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
             radio_api::SlideStoreAdapter{programme.slides.shelf},
             programme.slides.health.box},
            radio_api::TunerControlAdapter{
                adapterPortsOf(*this, service, pace),
                seams.board.records.antennas,
                radio_api::kBackgroundReplyBudgets}},
      task({service, mailbox, lists, pace.clock, programme.activities,
            programme.fm.box, programme.slides.health.feed})
{
}

}  // namespace radio_shell
