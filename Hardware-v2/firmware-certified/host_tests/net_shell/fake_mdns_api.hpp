// uses-cert: stamp-file GOLD 3ACF-09EE-1C7F-C4A2
/// @file
/// mDNS responder that keeps what it was asked, and fails when scripted.
#pragma once

#include <cstdint>
#include <expected>
#include <string>

#include "boot_shell/esp_values.hpp"
#include "net_shell/mdns_api.hpp"
#include "net_shell_test_constants.hpp"

namespace net_shell_test {

/// Codes the calls answer, when not the success code.
// uses-cert: stamp GOLD 2412-CB3B-DFEB-1B37
struct MdnsFaults {
    /// Answer of init.
    boot_shell::EspCode init = boot_shell::kEspOk;
    /// Answer of setHostname.
    boot_shell::EspCode hostname = boot_shell::kEspOk;
    /// Answer of addService for a service not yet published.
    boot_shell::EspCode service = boot_shell::kEspOk;
};

/// A published service, copied out of the call.
// uses-cert: stamp GOLD A40F-4D35-80FB-0A45
struct PublishedService {
    /// Instance name.
    std::string instance;
    /// Service type.
    std::string type;
    /// Protocol.
    std::string proto;
    /// Port.
    std::uint16_t port = 0;
};

/// What the responder holds after the successful calls.
// uses-cert: stamp GOLD BDF4-0ADE-5A3B-A3AF
struct MdnsState {
    /// Successful init calls.
    int inits = 0;
    /// Last hostname set.
    std::string hostname;
    /// Last service published.
    PublishedService service;
    /// Successful setHostname calls.
    int hostnameSets = 0;
    /// Successful addService calls.
    int serviceAdds = 0;
};

/// Scripted responder that records what was published.
// uses-cert: stamp GOLD 5688-0E16-0B42-69BB
class FakeMdnsApi final : public net_shell::IMdnsApi {
public:
    /// Scripted answers.
    MdnsFaults faults;
    /// What was published.
    MdnsState state;

    /// Answers the scripted code; refuses to start a second time.
    // uses-cert: stamp GOLD 28CB-C0BA-DF73-CC53
    [[nodiscard]] boot_shell::EspResult<void> init() override
    {
        if (state.inits > 0) {
            return statusOf(kMdnsAlreadyStarted);
        }
        if (faults.init == boot_shell::kEspOk) {
            ++state.inits;
        }
        return statusOf(faults.init);
    }

    /// Keeps the name, unless scripted to fail.
    // uses-cert: stamp GOLD D0F8-8C48-8326-70B8
    [[nodiscard]] boot_shell::EspResult<void> setHostname(
        const std::string& hostname) override
    {
        if (faults.hostname == boot_shell::kEspOk) {
            state.hostname = hostname;
            ++state.hostnameSets;
        }
        return statusOf(faults.hostname);
    }

    /// Keeps the service; refuses one published already.
    // uses-cert: stamp GOLD 1807-5E13-BA28-40E7
    [[nodiscard]] boot_shell::EspResult<void> addService(
        const net_shell::MdnsService& service) override
    {
        if (holds(service)) {
            return statusOf(kMdnsServiceExists);
        }
        if (faults.service == boot_shell::kEspOk) {
            state.service = {service.instance, service.type, service.proto,
                             service.port};
            ++state.serviceAdds;
        }
        return statusOf(faults.service);
    }

private:
    /// Whether the service is published already, as the component checks.
    // uses-cert: stamp GOLD 6FA8-8FF9-94AF-7A98
    [[nodiscard]] bool holds(const net_shell::MdnsService& service) const
    {
        return state.serviceAdds > 0 &&
               state.service.instance == service.instance &&
               state.service.type == service.type &&
               state.service.proto == service.proto;
    }

    // uses-cert: stamp GOLD 0251-080B-35A2-065E
    static boot_shell::EspResult<void> statusOf(boot_shell::EspCode code)
    {
        if (code != boot_shell::kEspOk) {
            return std::unexpected(code);
        }
        return {};
    }
};

}  // namespace net_shell_test
