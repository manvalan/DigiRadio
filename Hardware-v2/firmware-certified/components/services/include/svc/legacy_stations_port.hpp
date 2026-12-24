// uses-cert: stamp-file GOLD 8166-D74F-ABF7-4881
/// @file
/// Read-only port to what the legacy firmware saved. It has no write and no
/// erase operation: the legacy namespace cannot be changed through it.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>

namespace svc {

/// Why the legacy text could not be read.
enum class LegacyReadError : std::uint8_t {
    /// The storage failed: a later read may succeed.
    ReadFailed,
    /// The text is longer than any legacy list.
    TooLarge,
};

/// The station list of the legacy firmware, as it stored it.
// uses-cert: stamp GOLD 7715-194E-9BE3-4AAC
class ILegacyStations {
public:
    /// Lets the concrete reader release its resources.
    virtual ~ILegacyStations() = default;

    /// The stored text, or nothing when the legacy saved no list.
    [[nodiscard]] virtual std::expected<std::optional<std::string>,
                                        LegacyReadError>
    read() const = 0;
};

}  // namespace svc
