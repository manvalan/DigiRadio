// uses-cert: stamp-file GOLD 5849-D4FF-A697-2C54
/// @file
/// The ID of U3 for the watch of flash_u3, read through the transport that
/// writes it, so the two never meet on the pads.
#pragma once

#include "storage/external_flash_identity.hpp"
#include "storage/flash_io.hpp"

namespace storage {

/// IExternalFlashIdentity over IFlashIo: the read waits for the pads no
/// longer than the transport declares, and for a busy part to finish, and
/// answers Busy rather than a wrong ID.
// uses-cert: stamp GOLD 9D52-EFC3-D53F-D0D4
class FlashIoIdentity final : public IExternalFlashIdentity {
public:
    /// The transport must outlive this object.
    // uses-cert: stamp GOLD 6F18-65EF-9C43-C69F
    explicit FlashIoIdentity(IFlashIo& io) noexcept : io_{io} {}

    /// The ID that the transport reads.
    // uses-cert: stamp GOLD E5BE-CDDB-182B-3D94
    [[nodiscard]] platform::PlatformResult<JedecId> readId() override
    {
        return io_.identity();
    }

private:
    IFlashIo& io_;
};

}  // namespace storage
