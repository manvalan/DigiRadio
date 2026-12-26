// uses-cert: stamp-file GOLD 50AE-46C4-9F52-EE5D
/// @file
/// The level and VU reads of the app: the routes, the meter port and the DSP
/// task on a fake chip.

#include <gtest/gtest.h>

#include <string>

#include "api/command_gate.hpp"
#include "api/meter_endpoints.hpp"
#include "api/route_paths.hpp"
#include "dsp_ports/level_meters_adapter.hpp"
#include "main_glue/app_contract_constants.hpp"
#include "task_bench.hpp"

namespace {

/// The two meter routes composed over a fake DSP.
// uses-cert: stamp GOLD A352-9F5C-4332-EFFF
class AppMeterContract : public ::testing::Test {
protected:
    /// A running chip with half scale on the radio and on Bluetooth out.
    // uses-cert: stamp GOLD 5192-32F9-7029-10B3
    AppMeterContract()
    {
        for (const dsp::CellAddress cell : {dsp::v6::kCellMeterRadioLeft,
                 dsp::v6::kCellMeterOutBluetoothLeft,
                 dsp::v6::kCellMeterBand60}) {
            bench_.preload(dsp::addressOf(cell), app_test::kHalfScaleWord);
        }
        bench_.task.tick();
    }

    /// GET of one of the two routes.
    // uses-cert: stamp GOLD 751C-0B4E-2D7C-0F71
    static boot::HttpResponse get(boot::IEndpoint& route, const char* path)
    {
        return route.handle({boot::HttpMethod::Get, path, {}});
    }

    /// Lets the quiet time pass and ticks.
    // uses-cert: stamp GOLD D251-46D9-342B-1872
    void tickAfterQuiet()
    {
        bench_.board.clock.advance(dsp::kMeterQuietAfterCommand);
        bench_.task.tick();
    }

    dsp::test::TaskBench bench_;
    dsp_ports::LevelMetersAdapter meters_{
        bench_.snapshot, bench_.demand, bench_.board.clock};
    api::HttpCommandGate gate_;
    api::LevelsEndpoint levels_{meters_, gate_};
    api::VuEndpoint vu_{meters_, gate_};
};

// uses-cert: stamp GOLD 1A4D-9197-24C6-1D16
TEST_F(AppMeterContract, TheFirstReadAsksForASweepThatTheNextOneShows)
{
    const auto first = get(levels_, api::kAudioLevelsPath);
    EXPECT_EQ(first.status, boot::HttpStatus::ServiceUnavailable);
    EXPECT_EQ(first.body, R"({"status":"error","reason":"warming"})");
    tickAfterQuiet();
    const auto levels = get(levels_, api::kAudioLevelsPath);
    EXPECT_EQ(levels.status, boot::HttpStatus::Ok) << levels.body;
    EXPECT_NE(levels.body.find(R"("radio_in_left_db":-6,)"),
              std::string::npos) << levels.body;
    EXPECT_NE(levels.body.find(R"("output_left_db":-6,)"),
              std::string::npos) << levels.body;
}

// uses-cert: stamp GOLD 9A51-BCE9-BD7C-7873
TEST_F(AppMeterContract, TheVuShowsTheMetersAndTheBands)
{
    EXPECT_EQ(get(vu_, api::kDspVuPath).body,
              R"({"error":"dsp_unavailable"})");
    tickAfterQuiet();
    const auto vu = get(vu_, api::kDspVuPath);
    EXPECT_EQ(vu.status, boot::HttpStatus::Ok) << vu.body;
    EXPECT_NE(vu.body.find(R"("radio":[-6.0,-120.0])"), std::string::npos)
        << vu.body;
    EXPECT_NE(vu.body.find(R"("bands":[-6.0,)"), std::string::npos)
        << vu.body;
}

}  // namespace
