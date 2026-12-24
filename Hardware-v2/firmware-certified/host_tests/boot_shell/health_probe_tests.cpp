// uses-cert: stamp-file GOLD C1EB-A979-CCCC-6F4A
/// @file
/// Tests of HealthProbe: the loopback GET that proves HTTP answers, and the
/// proof that reading health never confirms, rejects or restarts the board.
#include <gtest/gtest.h>

#include <cstddef>

#include "boot/http_constants.hpp"
#include "boot/http_types.hpp"
#include "boot/ota_endpoint.hpp"
#include "../boot_core/fake_update_power.hpp"
#include "boot/self_test_report.hpp"
#include "boot_shell/health_probe.hpp"
#include "boot_shell/http_server.hpp"
#include "boot_shell/idf_ota_sink.hpp"
#include "fake_boot_parts.hpp"
#include "board_rigs.hpp"
#include "fake_esp_http_api.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::CheckResult;
using boot_shell_test::FakeBootControl;
using boot_shell_test::FakeEndpoint;
using boot_shell_test::FakeEspHttpApi;

/// Fixture: a running server over the fake HTTP seam, and the probe on it.
// uses-cert: stamp GOLD FF99-7235-2E1E-7B85
class HealthProbeFixture : public boot_shell_test::OtaFixture {
protected:
    /// Starts the server and expects success.
    // uses-cert: stamp GOLD 72DA-64C8-0BB6-1BBD
    void startServer()
    {
        ASSERT_TRUE(server_.start().has_value());
    }

    FakeEspHttpApi http_;
    boot_shell_test::RouteFakes routes_;
    FakeBootControl control_;
    boot_shell::IdfOtaSink sink_{ota_, table_};
    fakes::FakeUpdatePower power_;
    boot::OtaEndpoint upload_{table_, sink_, control_, power_};
    boot_shell::HttpServer server_{
        http_, boot_shell::ServerEndpoints{
            routes_.health, routes_.recovery, upload_, routes_.maintenance,
            boot_shell_test::kMaintenancePath, routes_.consent}};

    /// Runs one loopback probe of the running server.
    // uses-cert: stamp GOLD C16D-DD48-DD6A-3B19
    [[nodiscard]] CheckResult probeNow() const
    {
        return boot_shell::HealthProbe(http_).probe();
    }
};

}  // namespace

// uses-cert: stamp GOLD 555F-E59E-9B1C-B2C4
TEST_F(HealthProbeFixture, PassedWhenTheHealthRouteAnswersOk)
{
    startServer();

    EXPECT_EQ(probeNow(), CheckResult::Passed);
}

// uses-cert: stamp GOLD 9405-B9A2-2D9B-5F39
TEST_F(HealthProbeFixture, FailedWhenTheServerIsNotListening)
{
    EXPECT_EQ(probeNow(), CheckResult::Failed);
}

// uses-cert: stamp GOLD 8FF5-DC7C-9899-83A5
TEST_F(HealthProbeFixture, FailedWhenTheHealthRouteAnswersAnError)
{
    startServer();
    routes_.health.status = boot::HttpStatus::InternalError;

    EXPECT_EQ(probeNow(), CheckResult::Failed);
}

// uses-cert: stamp GOLD 44A3-FEC3-0ED3-6AC3
TEST_F(HealthProbeFixture, RepeatedHealthReadsNeverConfirmOrRestart)
{
    startServer();

    for (std::size_t read = 0; read < boot_shell_test::kRepeatedProbes;
         ++read) {
        ASSERT_EQ(probeNow(), CheckResult::Passed);
    }

    EXPECT_EQ(control_.confirms, 0);
    EXPECT_EQ(control_.rejects, 0);
    EXPECT_EQ(control_.selects, 0);
    EXPECT_EQ(control_.restarts, 0);
}
