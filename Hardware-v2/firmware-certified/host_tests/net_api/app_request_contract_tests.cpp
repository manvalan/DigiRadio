// uses-cert: stamp-file GOLD AA89-329C-30B3-FF7F
/// @file
/// The request bodies the iOS app sends, through the endpoints that read
/// them.

#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "boot/byte_size.hpp"
#include "api/api_constants.hpp"
#include "api/audio_endpoint.hpp"
#include "api/tuner_command_endpoints.hpp"
#include "api_test_constants.hpp"
#include "audio_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_audio_control.hpp"
#include "fake_listen_start.hpp"
#include "fake_tuner_control.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

/// Answer of an endpoint to a body of the app, expected to be accepted.
// uses-cert: stamp GOLD 69C9-12FC-F8CF-4FFC
void expectAccepted(boot::IEndpoint &endpoint, HttpMethod method,
                    std::string_view body)
{
    const std::string text(body);
    const auto response = endpoint.handle(requestOf(method, text));

    EXPECT_EQ(response.status, HttpStatus::Ok) << body << response.body;
}

/// The tuner endpoints over one fake port.
// uses-cert: stamp GOLD 7A82-2DAB-7888-5D99
class AppTunerRequestTest : public ::testing::Test {
protected:
    api_test::FakeTunerControl tuner;
    api_test::FakeCommandGate gate;
    api_test::ListenWorld listen;
    api::TunerTuneEndpoint tune{tuner, gate, listen.ports};
    api::TunerPlayEndpoint play{tuner, gate, listen.ports};
    api::TunerSeekEndpoint longSeek{tuner, gate};
    api_test::LongAsEndpoint seek{longSeek};

    /// The tune the port received for a body.
    // uses-cert: stamp GOLD BB1D-5706-293D-6CA1
    api::TuneRequest tuned(std::string_view body)
    {
        expectAccepted(tune, HttpMethod::Post, body);
        return tuner.calls.tune.value_or(api::TuneRequest{});
    }
};

// uses-cert: stamp GOLD 5EF5-0062-E771-6D4C
TEST_F(AppTunerRequestTest, FmTuneWithoutAntcap)
{
    const auto request = tuned(api_test::kAppTuneFm);

    EXPECT_EQ(request.band, api::TunerBand::Fm);
    EXPECT_EQ(request.frequencyKhz, api_test::kFmKhz);
    EXPECT_FALSE(request.antCap.has_value());
}

// uses-cert: stamp GOLD 5AD6-8F6C-6DCA-3B22
TEST_F(AppTunerRequestTest, FmTuneWithAntcap)
{
    const auto request = tuned(api_test::kAppTuneFmAntcap);

    EXPECT_EQ(request.antCap, api_test::kHighestAntcap);
}

// uses-cert: stamp GOLD F71B-7EE1-DDCD-3456
TEST_F(AppTunerRequestTest, DabTune)
{
    const auto request = tuned(api_test::kAppTuneDab);

    EXPECT_EQ(request.band, api::TunerBand::Dab);
    EXPECT_EQ(request.freqIndex, api_test::kDabIndex);
    EXPECT_FALSE(request.antCap.has_value());
}

// uses-cert: stamp GOLD 2C34-E6A6-12B1-CF24
TEST_F(AppTunerRequestTest, Play)
{
    expectAccepted(play, HttpMethod::Post, api_test::kAppPlay);

    ASSERT_TRUE(tuner.calls.play.has_value());
    EXPECT_EQ(tuner.calls.play->serviceId, api_test::kServiceId);
    EXPECT_EQ(tuner.calls.play->componentId, api_test::kComponentId);
}

// uses-cert: stamp GOLD 9928-F87E-1B74-910A
TEST_F(AppTunerRequestTest, SeekUp)
{
    expectAccepted(seek, HttpMethod::Post, api_test::kAppSeekUp);

    EXPECT_EQ(tuner.calls.seek, api::SeekDirection::Up);
}

// uses-cert: stamp GOLD 292B-6DE8-93EE-9523
TEST_F(AppTunerRequestTest, SeekDown)
{
    expectAccepted(seek, HttpMethod::Post, api_test::kAppSeekDown);

    EXPECT_EQ(tuner.calls.seek, api::SeekDirection::Down);
}

/// The profile endpoint over a fake port.
// uses-cert: stamp GOLD 7588-D348-ABDB-184F
class AppProfileRequestTest : public ::testing::Test {
protected:
    api_test::FakeAudioControl audio;
    api_test::FakeCommandGate gate;
    api::AudioProfileEndpoint endpoint{audio, gate};

    /// The profile the port received for a body.
    // uses-cert: stamp GOLD CA0A-69D8-0F42-F2A9
    api::AudioProfileView applied(std::string_view body)
    {
        expectAccepted(endpoint, HttpMethod::Put, body);
        return audio.calls.applied.value_or(api::AudioProfileView{});
    }
};

// uses-cert: stamp GOLD 33FF-1696-213F-501F
TEST_F(AppProfileRequestTest, LongDecimalsAreKept)
{
    const auto profile = applied(api_test::kAppProfile);

    EXPECT_DOUBLE_EQ(profile.master.leftDb, api_test::kAppMasterDb);
    EXPECT_DOUBLE_EQ(profile.master.rightDb, api_test::kAppMasterDb);
    EXPECT_DOUBLE_EQ(profile.eq[1].gainDb, api_test::kAppSecondGain);
    EXPECT_EQ(profile.eq[1].centerHz, api_test::kAppSecondHz);
    EXPECT_DOUBLE_EQ(profile.eq[0].q, api_test::kAppFirstQ);
    EXPECT_FALSE(profile.eq[0].locked);
}

// uses-cert: stamp GOLD 2761-A93D-5F06-1DEB
TEST_F(AppProfileRequestTest, FaderEndsAnyOrderAndAnExtraMember)
{
    const auto profile = applied(api_test::kAppProfileEnds);

    EXPECT_EQ(profile.source, api::AudioSource::Bluetooth);
    EXPECT_EQ(profile.master.leftDb, api_test::kLowestDb);
    EXPECT_EQ(profile.master.rightDb, api_test::kHighestDb);
    EXPECT_EQ(profile.enhancements.stereoLevel, api_test::kAppStereo);
    EXPECT_EQ(profile.enhancements.bassLevel, api_test::kAppBass);
}

// uses-cert: stamp GOLD 4184-EC55-0159-BBC6
TEST(AppProfileBody, FitsTheLargestAcceptedBody)
{
    EXPECT_LE(boot::byteSize(api_test::kAppProfile.size()),
              api::kMaxBodyBytes);
    EXPECT_LE(boot::byteSize(api_test::kAppProfileEnds.size()),
              api::kMaxBodyBytes);
}

}  // namespace
