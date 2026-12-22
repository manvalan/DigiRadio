// uses-cert: stamp-file GOLD 70FB-DB7A-FAE7-4B20
/// @file
/// A board record that holds the passphrase a test chooses.
#pragma once

#include <optional>
#include <string>

#include "setup_ap/board_ap_secret.hpp"

namespace setup_ap_test {

/// Holds a text, or nothing at all.
// uses-cert: stamp GOLD 7267-AD54-BABE-409F
class FakeBoardApSecret final : public setup_ap::IBoardApSecret {
public:
    /// What the record holds; none for an unprepared board.
    std::optional<std::string> stored;

    /// A secret made from the stored text.
    // uses-cert: stamp GOLD 3A7C-BBF7-A1F9-6859
    std::optional<setup_ap::ApSecret> secret() const override
    {
        if (!stored) {
            return std::nullopt;
        }
        auto made = setup_ap::ApSecret::make(*stored);
        if (!made) {
            return std::nullopt;
        }
        return std::move(*made);
    }
};

}  // namespace setup_ap_test
