// uses-cert: stamp-file GOLD 0E07-87FB-7B33-321A
/// @file
/// POST /api/analog/on, off, auto/on and auto/off.

#include <gtest/gtest.h>

#include <array>

#include "api/analog_endpoints.hpp"
#include "api_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_analog_ports.hpp"

namespace {

using api::AnalogSwitch;
using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using platform::PlatformError;

constexpr char kOnBody[] = R"({"status":"on"})";
constexpr char kOffBody[] = R"({"status":"off"})";

/// The answer each error of a port must get.
// uses-cert: stamp GOLD A7DE-47C3-2C3A-F3E0
struct ErrorRow {
    PlatformError error;
    HttpStatus status;
    const char* body;
};

constexpr char kPinBody[] = R"({"status":"error","reason":"pin_error"})";

constexpr auto kErrorRows = std::to_array<ErrorRow>({
    {PlatformError::Denied, HttpStatus::Forbidden,
     R"({"status":"error","reason":"forbidden"})"},
    {PlatformError::OtaInProgress, HttpStatus::Conflict,
     R"({"status":"error","reason":"ota_in_progress"})"},
    {PlatformError::NotPowered, HttpStatus::Conflict,
     R"({"status":"error","reason":"charge_not_safe"})"},
    {PlatformError::BatteryCritical, HttpStatus::Conflict,
     R"({"status":"error","reason":"battery_critical"})"},
    {PlatformError::RestartPending, HttpStatus::Conflict,
     R"({"status":"error","reason":"restart_pending"})"},
    {PlatformError::Timeout, HttpStatus::InternalError, kPinBody},
    {PlatformError::Nack, HttpStatus::InternalError, kPinBody},
    {PlatformError::Busy, HttpStatus::InternalError, kPinBody},
    {PlatformError::BadArgument, HttpStatus::InternalError, kPinBody},
    {PlatformError::Driver, HttpStatus::InternalError, kPinBody},
    {PlatformError::WrongDevice, HttpStatus::InternalError, kPinBody},
    {PlatformError::ChargerNotIdentified, HttpStatus::InternalError,
     kPinBody},
});

/// The fakes behind the four endpoints.
// uses-cert: stamp GOLD E3AD-7EC6-A968-232D
struct Fakes {
    commands::CommandDispatcher dispatcher;
    api_test::FakeAnalogSwitch control;
    api_test::FakeAutoStore store;
    api_test::FakeClock clock;
    api_test::FakeCommandGate gate;
};

/// The four endpoints of the analog routes.
// uses-cert: stamp GOLD F80E-DCA2-7025-23C1
struct Endpoints {
    // uses-cert: stamp GOLD A3CF-0224-25A3-ACF1
    explicit Endpoints(Fakes& fakes)
        : power{fakes.dispatcher, fakes.control, fakes.clock, fakes.gate},
          autos{fakes.dispatcher, fakes.store, fakes.gate}
    {
    }

    api::AnalogPowerPorts power;
    api::AnalogAutoPorts autos;
    api::AnalogPowerEndpoint on{power, AnalogSwitch::On};
    api::AnalogPowerEndpoint off{power, AnalogSwitch::Off};
    api::AnalogAutoEndpoint autoOn{autos, AnalogSwitch::On};
    api::AnalogAutoEndpoint autoOff{autos, AnalogSwitch::Off};
};

// uses-cert: stamp GOLD DD63-567E-CD79-4D83
class AnalogEndpointTest : public ::testing::Test {
protected:
    Fakes fakes;
    Endpoints routes{fakes};

    // uses-cert: stamp GOLD 0F02-2788-DAD9-FBF4
    static boot::HttpResponse post(boot::IEndpoint& endpoint,
                                   const std::string& body = std::string())
    {
        return endpoint.handle(requestOf(HttpMethod::Post, body));
    }

    // uses-cert: stamp GOLD 0541-779F-4624-0B25
    auto all()
    {
        return std::to_array<boot::IEndpoint*>(
            {&routes.on, &routes.off, &routes.autoOn, &routes.autoOff});
    }

