// uses-cert: stamp-file GOLD 3399-661B-B68E-99E3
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
// uses-cert: stamp GOLD 7F0F-68F0-DA3B-0EE6
class HealthProbeFixture : public boot_shell_test::OtaFixture {
protected:
    /// Starts the server and expects success.
    // uses-cert: stamp GOLD B37F-AF81-EC8C-A213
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
    // uses-cert: stamp GOLD 80AB-3647-4742-F130
    [[nodiscard]] CheckResult probeNow() const
    {
        return boot_shell::HealthProbe(http_).probe();
    }
};

}  // namespace

// uses-cert: stamp GOLD FF14-413F-116E-D957
TEST_F(HealthProbeFixture, PassedWhenTheHealthRouteAnswersOk)
{
    startServer();

    EXPECT_EQ(probeNow(), CheckResult::Passed);
}

// uses-cert: stamp GOLD A127-E365-ABCF-6685
TEST_F(HealthProbeFixture, FailedWhenTheServerIsNotListening)
{
    EXPECT_EQ(probeNow(), CheckResult::Failed);
}

// uses-cert: stamp GOLD 7300-ED0D-3098-CFA1
TEST_F(HealthProbeFixture, FailedWhenTheHealthRouteAnswersAnError)
{
    startServer();
    routes_.health.status = boot::HttpStatus::InternalError;

    EXPECT_EQ(probeNow(), CheckResult::Failed);
}

// uses-cert: stamp GOLD B031-801E-5A88-1A26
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
