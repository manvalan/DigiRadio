// uses-cert: stamp-file GOLD 0073-8ED7-F345-6F77
/// @file
/// Implementation of the fake NVS seam of the boot-shell tests.
#include "fake_esp_nvs_api.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell_test {

// uses-cert: stamp GOLD 1C6A-4E8E-6147-4DAC
boot_shell::EspResult<void> FakeEspNvsApi::initialize()
{
    return boot_shell::statusOf(state.faults.init);
}

// uses-cert: stamp GOLD 258F-F5DF-D591-3BCF
boot_shell::EspResult<boot_shell::NvsSessionId> FakeEspNvsApi::open(
    const char* name, boot_shell::NvsAccess access)
{
    if (access == boot_shell::NvsAccess::ReadWrite) {
        ++state.writes;
    }
    if (state.faults.open != boot_shell::kEspOk) {
        return std::unexpected(state.faults.open);
    }
    state.openedNamespaces.emplace_back(name);
    const auto session =
        static_cast<boot_shell::NvsSessionId>(state.openedNamespaces.size());
    state.openSessions.emplace(session, std::string(name));
    return session;
}

// uses-cert: stamp GOLD 2707-CB6D-0060-7692
void FakeEspNvsApi::close(boot_shell::NvsSessionId session)
{
    state.openSessions.erase(session);
    ++state.closes;
}

// uses-cert: stamp GOLD B25D-CD82-4CB8-CD5E
boot_shell::EspResult<std::uint8_t> FakeEspNvsApi::getU8(
    boot_shell::NvsSessionId session, const char* key)
{
    if (state.faults.get != boot_shell::kEspOk) {
        return std::unexpected(state.faults.get);
    }
    const auto found = state.stored.find(keyOf(session, key));
    if (found == state.stored.end()) {
        return std::unexpected(boot_shell::kEspErrNvsNotFound);
    }
    return found->second;
}

// uses-cert: stamp GOLD DF7F-F5AF-5164-2AAA
boot_shell::EspResult<std::size_t> FakeEspNvsApi::getString(
    boot_shell::NvsSessionId session, const char* key,
    std::span<char> buffer)
{
    if (state.faults.get != boot_shell::kEspOk) {
        return std::unexpected(state.faults.get);
    }
    const auto found = state.texts.find(keyOf(session, key));
    if (found == state.texts.end()) {
        return std::unexpected(boot_shell::kEspErrNvsNotFound);
    }
    const std::size_t needed = found->second.size() + 1;
    if (needed > buffer.size()) {
        return std::unexpected(boot_shell::kEspErrNvsInvalidLength);
    }
    found->second.copy(buffer.data(), found->second.size());
    buffer[found->second.size()] = '\0';
    return needed;
}

// uses-cert: stamp GOLD D4DE-520B-A774-4EF5
boot_shell::EspResult<void> FakeEspNvsApi::setU8(
    boot_shell::NvsSessionId session, const char* key, std::uint8_t value)
{
    ++state.writes;
    if (state.faults.set != boot_shell::kEspOk) {
        return std::unexpected(state.faults.set);
    }
    state.stored[keyOf(session, key)] = value;
    return {};
}

// uses-cert: stamp GOLD CE2C-949B-5E40-6D94
boot_shell::EspResult<void> FakeEspNvsApi::commit(
    boot_shell::NvsSessionId session)
{
    static_cast<void>(session);
    ++state.writes;
    return boot_shell::statusOf(state.faults.commit);
}

// uses-cert: stamp GOLD BDD8-4232-3807-4A11
std::string FakeEspNvsApi::keyOf(boot_shell::NvsSessionId session,
                                 const char* key) const
{
    const auto open = state.openSessions.find(session);
    const std::string name =
        open == state.openSessions.end() ? std::string() : open->second;
    return name + "/" + key;
}

}  // namespace boot_shell_test
