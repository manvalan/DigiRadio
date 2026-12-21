// uses-cert: stamp-file GOLD C515-E95C-CF34-5E36
/// @file
/// Implementation of the fake NVS seam of the boot-shell tests.
#include "fake_esp_nvs_api.hpp"

#include <cstdint>
#include <expected>
#include <string>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell_test {

// uses-cert: stamp GOLD D18B-2D26-EF7E-A265
boot_shell::EspResult<boot_shell::NvsSessionId> FakeEspNvsApi::open(
    const char* name, boot_shell::NvsAccess access)
{
    static_cast<void>(access);
    if (state.faults.open != boot_shell::kEspOk) {
        return std::unexpected(state.faults.open);
    }
    const boot_shell::NvsSessionId session = state.nextSession;
    ++state.nextSession;
    state.openedNamespaces.emplace_back(name);
    state.openSessions.emplace(session, std::string(name));
    return session;
}

// uses-cert: stamp GOLD 3A36-FD97-BE45-226C
void FakeEspNvsApi::close(boot_shell::NvsSessionId session)
{
    state.openSessions.erase(session);
    ++state.closes;
}

// uses-cert: stamp GOLD B024-A671-893E-721A
boot_shell::EspResult<std::uint8_t> FakeEspNvsApi::getU8(
    boot_shell::NvsSessionId session, const char* key)
{
    if (state.faults.get != boot_shell::kEspOk) {
        return std::unexpected(state.faults.get);
    }
    const auto found = state.stored.find(keyOf(session, key));
    if (found == state.stored.end()) {
        return std::unexpected(boot_shell::kEspErrNotFound);
    }
    return found->second;
}

// uses-cert: stamp GOLD 1787-A2E5-5D40-353B
boot_shell::EspResult<void> FakeEspNvsApi::setU8(
    boot_shell::NvsSessionId session, const char* key, std::uint8_t value)
{
    if (state.faults.set != boot_shell::kEspOk) {
        return std::unexpected(state.faults.set);
    }
    state.stored[keyOf(session, key)] = value;
    return {};
}

// uses-cert: stamp GOLD A326-2D0B-2EC8-8168
boot_shell::EspResult<void> FakeEspNvsApi::commit(
    boot_shell::NvsSessionId session)
{
    static_cast<void>(session);
    return boot_shell::statusOf(state.faults.commit);
}

// uses-cert: stamp GOLD A706-F0A1-205E-D269
std::string FakeEspNvsApi::keyOf(boot_shell::NvsSessionId session,
                                 const char* key) const
{
    const auto open = state.openSessions.find(session);
    const std::string name =
        open == state.openSessions.end() ? std::string() : open->second;
    return name + "/" + key;
}

}  // namespace boot_shell_test
