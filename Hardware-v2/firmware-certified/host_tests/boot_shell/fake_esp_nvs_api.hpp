// uses-cert: stamp-file GOLD FBC4-1EBA-1F69-378E
/// @file
/// Fake NVS seam of the boot-shell tests. Values live in maps, and every
/// namespace opened and every failure is recorded in the fake's state.
#pragma once

#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <vector>

#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell_test {

/// Failures the fake returns for each NVS call.
// uses-cert: stamp GOLD AD73-5019-772E-E473
struct NvsFaults {
    /// Code returned by initialize.
    boot_shell::EspCode init = boot_shell::kEspOk;

    /// Code returned by open.
    boot_shell::EspCode open = boot_shell::kEspOk;

    /// Code returned by getU8 and getString.
    boot_shell::EspCode get = boot_shell::kEspOk;

    /// Code returned by setU8.
    boot_shell::EspCode set = boot_shell::kEspOk;

    /// Code returned by setBlob alone.
    boot_shell::EspCode setBlob = boot_shell::kEspOk;

    /// Code returned by commit.
    boot_shell::EspCode commit = boot_shell::kEspOk;
};

/// Byte blobs of the fake, with the number of commits that made them durable.
// uses-cert: stamp GOLD 7D10-D75E-8EAB-A8FC
struct NvsBlobs {
    /// Stored byte blobs, keyed by "namespace/key".
    std::map<std::string, std::vector<std::uint8_t>> values;

    /// Number of commits asked for, failed or not.
    int commits = 0;
};

/// Counters of the calls the tests look at.
// uses-cert: stamp GOLD 2354-3AF5-9BD8-DCC9
struct NvsCounts {
    /// Number of sessions closed so far.
    int closes = 0;

    /// Number of calls that could change storage, failed or not: stores,
    /// commits, and opens in ReadWrite mode.
    int writes = 0;
};

/// Everything the tests set and read on the fake NVS seam.
// uses-cert: stamp GOLD 2D19-E474-57E4-3157
struct NvsState {
    /// Failures of the calls.
    NvsFaults faults;

    /// Stored unsigned 8-bit values, keyed by "namespace/key".
    std::map<std::string, std::uint8_t> stored;

    /// Stored texts, keyed by "namespace/key".
    std::map<std::string, std::string> texts;

    /// Stored byte blobs and their commits.
    NvsBlobs blobs;

    /// Name of every namespace opened, in order. A session number is the
    /// position of its open in this list.
    std::vector<std::string> openedNamespaces;

    /// Namespace of every session still open, keyed by session.
    std::map<boot_shell::NvsSessionId, std::string> openSessions;

    /// Counters of the calls.
    NvsCounts counts;
};

/// NVS seam backed by maps. It can erase one key, never a namespace.
// uses-cert: stamp GOLD C2F5-A82D-0534-A16E
class FakeEspNvsApi final : public boot_shell::IEspNvsApi {
public:
    /// Everything the tests set and read on this fake.
    NvsState state;

    /// Starts the storage; the fault, when set, is returned.
    [[nodiscard]] boot_shell::EspResult<void> initialize() override;

    /// Opens the namespace with the given name in the given access mode.
    [[nodiscard]] boot_shell::EspResult<boot_shell::NvsSessionId> open(
        const char* name, boot_shell::NvsAccess access) override;

    /// Closes a namespace opened with open().
    void close(boot_shell::NvsSessionId session) override;

    /// Reads an unsigned 8-bit value stored under the key.
    [[nodiscard]] boot_shell::EspResult<std::uint8_t> getU8(
        boot_shell::NvsSessionId session, const char* key) override;

    /// Reads the text stored under the key, with its terminator, or fails
    /// with kEspErrNvsInvalidLength when the buffer is too small.
    [[nodiscard]] boot_shell::EspResult<std::size_t> getString(
        boot_shell::NvsSessionId session, const char* key,
        std::span<char> buffer) override;

    /// Stores an unsigned 8-bit value under the key, not yet committed.
    [[nodiscard]] boot_shell::EspResult<void> setU8(
        boot_shell::NvsSessionId session, const char* key,
        std::uint8_t value) override;

    /// Reads the blob stored under the key, or fails with
    /// kEspErrNvsInvalidLength when the buffer is too small.
    [[nodiscard]] boot_shell::EspResult<std::size_t> getBlob(
        boot_shell::NvsSessionId session, const char* key,
        std::span<std::uint8_t> buffer) override;

    /// Stores a blob under the key, not yet committed.
    [[nodiscard]] boot_shell::EspResult<void> setBlob(
        boot_shell::NvsSessionId session, const char* key,
        std::span<const std::uint8_t> bytes) override;

    /// Removes the key, not yet committed; a missing key is reported.
    [[nodiscard]] boot_shell::EspResult<void> eraseKey(
        boot_shell::NvsSessionId session, const char* key) override;

    /// Makes the stored values of the namespace durable.
    [[nodiscard]] boot_shell::EspResult<void> commit(
        boot_shell::NvsSessionId session) override;

private:
    [[nodiscard]] std::string keyOf(boot_shell::NvsSessionId session,
                                    const char* key) const;
};

}  // namespace boot_shell_test
