// uses-cert: stamp-file GOLD 0B48-5AE4-8C7B-6C72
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
// uses-cert: stamp GOLD E457-20E3-F0F5-C805
void expectAccepted(boot::IEndpoint &endpoint, HttpMethod method,
                    std::string_view body)
{
    const std::string text(body);
    const auto response = endpoint.handle(requestOf(method, text));

    EXPECT_EQ(response.status, HttpStatus::Ok) << body << response.body;
}

/// The tuner endpoints over one fake port.
// uses-cert: stamp GOLD A817-D5DC-9CCA-BA2B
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
    // uses-cert: stamp GOLD D494-D407-8F36-6589
    api::TuneRequest tuned(std::string_view body)
    {
        expectAccepted(tune, HttpMethod::Post, body);
        return tuner.calls.tune.value_or(api::TuneRequest{});
    }
};

// uses-cert: stamp GOLD 4448-0A08-AF4C-1DCE
TEST_F(AppTunerRequestTest, FmTuneWithoutAntcap)
{
    const auto request = tuned(api_test::kAppTuneFm);

    EXPECT_EQ(request.band, api::TunerBand::Fm);
    EXPECT_EQ(request.frequencyKhz, api_test::kFmKhz);
    EXPECT_EQ(request.antenna, api::AntennaChoice::automatic());
}

// uses-cert: stamp GOLD 4ACF-421E-0B03-9C18
TEST_F(AppTunerRequestTest, FmTuneWithAntcap)
{
    const auto request = tuned(api_test::kAppTuneFmAntcap);

    EXPECT_EQ(request.antenna,
              api::AntennaChoice::fixed(api_test::kHighestAntcap));
}

// uses-cert: stamp GOLD BB39-4251-04A5-56DB
TEST_F(AppTunerRequestTest, DabTune)
{
    const auto request = tuned(api_test::kAppTuneDab);

    EXPECT_EQ(request.band, api::TunerBand::Dab);
    EXPECT_EQ(request.freqIndex, api_test::kDabIndex);
    EXPECT_EQ(request.antenna, api::AntennaChoice::automatic());
}

// uses-cert: stamp GOLD 5216-37A8-9F36-DDA5
TEST_F(AppTunerRequestTest, Play)
{
    expectAccepted(play, HttpMethod::Post, api_test::kAppPlay);

    ASSERT_TRUE(tuner.calls.play.has_value());
    EXPECT_EQ(tuner.calls.play->serviceId, api_test::kServiceId);
    EXPECT_EQ(tuner.calls.play->componentId, api_test::kComponentId);
}

// uses-cert: stamp GOLD C2EB-341D-EE4B-C45B
TEST_F(AppTunerRequestTest, SeekUp)
{
    expectAccepted(seek, HttpMethod::Post, api_test::kAppSeekUp);

    EXPECT_EQ(tuner.calls.seek, api::SeekDirection::Up);
}

// uses-cert: stamp GOLD 7B65-709B-AB83-FEDA
TEST_F(AppTunerRequestTest, SeekDown)
{
    expectAccepted(seek, HttpMethod::Post, api_test::kAppSeekDown);

    EXPECT_EQ(tuner.calls.seek, api::SeekDirection::Down);
}

/// The profile endpoint over a fake port.
// uses-cert: stamp GOLD 5B67-C766-575F-EE78
class AppProfileRequestTest : public ::testing::Test {
protected:
    api_test::FakeAudioControl audio;
    api_test::FakeCommandGate gate;
    api::AudioProfileEndpoint endpoint{audio, gate};

    /// The profile the port received for a body.
    // uses-cert: stamp GOLD 3BB7-EDBB-8690-28ED
    api::AudioProfileView applied(std::string_view body)
    {
        expectAccepted(endpoint, HttpMethod::Put, body);
        return audio.calls.applied.value_or(api::AudioProfileView{});
    }
};

// uses-cert: stamp GOLD 2B4C-50E9-EA41-13EF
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

// uses-cert: stamp GOLD CFD3-D215-B104-70C0
TEST_F(AppProfileRequestTest, FaderEndsAnyOrderAndAnExtraMember)
{
    const auto profile = applied(api_test::kAppProfileEnds);

    EXPECT_EQ(profile.source, api::AudioSource::Bluetooth);
    EXPECT_EQ(profile.master.leftDb, api_test::kLowestDb);
    EXPECT_EQ(profile.master.rightDb, api_test::kHighestDb);
    EXPECT_EQ(profile.enhancements.stereoLevel, api_test::kAppStereo);
    EXPECT_EQ(profile.enhancements.bassLevel, api_test::kAppBass);
}

// uses-cert: stamp GOLD 76E6-8D99-1F74-5C66
TEST(AppProfileBody, FitsTheLargestAcceptedBody)
{
    EXPECT_LE(boot::byteSize(api_test::kAppProfile.size()),
              api::kMaxBodyBytes);
    EXPECT_LE(boot::byteSize(api_test::kAppProfileEnds.size()),
              api::kMaxBodyBytes);
}

}  // namespace
