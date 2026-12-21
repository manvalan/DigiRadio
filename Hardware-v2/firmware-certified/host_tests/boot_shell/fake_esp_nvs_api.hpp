// uses-cert: stamp-file GOLD 5D34-34FB-D943-8711
/// @file
/// Fake NVS seam of the boot-shell tests. Values live in a map, and every
/// namespace opened and every failure is recorded in the fake's state.
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell_test {

/// Failures the fake returns for each NVS call.
// uses-cert: stamp GOLD 2238-49E6-70C2-DD3D
struct NvsFaults {
    /// Code returned by open.
    boot_shell::EspCode open = boot_shell::kEspOk;

    /// Code returned by getU8.
    boot_shell::EspCode get = boot_shell::kEspOk;

    /// Code returned by setU8.
    boot_shell::EspCode set = boot_shell::kEspOk;

    /// Code returned by commit.
    boot_shell::EspCode commit = boot_shell::kEspOk;
};

/// Everything the tests set and read on the fake NVS seam.
// uses-cert: stamp GOLD 45C8-2650-DAAF-DDD9
struct NvsState {
    /// Failures of the calls.
    NvsFaults faults;

    /// Stored values, keyed by "namespace/key".
    std::map<std::string, std::uint8_t> stored;

    /// Name of every namespace opened, in order.
    std::vector<std::string> openedNamespaces;

    /// Namespace of every session still open, keyed by session.
    std::map<boot_shell::NvsSessionId, std::string> openSessions;

    /// Number of sessions closed so far.
    int closes = 0;

    /// Session number the next open returns.
    boot_shell::NvsSessionId nextSession = 1;
};

/// NVS seam backed by a map. It has no erase: nothing can remove a value.
// uses-cert: stamp GOLD ED9D-B9F5-A42F-61FF
class FakeEspNvsApi final : public boot_shell::IEspNvsApi {
public:
    /// Everything the tests set and read on this fake.
    NvsState state;

    /// Opens the namespace with the given name in the given access mode.
    [[nodiscard]] boot_shell::EspResult<boot_shell::NvsSessionId> open(
        const char* name, boot_shell::NvsAccess access) override;

    /// Closes a namespace opened with open().
    void close(boot_shell::NvsSessionId session) override;

    /// Reads an unsigned 8-bit value stored under the key.
    [[nodiscard]] boot_shell::EspResult<std::uint8_t> getU8(
        boot_shell::NvsSessionId session, const char* key) override;

    /// Stores an unsigned 8-bit value under the key, not yet committed.
    [[nodiscard]] boot_shell::EspResult<void> setU8(
        boot_shell::NvsSessionId session, const char* key,
        std::uint8_t value) override;

    /// Makes the stored values of the namespace durable.
    [[nodiscard]] boot_shell::EspResult<void> commit(
        boot_shell::NvsSessionId session) override;

private:
    [[nodiscard]] std::string keyOf(boot_shell::NvsSessionId session,
                                    const char* key) const;
};

}  // namespace boot_shell_test
