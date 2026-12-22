// uses-cert: stamp-file GOLD 35C8-8BAB-718C-6345
/// @file
/// One station object of the legacy firmware.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace svc {

/// Reads the fields of one stored object the way the legacy firmware did:
/// by name, a text up to the first quote. The object must outlive it.
// uses-cert: stamp GOLD AC3B-4769-D2C2-3FDB
class LegacyStationJson {
public:
    /// The object, braces included.
    explicit LegacyStationJson(std::string_view object) noexcept;

    /// The text of the field, with its escapes resolved.
    [[nodiscard]] std::optional<std::string> text(std::string_view field) const;

    /// The unsigned number of the field, when it fits 32 bits.
    [[nodiscard]] std::optional<std::uint32_t> number(
        std::string_view field) const noexcept;

private:
    /// What follows the field name, spaces skipped; empty when absent.
    [[nodiscard]] std::string_view valueOf(
        std::string_view field) const noexcept;

    std::string_view object_;
};

}  // namespace svc
