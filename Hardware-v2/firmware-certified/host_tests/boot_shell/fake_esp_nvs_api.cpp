// uses-cert: stamp-file GOLD 3F69-1A75-AB65-062E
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

// uses-cert: stamp GOLD 7DC6-5DBF-0304-5FA8
boot_shell::EspResult<void> FakeEspNvsApi::initialize()
{
    return boot_shell::statusOf(state.faults.init);
}

// uses-cert: stamp GOLD 1EAC-F902-E2A3-B8C5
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

// uses-cert: stamp GOLD 406D-3711-46BF-9533
void FakeEspNvsApi::close(boot_shell::NvsSessionId session)
{
    state.openSessions.erase(session);
    ++state.counts.closes;
}

// uses-cert: stamp GOLD 5348-F69E-D862-23D2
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

// uses-cert: stamp GOLD A0A2-E457-2E73-9245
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

// uses-cert: stamp GOLD 423A-3DF9-997A-DE0D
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

// uses-cert: stamp GOLD BC79-A881-47DE-1575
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

// uses-cert: stamp GOLD 1E54-79D7-8422-4D61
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

// uses-cert: stamp GOLD CB59-BB74-E348-0868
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

// uses-cert: stamp GOLD F04B-EA23-ECB6-A65E
boot_shell::EspResult<void> FakeEspNvsApi::commit(
    boot_shell::NvsSessionId session)
{
    static_cast<void>(session);
    ++state.counts.writes;
    ++state.blobs.commits;
    return boot_shell::statusOf(state.faults.commit);
}

// uses-cert: stamp GOLD 146B-138E-F5D4-AAA1
std::string FakeEspNvsApi::keyOf(boot_shell::NvsSessionId session,
                                 const char* key) const
{
    const auto open = state.openSessions.find(session);
    const std::string name =
        open == state.openSessions.end() ? std::string() : open->second;
    return name + "/" + key;
}

}  // namespace boot_shell_test
