// uses-cert: stamp-file GOLD 9431-3A04-F0A6-8687
/// @file
/// Fakes of the long route and worker tests: the held requests, the signal,
/// the stop condition and the endpoint.
#pragma once

#include <atomic>
#include <deque>
#include <expected>
#include <optional>
#include <semaphore>

#include "api/endpoint_answers.hpp"
#include "api/long_constants.hpp"
#include "api/long_endpoint.hpp"
#include "boot/run_condition.hpp"
#include "boot_shell/deferred_exchange.hpp"
#include "net_shell/long_worker.hpp"
#include "net_shell/work_signal.hpp"

namespace net_shell_test {

/// Whether the client of a held request is still there.
enum class Client { Connected, Gone };

/// One held request: its answer and how often it was released.
// uses-cert: stamp GOLD 688B-7C79-C443-CB7F
class FakeDeferredExchange final : public boot_shell::IDeferredExchange {
public:
    /// Signals the semaphore when released.
    // uses-cert: stamp GOLD FF7C-3819-18D1-57A4
    FakeDeferredExchange(std::counting_semaphore<>& released,
                         Client client) noexcept
        : released_(released), client_(client)
    {
    }

    /// The answer that reached the client.
    std::optional<boot::HttpResponse> answer;

    /// Calls of release().
    int releases = 0;

    /// Keeps the answer; fails, keeping nothing, when the client has gone.
    // uses-cert: stamp GOLD 9F1D-F83D-9D83-B334
    [[nodiscard]] boot_shell::EspResult<void> reply(
        const boot::HttpResponse& response) override
    {
        if (client_ == Client::Gone) {
            return std::unexpected(boot_shell::kEspFail);
        }
        keep(response);
        return {};
    }

    /// Counts the release.
    // uses-cert: stamp GOLD 17AF-52F1-7F3E-7DE2
    void release() noexcept override
    {
        ++releases;
        released_.release();
    }

private:
    /// Keeps the answer that was sent.
    // uses-cert: stamp GOLD FFBF-997D-0B85-8D33
    void keep(const boot::HttpResponse& response) { answer = response; }

    std::counting_semaphore<>& released_;
    Client client_;
};

/// Holds every request it is given, unless told to fail.
// uses-cert: stamp GOLD 8A72-3917-F63A-B4CA
class FakeDeferringApi final : public boot_shell::IDeferringApi {
public:
    /// The next requests can not be held.
    bool failing = false;

    /// Where the clients of the next requests are.
    Client client = Client::Connected;

    /// The held requests, in order.
    std::deque<FakeDeferredExchange> held;

    /// Holds one more request.
    // uses-cert: stamp GOLD 0E73-2E25-7D31-85E8
    [[nodiscard]] boot_shell::EspResult<boot_shell::IDeferredExchange*> defer(
        boot_shell::IEspHttpExchange& /*exchange*/) override
    {
        if (failing) {
            return std::unexpected(boot_shell::kEspFail);
        }
        return &held.emplace_back(released_, client);
    }

    /// Waits until one more request has been released. What was written to
    /// it before is then safe to read.
    // uses-cert: stamp GOLD 9396-59CC-17C8-7C02
    void awaitRelease() { released_.acquire(); }

private:
    std::counting_semaphore<> released_{0};
};

/// The signal of the worker on the build machine.
// uses-cert: stamp GOLD F0DC-D6A2-0FE4-C40E
class FakeWorkSignal final : public net_shell::IWorkSignal {
public:
    /// Raises the signal.
    // uses-cert: stamp GOLD 1963-A464-D7D8-9341
    void raise() override { raised_.release(); }

    /// Waits for a raise.
    // uses-cert: stamp GOLD 34D6-5CAE-026E-A801
    void wait() override { raised_.acquire(); }

private:
    std::counting_semaphore<> raised_{0};
};

/// Runs until asked to stop.
// uses-cert: stamp GOLD 14AC-8322-14FA-4192
class StoppableRun final : public boot::IRunCondition {
public:
    /// Asks the loop to end.
    // uses-cert: stamp GOLD 43E0-1D43-896C-6533
    void stop() noexcept { stopped_.store(true); }

    /// True until stopped.
    // uses-cert: stamp GOLD A86B-388E-BD3C-1928
    [[nodiscard]] bool keepRunning() const override
    {
        return !stopped_.load();
    }

private:
    std::atomic<bool> stopped_ = false;
};

/// A port that answers Timeout when the deadline is shorter than the time
/// its operation needs.
// uses-cert: stamp GOLD 3306-9D7C-A56D-05AD
struct SlowPort {
    /// Time the operation needs.
    core::Delay<core::ms> needs{0};

    /// Runs the operation within the deadline.
    // uses-cert: stamp GOLD 76E1-8DA3-F884-BC8B
    [[nodiscard]] std::expected<void, api::PortFailure> scan(
        core::Delay<core::ms> deadline) const
    {
        if (needs > deadline) {
            return std::unexpected(api::PortFailure::Timeout);
        }
        return {};
    }
};

/// A long endpoint over the slow port, as the scan endpoints will be.
// uses-cert: stamp GOLD 6AC3-B0B2-0EC2-85A0
class FakeLongEndpoint final : public api::ILongEndpoint {
public:
    /// What refusal() answers.
    std::optional<boot::HttpResponse> refused;

    /// The port of the operation.
    SlowPort port;

    /// The chosen refusal.
    // uses-cert: stamp GOLD D523-A7B9-77F8-1542
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& /*request*/) const override
    {
        return refused;
    }

    /// Scans; a scan done answers with the body of the request.
    // uses-cert: stamp GOLD 6B3C-B21C-A8AE-867A
    [[nodiscard]] boot::HttpResponse complete(
        const boot::HttpRequest& request) override
    {
        const auto done = port.scan(api::kWifiScanDeadline);
        if (!done) {
            return api::portFailureResponse(api::PortDomain::Audio,
                                            done.error());
        }
        return api::okResponse(request.body);
    }
};

/// A worker that completes every work before submit() returns.
// uses-cert: stamp GOLD D764-FE0F-2A56-493A
class InlineWorker final : public net_shell::ILongWorker {
public:
    /// Works taken.
    std::size_t works = 0;

    /// Completes the work, answers it and releases its request.
    // uses-cert: stamp GOLD 7E90-EC8C-F430-D1F4
    [[nodiscard]] std::expected<void, api::PortFailure> submit(
        const net_shell::LongWork& work) override
    {
        ++works;
        static_cast<void>(
            work.exchange.reply(work.endpoint.complete(work.request)));
        work.exchange.release();
        return {};
    }
};

}  // namespace net_shell_test
