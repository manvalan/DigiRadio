// uses-cert: stamp-file GOLD A064-8CDC-87D9-A3A6
/// @file
/// Asking U3 who it is after the hand-over to esp_flash, through its owner.
#pragma once

#include <cstdint>

#include "platform/platform_error.hpp"
#include "storage/jedec_id.hpp"

namespace storage {

/// The identifier of U3, read again through the driver that owns it.
// uses-cert: stamp GOLD E505-0BCB-952F-3381
class IExternalFlashIdentity {
public:
    /// Implementations are released through this interface.
    virtual ~IExternalFlashIdentity() = default;

    /// A real read of the ID. Busy, at once and without touching U3, while
    /// U3 is being erased; any other error means the ID did not come.
    [[nodiscard]] virtual platform::PlatformResult<JedecId> readId() = 0;
};

/// What U3 is doing for its owner.
enum class U3Activity : std::uint8_t {
    /// Nothing long.
    Idle,
    /// A format erases it, block after block.
    Erasing,
};

/// Tells what U3 is doing. Any task may ask; it never blocks.
// uses-cert: stamp GOLD 2690-9B97-1005-B295
class IU3Activity {
public:
    /// Implementations are released through this interface.
    virtual ~IU3Activity() = default;

    /// The activity at this moment.
    [[nodiscard]] virtual U3Activity activity() const = 0;
};

}  // namespace storage
