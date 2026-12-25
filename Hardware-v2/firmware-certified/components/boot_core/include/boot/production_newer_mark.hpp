// uses-cert: stamp-file GOLD 28D9-2E7E-3984-09A0
/// @file
/// Whether the user saved a production network after the last copy into the
/// safe namespace.
#pragma once

#include <cstdint>
#include <expected>

namespace boot {

/// Yes from a user save until the next copy into the safe namespace.
enum class ProductionNewer : std::uint8_t { No, Yes };

/// Why the mark could not be written.
enum class MarkError : std::uint8_t { WriteFailed };

/// The durable "production network is newer" mark.
// uses-cert: stamp GOLD 7366-4214-FCC4-D13D
class IProductionNewerMark {
public:
    /// Lets the concrete mark release its resources.
    virtual ~IProductionNewerMark() = default;

    /// The mark; one that is absent or cannot be read is No.
    [[nodiscard]] virtual ProductionNewer read() const noexcept = 0;

    /// Writes Yes durably.
    [[nodiscard]] virtual std::expected<void, MarkError> set() noexcept = 0;

    /// Writes No durably.
    [[nodiscard]] virtual std::expected<void, MarkError>
    clear() noexcept = 0;
};

}  // namespace boot
