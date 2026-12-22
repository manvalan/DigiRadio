// uses-cert: stamp-file GOLD C0DB-971D-9913-0014
/// @file
/// Host tests of the consent endpoint: POST gives it, GET changes nothing.

#include <gtest/gtest.h>

#include "boot/consent_endpoint.hpp"
#include "fakes_io.hpp"

namespace {

using boot::ConfirmConsent;
using boot::HttpMethod;

/// Fixture: the endpoint over a consent in memory and a real progress.
// uses-cert: stamp GOLD 9F5F-0B90-8BF4-FAD2
class ConsentEndpointTest : public ::testing::Test {
protected:
    /// The answer to a request with the method and the body.
    // uses-cert: stamp GOLD 8480-4AF7-D92F-965C
    boot::HttpResponse ask(HttpMethod method, const std::string& body)
    {
        return endpoint_.handle(
            boot::HttpRequest{method, boot::kConfirmConsentPath, body});
    }

    /// The answer to a POST with the body.
    // uses-cert: stamp GOLD 8F40-EC84-8DB2-3643
    boot::HttpResponse post(const std::string& body)
    {
        return ask(HttpMethod::Post, body);
    }

    /// Publishes that the hour and the checks are matured.
    // uses-cert: stamp GOLD 3F50-3F09-79AB-AFBB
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

// uses-cert: stamp GOLD 9E1C-8BAF-8A23-0D80
TEST_F(ConsentEndpointTest, PostGivesTheConsentOnceReady)
{
    becomeReady();
    const auto answer = post("");
    EXPECT_EQ(answer.status, boot::HttpStatus::Ok);
    EXPECT_EQ(answer.body, "{\"confirm_consent\":\"granted\"}");
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Granted);
    EXPECT_EQ(post("granted").status, boot::HttpStatus::Ok);
}

// uses-cert: stamp GOLD C0FC-6758-371A-8A6B
TEST_F(ConsentEndpointTest, BeforeReadyTheConsentIsRefusedAndNotStored)
{
    const auto answer = post("");
    EXPECT_EQ(answer.status, boot::HttpStatus::Conflict);
    EXPECT_NE(answer.body.find("\"error\":\"not_ready\""),
              std::string::npos);
    EXPECT_EQ(consent_.writes(), 0U);
}

// uses-cert: stamp GOLD 07BE-EB9E-35C8-5EE5
TEST_F(ConsentEndpointTest, WithheldTakesTheConsentBack)
{
    becomeReady();
    static_cast<void>(post(""));
    const auto answer = post("withheld");
    EXPECT_EQ(answer.status, boot::HttpStatus::Ok);
    EXPECT_EQ(answer.body, "{\"confirm_consent\":\"withheld\"}");
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD C96A-9D8A-62FF-E3C5
TEST_F(ConsentEndpointTest, WithheldNeedsNoReadiness)
{
    static_cast<void>(consent_.grant());
    EXPECT_EQ(post("withheld").status, boot::HttpStatus::Ok);
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD 66BF-F544-653D-52F4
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

// uses-cert: stamp GOLD E23D-8DC5-5B5A-4033
TEST_F(ConsentEndpointTest, AnUnknownBodyChangesNothing)
{
    becomeReady();
    const auto answer = post("withhold");
    EXPECT_EQ(answer.status, boot::HttpStatus::BadRequest);
    EXPECT_NE(answer.body.find("bad_consent"), std::string::npos);
    EXPECT_EQ(consent_.writes(), 0U);
}

// uses-cert: stamp GOLD 4B19-E540-2065-34DF
TEST_F(ConsentEndpointTest, GetAndPutChangeNothing)
{
    becomeReady();
    EXPECT_EQ(ask(HttpMethod::Get, "").status, boot::HttpStatus::NotFound);
    EXPECT_EQ(ask(HttpMethod::Put, "").status, boot::HttpStatus::NotFound);
    EXPECT_EQ(consent_.writes(), 0U);
}

// uses-cert: stamp GOLD FE1E-A31E-067D-2903
TEST_F(ConsentEndpointTest, AFailedStoreIsAnInternalError)
{
    becomeReady();
    consent_.failGrant();
    const auto given = post("");
    EXPECT_EQ(given.status, boot::HttpStatus::InternalError);
    EXPECT_NE(given.body.find("consent_not_stored"), std::string::npos);
    EXPECT_EQ(post("withheld").status, boot::HttpStatus::InternalError);
}
