// uses-cert: stamp-file GOLD DE70-2956-4241-9853
/// @file
/// Implementation of the fake NVS seam of the boot-shell tests.
#include "fake_esp_nvs_api.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell_test {

// uses-cert: stamp GOLD FCC9-4D26-3CE7-35D6
boot_shell::EspResult<void> FakeEspNvsApi::initialize()
{
    return boot_shell::statusOf(state.faults.init);
}

// uses-cert: stamp GOLD B0B4-47C6-D245-6A2F
boot_shell::EspResult<boot_shell::NvsSessionId> FakeEspNvsApi::open(
    const char* name, boot_shell::NvsAccess access)
{
    if (access == boot_shell::NvsAccess::ReadWrite) {
        ++state.counts.writes;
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

// uses-cert: stamp GOLD 72FE-2A1B-28B9-E2E9
void FakeEspNvsApi::close(boot_shell::NvsSessionId session)
{
    state.openSessions.erase(session);
    ++state.counts.closes;
}

// uses-cert: stamp GOLD 7E14-9FFA-D70F-5120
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

// uses-cert: stamp GOLD 9CBD-97BB-6ED6-D830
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

// uses-cert: stamp GOLD AE96-60DA-D6D0-48C4
boot_shell::EspResult<void> FakeEspNvsApi::setU8(
    boot_shell::NvsSessionId session, const char* key, std::uint8_t value)
{
    ++state.counts.writes;
    if (state.faults.set != boot_shell::kEspOk) {
        return std::unexpected(state.faults.set);
    }
    state.stored[keyOf(session, key)] = value;
    return {};
}

// uses-cert: stamp GOLD 50EB-0DC1-192A-44CA
boot_shell::EspResult<std::size_t> FakeEspNvsApi::getBlob(
    boot_shell::NvsSessionId session, const char* key,
    std::span<std::uint8_t> buffer)
{
    if (state.faults.get != boot_shell::kEspOk) {
        return std::unexpected(state.faults.get);
    }
    const auto found = state.blobs.values.find(keyOf(session, key));
    if (found == state.blobs.values.end()) {
        return std::unexpected(boot_shell::kEspErrNvsNotFound);
    }
    if (found->second.size() > buffer.size()) {
        return std::unexpected(boot_shell::kEspErrNvsInvalidLength);
    }
    std::copy(found->second.begin(), found->second.end(), buffer.begin());
    return found->second.size();
}

// uses-cert: stamp GOLD 65B5-976E-0DA7-B0AF
boot_shell::EspResult<void> FakeEspNvsApi::setBlob(
    boot_shell::NvsSessionId session, const char* key,
    std::span<const std::uint8_t> bytes)
{
    ++state.counts.writes;
    if (state.faults.set != boot_shell::kEspOk) {
        return std::unexpected(state.faults.set);
    }
    if (state.faults.setBlob != boot_shell::kEspOk) {
        return std::unexpected(state.faults.setBlob);
    }
    state.blobs.values[keyOf(session, key)].assign(bytes.begin(), bytes.end());
    return {};
}

// uses-cert: stamp GOLD 234E-2EFD-3904-D1F4
boot_shell::EspResult<void> FakeEspNvsApi::eraseKey(
    boot_shell::NvsSessionId session, const char* key)
{
    ++state.counts.writes;
    if (state.faults.set != boot_shell::kEspOk) {
        return std::unexpected(state.faults.set);
    }
    if (state.blobs.values.erase(keyOf(session, key)) == 0) {
        return std::unexpected(boot_shell::kEspErrNvsNotFound);
    }
    return {};
}

// uses-cert: stamp GOLD 0C1F-4972-BC37-CC05
boot_shell::EspResult<void> FakeEspNvsApi::commit(
    boot_shell::NvsSessionId session)
{
    static_cast<void>(session);
    ++state.counts.writes;
    ++state.blobs.commits;
    return boot_shell::statusOf(state.faults.commit);
}

// uses-cert: stamp GOLD 05BD-CE24-BA1E-0219
std::string FakeEspNvsApi::keyOf(boot_shell::NvsSessionId session,
                                 const char* key) const
{
    const auto open = state.openSessions.find(session);
    const std::string name =
        open == state.openSessions.end() ? std::string() : open->second;
    return name + "/" + key;
}

}  // namespace boot_shell_test
