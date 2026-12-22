// uses-cert: stamp-file GOLD 07A0-F268-E3DF-F31E
/// @file
/// Host tests of the consent endpoint: POST gives it, GET changes nothing.

#include <gtest/gtest.h>

#include "boot/consent_endpoint.hpp"
#include "fakes_io.hpp"

namespace {

using boot::ConfirmConsent;
using boot::HttpMethod;

/// Fixture: the endpoint over a consent in memory.
// uses-cert: stamp GOLD 3135-371A-57A3-E7DF
class ConsentEndpointTest : public ::testing::Test {
protected:
    /// The answer to a request with the method.
    // uses-cert: stamp GOLD 1A3F-7CCE-6943-5BEA
    boot::HttpResponse ask(HttpMethod method)
    {
        return endpoint_.handle(
            boot::HttpRequest{method, boot::kConfirmConsentPath, {}});
    }

    fakes::FakeConfirmConsent consent_;
    boot::ConsentEndpoint endpoint_{consent_};
};

}  // namespace

// uses-cert: stamp GOLD 6BD6-70E7-A261-CACC
TEST_F(ConsentEndpointTest, PostGivesTheConsentAndSaysSo)
{
    const auto answer = ask(HttpMethod::Post);
    EXPECT_EQ(answer.status, boot::HttpStatus::Ok);
    EXPECT_EQ(answer.body, "{\"confirm_consent\":\"granted\"}");
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Granted);
}

// uses-cert: stamp GOLD 1581-7F8A-DCED-8F76
TEST_F(ConsentEndpointTest, GetAndPutChangeNothing)
{
    EXPECT_EQ(ask(HttpMethod::Get).status, boot::HttpStatus::NotFound);
    EXPECT_EQ(ask(HttpMethod::Put).status, boot::HttpStatus::NotFound);
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD 5DC8-9742-140E-9458
TEST_F(ConsentEndpointTest, AFailedStoreIsAnInternalError)
{
    consent_.failGrant();
    const auto answer = ask(HttpMethod::Post);
    EXPECT_EQ(answer.status, boot::HttpStatus::InternalError);
    EXPECT_NE(answer.body.find("consent_not_stored"), std::string::npos);
}
