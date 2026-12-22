// uses-cert: stamp-file GOLD EA88-F80E-5CA5-8299
/// @file
/// Measures carried out in the tick of the DSP task, and jobs in a chain.

#include <gtest/gtest.h>

#include <vector>

#include "dsp/dsp_job_chain.hpp"
#include "dsp/meter_probe_job.hpp"
#include "meter_fakes.hpp"
#include "meter_test_constants.hpp"

namespace {

using dsp::MeterId;
using namespace dsp::meter_test;

// uses-cert: stamp GOLD 1BEB-2BD2-BC50-C29A
dsp::ProbeRequest radioRequest(std::chrono::milliseconds after)
{
    return {{MeterId::RadioLeft, MeterId::RadioRight},
        {core::fromChrono<core::us>(kStep),
            dsp::MeterReads::fixed(kThreeReads)},
        core::fromChrono<core::ms>(after)};
}

// uses-cert: stamp GOLD 0ECC-4989-876B-CB57
dsp::BootInstant at(std::chrono::milliseconds time)
{
    return dsp::BootInstant{time};
}

// uses-cert: stamp GOLD BC32-85E0-69F3-9F93
class MeterProbeJobTest : public ::testing::Test {
protected:
    dsp::fakes::MeterBus bus_;
    dsp::fakes::MeterDelay delay_;
    dsp::LevelMeter meter_{bus_, delay_};
    dsp::ProbeSlot slot_;
    dsp::MeterProbeJob job_{slot_, meter_};
};

// uses-cert: stamp GOLD AAC0-BEBD-CC58-A88D
TEST_F(MeterProbeJobTest, DoesNotTouchTheBusWithNothingAsked)
{
    job_.step(at(kStart));
    EXPECT_TRUE(bus_.addresses.empty());
}

// uses-cert: stamp GOLD C02F-57C9-647A-9246
TEST_F(MeterProbeJobTest, AnswersTheTwoChannelsInOneStep)
{
    bus_.words.assign({kFullScale, kFullScale, kFullScale});
    bus_.steady = kHalfScale;
    const auto ticket = slot_.post(radioRequest({}));
    job_.step(at(kStart));
    const auto answer = slot_.await(*ticket, {});
    ASSERT_TRUE(answer && *answer);
    const dsp::StereoLevel expected{core::Level<core::ddBFS>{0},
        kHalfScaleLevel};
    EXPECT_EQ(**answer, expected);
}

// uses-cert: stamp GOLD 911A-EF54-6328-9CD7
TEST_F(MeterProbeJobTest, WaitsTheAskedTimeAcrossSteps)
{
    const auto ticket = slot_.post(radioRequest(kAfter));
    job_.step(at(kStart));
    job_.step(at(kStart + kAlmost));
    EXPECT_TRUE(bus_.addresses.empty());
    job_.step(at(kStart + kAfter));
    EXPECT_TRUE(slot_.await(*ticket, {}));
}

// uses-cert: stamp GOLD 45AC-443C-FD03-CDA4
TEST_F(MeterProbeJobTest, AnswersABusError)
{
    bus_.broken = true;
    const auto ticket = slot_.post(radioRequest({}));
    job_.step(at(kStart));
    const auto answer = slot_.await(*ticket, {});
    ASSERT_TRUE(answer);
    EXPECT_EQ(answer->error(), dsp::DspError::Spi);
}

/// Writes its name in the shared list at each step.
// uses-cert: stamp GOLD 2891-B47D-0A71-E2A5
class NamedJob final : public dsp::IDspJob {
public:
    // uses-cert: stamp GOLD 5142-516B-95A0-F0CD
    NamedJob(std::vector<std::int32_t>& steps, std::int32_t name)
        : steps_(steps), name_(name) {}

    // uses-cert: stamp GOLD 41C0-F6EF-4A4E-1199
    void step(dsp::BootInstant /*now*/) override { steps_.push_back(name_); }

private:
    std::vector<std::int32_t>& steps_;
    std::int32_t name_;
};

// uses-cert: stamp GOLD 430B-AC06-4D34-7F77
TEST(DspJobChainTest, StepsEveryJobInOrder)
{
    std::vector<std::int32_t> steps;
    NamedJob first{steps, 1};
    NamedJob second{steps, 2};
    dsp::DspJobChain chain{first, second};
    chain.step(at(kStart));
    EXPECT_EQ(steps, (std::vector<std::int32_t>{1, 2}));
}

}  // namespace
