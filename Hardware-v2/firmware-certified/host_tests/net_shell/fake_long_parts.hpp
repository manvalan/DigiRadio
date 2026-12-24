// uses-cert: stamp-file GOLD 197C-0E22-1FEF-7ACA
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
// uses-cert: stamp GOLD 14E3-578A-AE87-ECBD
class FakeDeferredExchange final : public boot_shell::IDeferredExchange {
public:
    /// Signals the semaphore when released.
    // uses-cert: stamp GOLD 7C0D-9218-AE2E-746A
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
    // uses-cert: stamp GOLD 8846-4F34-441D-B4F3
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
    // uses-cert: stamp GOLD 200E-731A-4711-6F2E
    void release() noexcept override
    {
        ++releases;
        released_.release();
    }

private:
    /// Keeps the answer that was sent.
    // uses-cert: stamp GOLD 3732-1785-7340-5432
    void keep(const boot::HttpResponse& response) { answer = response; }

    std::counting_semaphore<>& released_;
    Client client_;
};

/// Holds every request it is given, unless told to fail.
// uses-cert: stamp GOLD 0B90-344C-3D03-5ECD
class FakeDeferringApi final : public boot_shell::IDeferringApi {
public:
    /// The next requests can not be held.
    bool failing = false;

    /// Where the clients of the next requests are.
    Client client = Client::Connected;

    /// The held requests, in order.
    std::deque<FakeDeferredExchange> held;

    /// Holds one more request.
    // uses-cert: stamp GOLD 4AD8-8D37-AA97-8BBB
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
    // uses-cert: stamp GOLD 7E6A-D617-02A4-C972
    void awaitRelease() { released_.acquire(); }

private:
    std::counting_semaphore<> released_{0};
};

/// The signal of the worker on the build machine.
// uses-cert: stamp GOLD C6F6-A77B-8927-EF9D
class FakeWorkSignal final : public net_shell::IWorkSignal {
public:
    /// Raises the signal.
    // uses-cert: stamp GOLD 0C7D-0A68-3DB8-3268
    void raise() override { raised_.release(); }

    /// Waits for a raise.
    // uses-cert: stamp GOLD EEC0-FC7E-DBFB-B3A5
    void wait() override { raised_.acquire(); }

private:
    std::counting_semaphore<> raised_{0};
};

/// Runs until asked to stop.
// uses-cert: stamp GOLD 3DDB-72EC-3DD2-5129
class StoppableRun final : public boot::IRunCondition {
public:
    /// Asks the loop to end.
    // uses-cert: stamp GOLD A690-5627-544F-218C
    void stop() noexcept { stopped_.store(true); }

    /// True until stopped.
    // uses-cert: stamp GOLD C979-8EC9-AD39-A658
    [[nodiscard]] bool keepRunning() const override
    {
        return !stopped_.load();
    }

private:
    std::atomic<bool> stopped_ = false;
};

/// A port that answers Timeout when the deadline is shorter than the time
/// its operation needs.
// uses-cert: stamp GOLD 6349-64A6-F551-8CA9
struct SlowPort {
    /// Time the operation needs.
    core::Delay<core::ms> needs{0};

    /// Runs the operation within the deadline.
    // uses-cert: stamp GOLD 0EA7-D3C5-BBF7-ECD8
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
// uses-cert: stamp GOLD D4E8-002A-EE0C-E40F
class FakeLongEndpoint final : public api::ILongEndpoint {
public:
    /// What refusal() answers.
    std::optional<boot::HttpResponse> refused;

    /// The port of the operation.
    SlowPort port;

    /// The chosen refusal.
    // uses-cert: stamp GOLD 6ACC-965B-59CE-0A64
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& /*request*/) const override
    {
        return refused;
    }

    /// Scans; a scan done answers with the body of the request.
    // uses-cert: stamp GOLD 6D80-275B-E790-B1F9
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
// uses-cert: stamp GOLD 6D53-B99E-CC46-EEDA
class InlineWorker final : public net_shell::ILongWorker {
public:
    /// Works taken.
    std::size_t works = 0;

    /// Completes the work, answers it and releases its request.
    // uses-cert: stamp GOLD 75F5-6F67-D3CB-C84A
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
