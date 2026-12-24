// uses-cert: stamp-file GOLD 2A53-37AD-37FE-9254
/// @file
/// Host tests of the consent endpoint: POST gives it, GET changes nothing.

#include <gtest/gtest.h>

#include "boot/consent_endpoint.hpp"
#include "fakes_io.hpp"

namespace {

using boot::ConfirmConsent;
using boot::HttpMethod;

/// Fixture: the endpoint over a consent in memory and a real progress.
// uses-cert: stamp GOLD B44E-0D6B-F41F-AE50
class ConsentEndpointTest : public ::testing::Test {
protected:
    /// The answer to a request with the method and the body.
    // uses-cert: stamp GOLD 7AFA-F27F-3546-22EF
    boot::HttpResponse ask(HttpMethod method, const std::string& body)
    {
        return endpoint_.handle(
            boot::HttpRequest{method, boot::kConfirmConsentPath, body});
    }

    /// The answer to a POST with the body.
    // uses-cert: stamp GOLD A61E-0635-6E49-7D5A
    boot::HttpResponse post(const std::string& body)
    {
        return ask(HttpMethod::Post, body);
    }

    /// Publishes that the hour and the checks are matured.
    // uses-cert: stamp GOLD 2115-5FAA-B4DB-A94A
    void becomeReady()
    {
        progress_.publish(boot::ConfirmReadiness::Ready);
    }

    fakes::FakeConfirmConsent consent_;
    fakes::FakeBootStateQuery image_;
    boot::ConfirmProgress progress_{image_};
    boot::ConsentEndpoint endpoint_{consent_, progress_};
};

}  // namespace

// uses-cert: stamp GOLD E368-D09D-8025-678E
TEST_F(ConsentEndpointTest, PostGivesTheConsentOnceReady)
{
    becomeReady();
    const auto answer = post("");
    EXPECT_EQ(answer.status, boot::HttpStatus::Ok);
    EXPECT_EQ(answer.body, "{\"confirm_consent\":\"granted\"}");
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Granted);
    EXPECT_EQ(post("granted").status, boot::HttpStatus::Ok);
}

// uses-cert: stamp GOLD 2D75-D2E6-D514-230D
TEST_F(ConsentEndpointTest, BeforeReadyTheConsentIsRefusedAndNotStored)
{
    const auto answer = post("");
    EXPECT_EQ(answer.status, boot::HttpStatus::Conflict);
    EXPECT_NE(answer.body.find("\"error\":\"not_ready\""),
              std::string::npos);
    EXPECT_EQ(consent_.writes(), 0U);
}

// uses-cert: stamp GOLD 03D6-AB72-1D70-B1F2
TEST_F(ConsentEndpointTest, WithheldTakesTheConsentBack)
{
    becomeReady();
    static_cast<void>(post(""));
    const auto answer = post("withheld");
    EXPECT_EQ(answer.status, boot::HttpStatus::Ok);
    EXPECT_EQ(answer.body, "{\"confirm_consent\":\"withheld\"}");
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD F82B-6185-7323-0053
TEST_F(ConsentEndpointTest, WithheldNeedsNoReadiness)
{
    static_cast<void>(consent_.grant());
    EXPECT_EQ(post("withheld").status, boot::HttpStatus::Ok);
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD 806E-F2A3-7101-A486
TEST_F(ConsentEndpointTest, AConfirmedImageTakesNoChange)
{
    static_cast<void>(consent_.grant());
    becomeReady();
    image_.setState(boot::BootImageState::Valid);
    const auto answer = post("withheld");
    EXPECT_EQ(answer.status, boot::HttpStatus::Conflict);
    EXPECT_NE(answer.body.find("already_confirmed"), std::string::npos);
    EXPECT_EQ(post("").status, boot::HttpStatus::Conflict);
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Granted);
    EXPECT_EQ(consent_.writes(), 1U);
}

// uses-cert: stamp GOLD 9335-2943-0CBD-DAE5
TEST_F(ConsentEndpointTest, AnUnknownBodyChangesNothing)
{
    becomeReady();
    const auto answer = post("withhold");
    EXPECT_EQ(answer.status, boot::HttpStatus::BadRequest);
    EXPECT_NE(answer.body.find("bad_consent"), std::string::npos);
    EXPECT_EQ(consent_.writes(), 0U);
}

// uses-cert: stamp GOLD 90A1-84F3-4233-0D9E
TEST_F(ConsentEndpointTest, GetAndPutChangeNothing)
{
    becomeReady();
    EXPECT_EQ(ask(HttpMethod::Get, "").status, boot::HttpStatus::NotFound);
    EXPECT_EQ(ask(HttpMethod::Put, "").status, boot::HttpStatus::NotFound);
    EXPECT_EQ(consent_.writes(), 0U);
}

// uses-cert: stamp GOLD 99B2-1E15-908F-4FFF
TEST_F(ConsentEndpointTest, AFailedStoreIsAnInternalError)
{
    becomeReady();
    consent_.failGrant();
    const auto given = post("");
    EXPECT_EQ(given.status, boot::HttpStatus::InternalError);
    EXPECT_NE(given.body.find("consent_not_stored"), std::string::npos);
    EXPECT_EQ(post("withheld").status, boot::HttpStatus::InternalError);
}
