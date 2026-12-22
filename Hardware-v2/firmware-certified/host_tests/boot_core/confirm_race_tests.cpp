// uses-cert: stamp-file GOLD 22D8-2E5F-3DC8-E79E
/// @file
/// Host test of the confirm cycle against the consent route on two threads:
/// the image is never confirmed unless the consent read Granted still holds.

#include <atomic>
#include <cstddef>
#include <expected>
#include <thread>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/consent_endpoint.hpp"
#include "boot/health_report.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// Control whose confirmation lasts long enough to be raced, and which
/// counts the confirmations made while the consent did not hold.
// uses-cert: stamp GOLD 2BCC-4B51-1491-255A
class SlowControl final : public fakes::FakeBootControl {
public:
    /// Watches the consent and the withdrawals answered by the route.
    // uses-cert: stamp GOLD 7827-375D-FE40-11BA
    SlowControl(fakes::CallLog& log, fakes::FakeConfirmation& conditions,
                const std::atomic<std::size_t>& withdrawals) noexcept
        : fakes::FakeBootControl(log),
          conditions_(conditions),
          withdrawals_(withdrawals)
    {
    }

    /// Waits, then confirms; the image reads Valid from here on.
    // uses-cert: stamp GOLD 88E0-4DE6-14A2-A2C8
    std::expected<void, boot::BootError> confirmRunning() override
    {
        const std::size_t before = withdrawals_;
        std::this_thread::sleep_for(boot_test::kRaceWindow);
        const bool held =
            conditions_.consent.consent() == boot::ConfirmConsent::Granted
            && before == withdrawals_;
        broken_ += held ? 0 : 1;
        ++confirms_;
        conditions_.image.setState(boot::BootImageState::Valid);
        return fakes::FakeBootControl::confirmRunning();
    }

    /// Confirmations asked.
    // uses-cert: stamp GOLD 1ADB-F12F-38BD-288A
    [[nodiscard]] std::size_t confirms() const noexcept { return confirms_; }

    /// Confirmations made without the consent they were decided on.
    // uses-cert: stamp GOLD CBAD-4561-023B-CAB2
    [[nodiscard]] std::size_t broken() const noexcept { return broken_; }

private:
    fakes::FakeConfirmation& conditions_;
    const std::atomic<std::size_t>& withdrawals_;
    std::size_t confirms_ = 0;
    std::size_t broken_ = 0;
};

/// One matured board: its cycle on this thread, its consent route on another.
// uses-cert: stamp GOLD 9562-87A5-8178-CACB
class RacedBoard {
public:
    /// Every check passed and the analog domain on since the boot.
    // uses-cert: stamp GOLD 3380-663A-F3A1-45EA
    RacedBoard()
    {
        boot::HealthReport report{};
        report.snapshot =
            boot::HealthSnapshot{at(boot_test::kOneHourMs), true, true, false,
                                 boot::HistoryHealth::Ok};
        health_.setReport(report);
        selfTest_.setReport(fixtures::passedReport());
        conditions_.stability.record(boot::StableWrite::Recorded);
        conditions_.analog.powerOn();
        conditions_.window.observe(boot::sampleOf(conditions_.analog),
                                   at(core::Delay<core::ms>{0}));
    }

    /// Steps until the image is confirmed, while the route is alternated.
    // uses-cert: stamp GOLD 6330-E3C8-CE8D-0EB1
    void race()
    {
        std::jthread route{[this](std::stop_token stop) { alternate(stop); }};
        while (control_.confirms() == 0) {
            static_cast<void>(cycle_.step(at(boot_test::kOneHourMs)));
            std::this_thread::yield();
        }
    }

    /// Confirmations made without the consent they were decided on.
    // uses-cert: stamp GOLD 5EA1-DBFD-1A8E-9DC5
    [[nodiscard]] std::size_t broken() const noexcept
    {
        return control_.broken();
    }

private:
    /// Gives and takes back the consent until asked to stop.
    // uses-cert: stamp GOLD 2E9A-D094-A6A0-735F
    void alternate(const std::stop_token& stop)
    {
        boot::ConsentEndpoint endpoint{conditions_.consent,
                                       conditions_.progress};
        while (!stop.stop_requested()) {
            post(endpoint, "granted");
            std::this_thread::sleep_for(boot_test::kRacePostPause);
            if (post(endpoint, "withheld") == boot::HttpStatus::Ok) {
                ++withdrawals_;
            }
        }
    }

    /// The status of one POST on the consent route.
    // uses-cert: stamp GOLD 1D76-79D8-A6AA-2183
    static boot::HttpStatus post(boot::ConsentEndpoint& endpoint,
                                 const char* body)
    {
        return endpoint
            .handle(boot::HttpRequest{boot::HttpMethod::Post,
                                      boot::kConfirmConsentPath, body})
            .status;
    }

    fakes::CallLog log_;
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeConfirmation conditions_;
    std::atomic<std::size_t> withdrawals_ = 0;
    SlowControl control_{log_, conditions_, withdrawals_};
    boot::ConfirmCycle cycle_{
        boot::ConfirmSources{health_, selfTest_, control_,
                             conditions_.conditions()},
        boot::kConfirmAnalogWindow};
};

}  // namespace

/// A withdrawal that arrives during the confirmation step waits for its end:
/// no confirmation is ever made against an answered withdrawal.
// uses-cert: stamp GOLD 76C1-876D-6E36-CC52
TEST(ConfirmRace, NoConfirmationWithoutTheConsentItWasDecidedOn)
{
    for (std::size_t round = 0; round < boot_test::kRaceRounds; ++round) {
        RacedBoard board;
        board.race();
        ASSERT_EQ(board.broken(), 0U) << "round " << round;
    }
}
