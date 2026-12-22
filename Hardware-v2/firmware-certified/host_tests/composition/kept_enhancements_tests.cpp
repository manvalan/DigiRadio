// uses-cert: stamp-file GOLD 7116-80AB-3A16-960F
/// @file
/// The enhancement routes of this image: igiRadio posts both levels after
/// every change of the volume and reads only the status.

#include <gtest/gtest.h>

#include "api/command_gate.hpp"
#include "api/enhancement_endpoints.hpp"
#include "api/route_paths.hpp"
#include "composition/kept_enhancements.hpp"
#include "main_glue/app_contract_constants.hpp"

namespace {

/// What the route of one effect answers to that body.
// uses-cert: stamp GOLD 91A0-DE19-0FB8-203C
boot::HttpResponse posted(api::EnhanceKind kind, const char* body)
{
    composition::KeptEnhancements port;
    const api::HttpCommandGate gate;
    api::EnhanceEndpoint endpoint{port, gate, kind};
    return endpoint.handle(
        {boot::HttpMethod::Post, api::kStereoEnhancePath, body});
}

// uses-cert: stamp GOLD C3D2-3485-B4D2-0476
TEST(KeptEnhancements, BothLevelsOfTheAppAreTaken)
{
    for (const auto kind :
         {api::EnhanceKind::Stereo, api::EnhanceKind::Bass}) {
        const auto answer = posted(kind, app_test::kLevelBody);
        EXPECT_EQ(answer.status, boot::HttpStatus::Ok) << answer.body;
        EXPECT_NE(answer.body.find(R"("status":)"), std::string::npos);
    }
}

// uses-cert: stamp GOLD 86C5-6CE4-43BE-ABC9
TEST(KeptEnhancements, ABodyWithoutALevelIsStillRefused)
{
    EXPECT_EQ(posted(api::EnhanceKind::Bass, "{}").status,
              boot::HttpStatus::BadRequest);
}

/// The test tone and the factory sound are not there.
// uses-cert: stamp GOLD 5D75-17C8-449B-35A8
TEST(KeptEnhancements, NothingElseIsOffered)
{
    composition::KeptEnhancements port;
    EXPECT_EQ(port.setBeep(api::BeepState::On),
              std::unexpected(api::PortFailure::Unavailable));
    EXPECT_EQ(port.resetProfile(),
              std::unexpected(api::PortFailure::Unavailable));
}

}  // namespace
