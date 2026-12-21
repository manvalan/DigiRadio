// uses-cert: stamp-file GOLD A1A4-D5F3-5F6C-CDBC
/// @file
/// mDNS responder that keeps what it was asked, and fails when scripted.
#pragma once

#include <cstdint>
#include <expected>
#include <string>

#include "boot_shell/esp_values.hpp"
#include "net_shell/mdns_api.hpp"

namespace net_shell_test {

/// Codes the calls answer, when not the success code.
// uses-cert: stamp GOLD B04B-A4E7-3344-2F94
struct MdnsFaults {
    boot_shell::EspCode init = boot_shell::kEspOk;
    boot_shell::EspCode hostname = boot_shell::kEspOk;
    boot_shell::EspCode service = boot_shell::kEspOk;
};

/// A published service, copied out of the call.
// uses-cert: stamp GOLD DE6B-DE3A-AC0C-DECD
struct PublishedService {
    std::string instance;
    std::string type;
    std::string proto;
    std::uint16_t port = 0;
};

/// What the responder holds after the successful calls.
// uses-cert: stamp GOLD 6EC0-D60C-7CD1-7A2E
struct MdnsState {
    std::string hostname;
    PublishedService service;
    int hostnameSets = 0;
    int serviceAdds = 0;
};

// uses-cert: stamp GOLD FA73-C3BC-AEF6-0E2F
class FakeMdnsApi final : public net_shell::IMdnsApi {
public:
    MdnsFaults faults;
    MdnsState state;

    // uses-cert: stamp GOLD FEED-A032-DBF8-03BE
    [[nodiscard]] boot_shell::EspResult<void> init() override
    {
        return statusOf(faults.init);
    }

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

    // uses-cert: stamp GOLD 4453-6BEA-CBEC-67BF
    [[nodiscard]] boot_shell::EspResult<void> addService(
        const net_shell::MdnsService& service) override
    {
        if (faults.service == boot_shell::kEspOk) {
            state.service = {service.instance, service.type, service.proto,
                             service.port};
            ++state.serviceAdds;
        }
        return statusOf(faults.service);
    }

private:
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
