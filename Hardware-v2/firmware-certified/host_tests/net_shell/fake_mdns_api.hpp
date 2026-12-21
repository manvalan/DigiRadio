// uses-cert: stamp-file GOLD 0B7A-D01E-27C5-C71B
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
// uses-cert: stamp GOLD 3BBF-81AD-1C47-0B32
struct MdnsFaults {
    /// Answer of init.
    boot_shell::EspCode init = boot_shell::kEspOk;
    /// Answer of setHostname.
    boot_shell::EspCode hostname = boot_shell::kEspOk;
    /// Answer of addService for a service not yet published.
    boot_shell::EspCode service = boot_shell::kEspOk;
};

/// A published service, copied out of the call.
// uses-cert: stamp GOLD 0E8F-8E34-4DD4-9CEF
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
// uses-cert: stamp GOLD 6596-2725-B610-0C1C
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
// uses-cert: stamp GOLD 140C-0B21-450D-B8DC
class FakeMdnsApi final : public net_shell::IMdnsApi {
public:
    /// Scripted answers.
    MdnsFaults faults;
    /// What was published.
    MdnsState state;

    /// Answers the scripted code; refuses to start a second time.
    // uses-cert: stamp GOLD 2981-DACC-6A03-780B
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
    // uses-cert: stamp GOLD AC8A-0167-01FB-E698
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
    // uses-cert: stamp GOLD 8812-8FE4-3C59-4EA3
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
    // uses-cert: stamp GOLD D9FC-76F1-4F65-2279
    [[nodiscard]] bool holds(const net_shell::MdnsService& service) const
    {
        return state.serviceAdds > 0 &&
               state.service.instance == service.instance &&
               state.service.type == service.type &&
               state.service.proto == service.proto;
    }

    // uses-cert: stamp GOLD A71D-65F3-6478-6B93
    static boot_shell::EspResult<void> statusOf(boot_shell::EspCode code)
    {
        if (code != boot_shell::kEspOk) {
            return std::unexpected(code);
        }
        return {};
    }
};

}  // namespace net_shell_test
