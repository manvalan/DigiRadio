// uses-cert: stamp-file GOLD 8A83-FE16-B5C5-989B
/// @file
/// Fake of the access point secret of the board: one text in memory, with
/// the failures the tests ask for.
#pragma once

#include <cstddef>
#include <expected>
#include <optional>
#include <string>

#include "boot/board_ap_secret.hpp"

namespace ble_maint_test {

/// What the fake fails at, and how often it was written.
// uses-cert: stamp GOLD F254-048E-E0E5-4528
struct ApSecretScript {
    /// Every later read fails with this error.
    std::optional<boot::ApSecretError> readFailure;
    /// Every later save fails, after it has spoiled the stored text.
    bool savesFail = false;
    /// Saves and erases asked for.
    std::size_t writes = 0;
};

/// Source and sink of the secret, holding it in memory.
// uses-cert: stamp GOLD 8CB9-82B5-1610-B5D9
class FakeBoardApSecret final : public boot::IBoardApSecret,
                                public boot::IBoardApSecretSink {
public:
    /// What the tests set and read.
    ApSecretScript script;

    /// The stored text, when there is one.
    std::optional<std::string> held;

    /// The held text, or why there is none.
    // uses-cert: stamp GOLD 3C23-664F-903F-F9CF
    std::expected<boot::BoardApPassphrase, boot::ApSecretError> read()
        const override
    {
        if (script.readFailure) {
            return std::unexpected(*script.readFailure);
        }
        if (!held) {
            return std::unexpected(boot::ApSecretError::Missing);
        }
        return boot::parseBoardApPassphrase(*held);
    }

    /// Holds the text; a failing save holds it too, as a failed commit may.
    // uses-cert: stamp GOLD 8423-F523-619A-EB2F
    std::expected<void, boot::ApSecretError> save(
        const boot::BoardApPassphrase& passphrase) override
    {
        ++script.writes;
        held = std::string(passphrase.view());
        if (script.savesFail) {
            script.savesFail = false;
            return std::unexpected(boot::ApSecretError::StoreUnavailable);
        }
        return {};
    }

    /// Forgets the text.
    // uses-cert: stamp GOLD 9F23-7611-D29A-2467
    std::expected<void, boot::ApSecretError> erase() override
    {
        ++script.writes;
        held.reset();
        return {};
    }
};

}  // namespace ble_maint_test
