// uses-cert: stamp-file GOLD 6208-B895-3006-4520
/// @file
/// Fake of the NVS text seam: it stores into the fake NVS and logs.
#pragma once

#include <expected>
#include <string>
#include <vector>

#include "boot_shell/esp_nvs_text_writer.hpp"
#include "fake_esp_nvs_api.hpp"
#include "shell_test_constants.hpp"

namespace boot_shell_test {

/// What the tests set and read on the fake text seam.
// uses-cert: stamp GOLD 04FB-53E9-F9AC-4E73
struct NvsTextState {
    /// Key whose store fails; empty for none.
    std::string failingKey;

    /// Keys asked to be stored, in order.
    std::vector<std::string> keys;

    /// Commits already made when the last text was stored.
    int commitsSeen = 0;
};

/// Stores the texts where the fake NVS reads them.
// uses-cert: stamp GOLD 3AF2-DAF3-BBAC-3F8D
class FakeEspNvsTextWriter final : public boot_shell::IEspNvsTextWriter {
public:
    /// Writes into the maps of the given fake.
    // uses-cert: stamp GOLD EA27-08CA-1168-BF1D
    explicit FakeEspNvsTextWriter(FakeEspNvsApi& nvs) : nvs_(nvs) {}

    /// Everything the tests set and read on this fake.
    NvsTextState state;

    /// Stores the text under the namespace of the session.
    // uses-cert: stamp GOLD 3C11-5AAA-EE6D-A4E2
    [[nodiscard]] boot_shell::EspResult<void> setString(
        boot_shell::NvsSessionId session, const char* key,
        const char* text) override
    {
        note(key);
        if (state.failingKey == key) {
            return std::unexpected(kEspErrNvsFailed);
        }
        const std::string name = nvs_.state.openSessions.at(session);
        nvs_.state.texts[name + "/" + key] = text;
        return {};
    }

private:
    /// Logs the call and what had been committed before it.
    // uses-cert: stamp GOLD 1487-2898-D47C-F5CE
    void note(const char* key)
    {
        state.keys.emplace_back(key);
        state.commitsSeen = nvs_.state.blobs.commits;
    }

    FakeEspNvsApi& nvs_;
};

}  // namespace boot_shell_test
