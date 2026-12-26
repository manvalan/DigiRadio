// uses-cert: stamp-file GOLD C92D-A68C-B091-ED09
/// @file
/// The fixture of the tests of the consent from the release site: the real
/// cycle over a healthy board on trial.
#pragma once

#include <cstddef>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"
#include "fake_confirmation.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace site_consent_test {

using test_time::at;

/// State of the network of the fake board.
enum class Network { Down, Up };

/// Health of a working board at one hour, over the given network.
// uses-cert: stamp GOLD B2D9-6B99-1A2B-9894
boot::HealthReport hourlyHealth(Network network)
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{
        at(boot_test::kOneHourMs), network == Network::Up, true, false,
        boot::HistoryHealth::Ok};
    return report;
}

/// Fixture: the real cycle over a healthy board on trial, with the analog
/// domain on since the boot and no consent.
// uses-cert: stamp GOLD 76C9-9482-76D2-E9BC
class SiteConsentTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD AAA6-2F84-A2DC-6F26
    SiteConsentTest()
    {
        health_.setReport(hourlyHealth(Network::Up));
        selfTest_.setReport(fixtures::passedReport());
        board_.stability.record(boot::StableWrite::Recorded);
        board_.analog.powerOn();
        board_.window.observe(boot::sampleOf(board_.analog),
                              at(core::Delay<core::ms>{0}));
    }

    /// One step of the cycle at one hour.
    // uses-cert: stamp GOLD 3198-640C-C614-F698
    void step()
    {
        static_cast<void>(cycle_.step(at(boot_test::kOneHourMs)));
    }

    /// Many steps at one hour.
    // uses-cert: stamp GOLD CEDF-361D-E566-9C5C
    void stepOften()
    {
        for (std::size_t tick = 0; tick < boot_test::kRaceRounds; ++tick) {
            step();
        }
    }

    /// Confirmations asked of the boot control.
    // uses-cert: stamp GOLD 74BC-F26F-B5BC-ACD2
    [[nodiscard]] std::size_t confirmations() const
    {
        return log_.countOf("control.confirm");
    }

    fakes::CallLog log_;
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeBootControl control_{log_};
    fakes::FakeConfirmation board_;
    boot::ConfirmCycle cycle_{
        boot::ConfirmSources{health_, selfTest_, control_,
                             board_.conditions(), board_.switchNote},
        boot::kConfirmAnalogWindow};
};

}  // namespace site_consent_test
