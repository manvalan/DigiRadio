// uses-cert: stamp-file GOLD C593-FB4B-EBD7-0C2C
/// @file
/// Asking U3 who it is again after the boot, through whoever reads it.
#pragma once

#include <cstdint>

#include "platform/platform_error.hpp"
#include "storage/jedec_id.hpp"

namespace storage {

/// The identifier of U3, read again.
// uses-cert: stamp GOLD DE9D-A8EC-89CB-B435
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
// uses-cert: stamp GOLD CB68-6DB1-A1DB-4462
class IU3Activity {
public:
    /// Implementations are released through this interface.
    virtual ~IU3Activity() = default;

    /// The activity at this moment.
    [[nodiscard]] virtual U3Activity activity() const = 0;
};

}  // namespace storage
