// uses-cert: stamp-file GOLD C6FF-44C8-49EF-3DA6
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
// uses-cert: stamp GOLD BC4F-D213-BE5A-162D
struct NvsTextState {
    /// Key whose store fails; empty for none.
    std::string failingKey;

    /// Keys asked to be stored, in order.
    std::vector<std::string> keys;

    /// Commits already made when the last text was stored.
    int commitsSeen = 0;
};

/// Stores the texts where the fake NVS reads them.
// uses-cert: stamp GOLD 0F8C-489A-F913-4C96
class FakeEspNvsTextWriter final : public boot_shell::IEspNvsTextWriter {
public:
    /// Writes into the maps of the given fake.
    // uses-cert: stamp GOLD 3E36-C2FC-9E1C-E543
    explicit FakeEspNvsTextWriter(FakeEspNvsApi& nvs) : nvs_(nvs) {}

    /// Everything the tests set and read on this fake.
    NvsTextState state;

    /// Stores the text under the namespace of the session.
    // uses-cert: stamp GOLD A5A7-84FA-2C61-C0DC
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
    // uses-cert: stamp GOLD E8E7-B80D-E18B-F1B3
    void note(const char* key)
    {
        state.keys.emplace_back(key);
        state.commitsSeen = nvs_.state.blobs.commits;
    }

    FakeEspNvsApi& nvs_;
};

}  // namespace boot_shell_test
