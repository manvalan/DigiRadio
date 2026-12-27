// uses-cert: stamp-file GOLD EBC2-A54F-7CCC-D2A8
/// @file
/// A protocomm seam that records the order of the calls, refuses the steps
/// the test names and says whether the host has synchronised.
#pragma once

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "ble_shell/protocomm_api.hpp"

namespace ble_shell_test {

/// What the fake saw, and what the test makes it answer.
// uses-cert: stamp GOLD 0A86-CCB1-5313-7EF2
struct ProtocommLog {
    /// Every call that changes something, in order.
    std::vector<std::string> calls;
    /// The bindings of the command endpoints, by name.
    std::map<std::string, ble_shell::EndpointBinding*> endpoints;
    /// The calls that refuse.
    std::set<std::string> refused;
    /// Whether the host has found its controller.
    bool synced = false;
    /// Length of the verifier of the last security setting.
    std::size_t verifierBytes = 0;

    /// How many times the call was made.
    // uses-cert: stamp GOLD 7C0C-14B6-5596-37B1
    [[nodiscard]] auto countOf(const std::string& call) const
    {
        return std::ranges::count(calls, call);
    }

    /// Takes a call and answers it.
    // uses-cert: stamp GOLD B0A4-E534-7FEF-6C04
    ble_shell::StepResult record(const std::string& call)
    {
        calls.push_back(call);
        return refused.contains(call) ? ble_shell::StepResult::Refused
                                      : ble_shell::StepResult::Done;
    }
};

/// Fake of the seam.
// uses-cert: stamp GOLD 67B5-FC9E-9F8E-B093
class FakeProtocommApi final : public ble_shell::IProtocommApi {
public:
    /// Writes what it saw in the log, which must outlive the fake.
    // uses-cert: stamp GOLD 0780-001B-BFAB-0028
    explicit FakeProtocommApi(ProtocommLog& log) : log_(log) {}

    /// Records the call.
    // uses-cert: stamp GOLD B7FB-6C10-34D9-CFAE
    void create() override { static_cast<void>(log_.record("create")); }

    /// Whether the creation was not refused.
    // uses-cert: stamp GOLD 8451-F7A2-72DC-61EB
    bool created() const override { return !log_.refused.contains("create"); }

    /// Records the call.
    // uses-cert: stamp GOLD 1486-AB7A-11B7-8335
    ble_shell::StepResult startBle() override
    {
        return log_.record("startBle");
    }

    /// Records the call.
    // uses-cert: stamp GOLD 4433-01D6-7E1D-2C0B
    ble_shell::StepResult setVersion() override
    {
        return log_.record("setVersion");
    }

    /// Records the call.
    // uses-cert: stamp GOLD EC93-E5D6-8AAB-6F37
    ble_shell::StepResult setSecurity(const ble_shell::SrpKeys& keys) override
    {
        log_.verifierBytes = keys.verifier.size();
        return log_.record("setSecurity");
    }

    /// Records the call and keeps the binding.
    // uses-cert: stamp GOLD 3023-F358-6FC0-F8F8
    ble_shell::StepResult addEndpoint(
        const char* name, ble_shell::EndpointBinding& binding) override
    {
        log_.endpoints[name] = &binding;
        return log_.record("addEndpoint." + std::string(name));
    }

    /// Records the call.
    // uses-cert: stamp GOLD 9C12-4503-6510-47DB
    ble_shell::StepResult registerSessionHandler(
        ble_maint::SessionGate& gate) override
    {
        static_cast<void>(gate);
        return log_.record("register");
    }

    /// Records the call.
    // uses-cert: stamp GOLD A2FF-054E-1307-BBC0
    ble_shell::StepResult unregisterSessionHandler() override
    {
        return log_.record("unregister");
    }

    /// Records the call.
    // uses-cert: stamp GOLD 7E0D-A27C-F8DC-951A
    ble_shell::StepResult stopBle() override { return log_.record("stopBle"); }

    /// Records the call.
    // uses-cert: stamp GOLD B71E-46CE-EF33-2DA4
    void destroy() override { log_.calls.emplace_back("destroy"); }

    /// Whether the test says the host has synchronised.
    // uses-cert: stamp GOLD AE7B-191F-34E1-803C
    bool hostSynced() const override { return log_.synced; }

private:
    ProtocommLog& log_;
};

}  // namespace ble_shell_test
