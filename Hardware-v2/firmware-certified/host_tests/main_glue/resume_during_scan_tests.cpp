// uses-cert: stamp-file GOLD 0099-4F2D-17E8-F2FB
/// @file
/// The resume after a power-on of the analog side during a scan
/// (scansione-completa-correzione.md, K7, conditions 2 and 3 of the
/// Architect): it asks nothing while the scan holds the radio, waits for
/// it within a limit, and after it leaves the radio where the scan or the
/// person put it, or tunes the saved station once when the radio is cold.

#include <gtest/gtest.h>

#include <string>

#include "main_glue/main_glue_rig.hpp"
#include "svc/playback_constants.hpp"

namespace {

using glue_test::Board;
using glue_test::Radio;

/// The person listens to the FM station of the tests; it is saved.
// uses-cert: stamp GOLD 7F46-3B06-45FF-8045
void chooseFm(Board& board)
{
    board.dsp.on = true;
    Radio radio(board);
    radio.run(glue_test::kRoundsNotReady);
    api::TuneRequest tune{.band = api::TunerBand::Fm};
    tune.frequencyKhz = glue_test::kFmKhz;
    ASSERT_TRUE(radio.ports.tuner.tune(tune));
    radio.run(glue_test::kManyRounds);
}

/// The radio is booted on FM at this frequency.
// uses-cert: stamp GOLD 1371-8CCA-63C1-70C4
void onFm(Board& board, std::uint32_t khz)
{
    api::TunerStatusView& now = board.tuner.script.now;
    now.booted = true;
    now.band = api::TunerBand::Fm;
    now.fm.emplace();
    now.fm->signal.frequencyKhz = khz;
}

/// The radio scans: it says so, on a channel of the scan.
// uses-cert: stamp GOLD 287C-4DD7-7F56-6A21
void scanning(Board& board)
{
    onFm(board, glue_test::kScanChannelKhz);
    board.tuner.script.now.scanning = true;
}

/// The tune of the saved station, as the log writes it.
// uses-cert: stamp GOLD 5158-58F1-0BDC-F8E2
std::string savedTune()
{
    return "tune fm " + std::to_string(glue_test::kFmKhz);
}

/// The supply came back, the radio scans, the services run a while.
// uses-cert: stamp GOLD B8D8-5907-8500-21A2
struct ScanAfterPowerOn {
    /// Powers again and starts the scan before the services.
    // uses-cert: stamp GOLD 40A6-0DDC-8C01-C6B3
    explicit ScanAfterPowerOn(Board& board) : radio(prepared(board))
    {
        radio.run(glue_test::kManyRounds);
    }

    /// The stage of the resume.
    // uses-cert: stamp GOLD 4619-BEB6-6E57-7CD7
    [[nodiscard]] svc::ResumeStage stage() const
    {
        return radio.side.jobs.resumeJob.stage();
    }

    /// The board after the choice, the power cycle and the start.
    // uses-cert: stamp GOLD 70CC-4076-4843-846F
    static Board& prepared(Board& board)
    {
        chooseFm(board);
        glue_test::powerAgain(board);
        scanning(board);
        board.dsp.on = true;
        return board;
    }

    Radio radio;
};

/// No tune while the scan holds the radio, before and after the DSP.
// uses-cert: stamp GOLD 8E14-172C-4EA8-52A8
TEST(ResumeDuringScan, TheResumeAsksNoTuneDuringAScan)
{
    Board board;
    ScanAfterPowerOn rig(board);

    EXPECT_EQ(rig.radio.count(savedTune()), 0);
    EXPECT_EQ(rig.stage(), svc::ResumeStage::Station);
}

/// A scan that never ends: the station is given up within the limit.
// uses-cert: stamp GOLD 016B-D1B1-FDB8-9B52
TEST(ResumeDuringScan, ALongerScanThanTheLimitGivesTheStationUp)
{
    Board board;
    ScanAfterPowerOn rig(board);

    rig.radio.run(glue_test::kRoundsToGiveUp);

    EXPECT_EQ(rig.stage(), svc::ResumeStage::Failed);
    EXPECT_EQ(rig.radio.count(savedTune()), 0);
}

/// The scan ends and gives back the saved station: the radio came back
/// once, by the scan, and the resume asks nothing more.
// uses-cert: stamp GOLD 9574-011A-9050-A5ED
TEST(ResumeDuringScan, AfterTheScanTheStationComesBackOnce)
{
    Board board;
    ScanAfterPowerOn rig(board);

    board.tuner.script.now.scanning = false;
    onFm(board, glue_test::kFmKhz);
    rig.radio.run(glue_test::kManyRounds);

    EXPECT_EQ(rig.stage(), svc::ResumeStage::Done);
    EXPECT_EQ(rig.radio.count(savedTune()), 0);
}

/// A scan started on a cold radio leaves it cold: the resume tunes the
/// saved station, once.
// uses-cert: stamp GOLD 3B3B-235D-33D9-F59F
TEST(ResumeDuringScan, AfterAScanFromColdTheStationIsTunedOnce)
{
    Board board;
    ScanAfterPowerOn rig(board);

    board.tuner.script.now = {};
    rig.radio.run(glue_test::kManyRounds);

    EXPECT_EQ(rig.radio.count(savedTune()), 1);
}

/// The person tunes during the scan, which ends it: the resume leaves the
/// radio on the choice of the person.
// uses-cert: stamp GOLD 8993-02EC-5667-D3E6
TEST(ResumeDuringScan, ATuneOfThePersonDropsTheResume)
{
    Board board;
    ScanAfterPowerOn rig(board);

    api::TuneRequest tune{.band = api::TunerBand::Dab};
    tune.freqIndex = glue_test::kEnsemble;
    ASSERT_TRUE(rig.radio.ports.tuner.tune(tune));
    board.tuner.script.now.scanning = false;
    rig.radio.run(glue_test::kManyRounds);

    EXPECT_EQ(rig.stage(), svc::ResumeStage::Done);
    EXPECT_EQ(rig.radio.count(savedTune()), 0);
    EXPECT_EQ(board.tuner.script.now.band, api::TunerBand::Dab);
}

/// The person stops the scan, which gives back what played before it,
/// here another station: the resume leaves it.
// uses-cert: stamp GOLD 2256-A2E7-FA78-3348
TEST(ResumeDuringScan, AStopOfThePersonDropsTheResume)
{
    Board board;
    ScanAfterPowerOn rig(board);

    board.tuner.script.now.scanning = false;
    onFm(board, glue_test::kOtherFmKhz);
    rig.radio.run(glue_test::kManyRounds);

    EXPECT_EQ(rig.stage(), svc::ResumeStage::Done);
    EXPECT_EQ(rig.radio.count(savedTune()), 0);
}

/// The person switches the analog side off during the scan: the resume
/// stops and asks nothing.
// uses-cert: stamp GOLD BA6E-6E7A-F803-AB93
TEST(ResumeDuringScan, ASwitchOffDropsTheResume)
{
    Board board;
    ScanAfterPowerOn rig(board);

    board.dsp.on = false;
    board.tuner.script.now = {};
    rig.radio.run(glue_test::kManyRounds);

    EXPECT_EQ(rig.stage(), svc::ResumeStage::WaitingAnalog);
    EXPECT_EQ(rig.radio.count(savedTune()), 0);
}

}  // namespace
