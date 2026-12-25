// uses-cert: stamp-file GOLD C94C-9285-415A-88CB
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
// uses-cert: stamp GOLD 4AD7-447D-8DF5-0E70
class SlowControl final : public fakes::FakeBootControl {
public:
    /// Watches the consent and the withdrawals answered by the route.
    // uses-cert: stamp GOLD C3F6-3325-65AD-C563
    SlowControl(fakes::CallLog& log, fakes::FakeConfirmation& conditions,
                const std::atomic<std::size_t>& withdrawals) noexcept
        : fakes::FakeBootControl(log),
          conditions_(conditions),
          withdrawals_(withdrawals)
    {
    }

    /// Waits, then confirms; the image reads Valid from here on.
    // uses-cert: stamp GOLD AC8D-34B1-1A59-A5EB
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
    // uses-cert: stamp GOLD E32B-E61D-1945-EF75
    [[nodiscard]] std::size_t confirms() const noexcept { return confirms_; }

    /// Confirmations made without the consent they were decided on.
    // uses-cert: stamp GOLD AF82-9B87-9BDF-809C
    [[nodiscard]] std::size_t broken() const noexcept { return broken_; }

private:
    fakes::FakeConfirmation& conditions_;
    const std::atomic<std::size_t>& withdrawals_;
    std::size_t confirms_ = 0;
    std::size_t broken_ = 0;
};

/// One matured board: its cycle on this thread, its consent route on another.
// uses-cert: stamp GOLD 3CF9-CA3D-E42C-62BD
class RacedBoard {
public:
    /// Every check passed and the analog domain on since the boot.
    // uses-cert: stamp GOLD E8FA-284D-8295-F4E0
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
    // uses-cert: stamp GOLD AB85-DD93-E9F7-3082
    void race()
    {
        std::jthread route{[this](std::stop_token stop) { alternate(stop); }};
        while (control_.confirms() == 0) {
            static_cast<void>(cycle_.step(at(boot_test::kOneHourMs)));
            std::this_thread::yield();
        }
    }

    /// Confirmations made without the consent they were decided on.
    // uses-cert: stamp GOLD 3A35-76B8-0E7B-D519
    [[nodiscard]] std::size_t broken() const noexcept
    {
        return control_.broken();
    }

private:
    /// Gives and takes back the consent until asked to stop.
    // uses-cert: stamp GOLD 217E-6C77-B119-5177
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
    // uses-cert: stamp GOLD C9E2-E90C-C8E3-80D2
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
                             conditions_.conditions(), conditions_.switchNote},
        boot::kConfirmAnalogWindow};
};

}  // namespace

/// A withdrawal that arrives during the confirmation step waits for its end:
/// no confirmation is ever made against an answered withdrawal.
// uses-cert: stamp GOLD 9FE6-4F73-C06F-174C
TEST(ConfirmRace, NoConfirmationWithoutTheConsentItWasDecidedOn)
{
    for (std::size_t round = 0; round < boot_test::kRaceRounds; ++round) {
        RacedBoard board;
        board.race();
        ASSERT_EQ(board.broken(), 0U) << "round " << round;
    }
}