    /// Nothing was switched or stored.
    // uses-cert: stamp GOLD DA64-E215-2E6F-AE34
    void expectUntouched() const
    {
        EXPECT_EQ(fakes.control.calls.ons, 0U);
        EXPECT_EQ(fakes.control.calls.offs, 0U);
        EXPECT_EQ(fakes.store.writes, 0U);
    }
};

// uses-cert: stamp GOLD 454B-631D-462C-F38D
TEST_F(AnalogEndpointTest, OnPowersTheDomainAtTheClockReadingOverHttp)
{
    fakes.clock.uptimeMs = api_test::kCommandAtMs;

    const auto response = post(routes.on);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kOnBody);
    EXPECT_EQ(fakes.control.calls.ons, 1U);
    EXPECT_EQ(fakes.control.calls.onAtMs, api_test::kCommandAtMs);
    EXPECT_EQ(fakes.control.calls.source, platform::CommandSource::Http);
    EXPECT_EQ(fakes.gate.asked, commands::CommandId::AnalogOn);
}

// uses-cert: stamp GOLD 6EDE-EF0A-A6E1-4CDA
TEST_F(AnalogEndpointTest, OffPowersTheDomainDown)
{
    const auto response = post(routes.off);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kOffBody);
    EXPECT_EQ(fakes.control.calls.offs, 1U);
    EXPECT_EQ(fakes.control.calls.ons, 0U);
    EXPECT_EQ(fakes.gate.asked, commands::CommandId::AnalogOff);
}

// uses-cert: stamp GOLD 255B-AA9D-86BB-8B7C
TEST_F(AnalogEndpointTest, AutoOnStoresThePreferenceAndSwitchesNothing)
{
    const auto response = post(routes.autoOn);

    EXPECT_EQ(response.body, kOnBody);
    EXPECT_EQ(fakes.store.value, power::AutoPreference::On);
    EXPECT_EQ(fakes.control.calls.ons, 0U);
    EXPECT_EQ(fakes.gate.asked, commands::CommandId::AnalogAutoOn);
}

// uses-cert: stamp GOLD 2A74-709A-5827-688A
TEST_F(AnalogEndpointTest, AutoOffStoresThePreference)
{
    fakes.store.value = power::AutoPreference::On;

    const auto response = post(routes.autoOff);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kOffBody);
    EXPECT_EQ(fakes.store.value, power::AutoPreference::Off);
    EXPECT_EQ(fakes.gate.asked, commands::CommandId::AnalogAutoOff);
}

// uses-cert: stamp GOLD F6AC-3569-4C27-F825
TEST_F(AnalogEndpointTest, TheBodyIsNotRead)
{
    EXPECT_EQ(post(routes.on, "not json").body, kOnBody);
}

// uses-cert: stamp GOLD 1EF3-AEA9-B964-1386
TEST_F(AnalogEndpointTest, EveryErrorOfTheControlHasItsAnswer)
{
    for (const ErrorRow& row : kErrorRows) {
        fakes.control.failure = row.error;

        const auto response = post(routes.on);

        EXPECT_EQ(response.status, row.status) << response.body;
        EXPECT_EQ(response.body, row.body);
    }
}

// uses-cert: stamp GOLD F357-84A2-A248-6CB1
TEST_F(AnalogEndpointTest, EveryErrorOfTheStoreHasItsAnswer)
{
    for (const ErrorRow& row : kErrorRows) {
        fakes.store.failure = row.error;

        const auto response = post(routes.autoOn);

        EXPECT_EQ(response.status, row.status) << response.body;
        EXPECT_EQ(response.body, row.body);
    }
}

// uses-cert: stamp GOLD AE9E-A12F-2DA6-CFE3
TEST_F(AnalogEndpointTest, ARefusedCommandReachesNoPort)
{
    fakes.gate.answer = commands::Verdict::Denied;

    for (boot::IEndpoint* endpoint : all()) {
        api_test::expectForbidden(post(*endpoint));
    }
    expectUntouched();
}

// uses-cert: stamp GOLD 6E62-4B5F-489E-67C6
TEST_F(AnalogEndpointTest, GetAndPutAreNotServed)
{
    for (boot::IEndpoint* endpoint : all()) {
        api_test::expectNotServed(*endpoint, HttpMethod::Get);
        api_test::expectNotServed(*endpoint, HttpMethod::Put);
    }
    expectUntouched();
}

}  // namespace
