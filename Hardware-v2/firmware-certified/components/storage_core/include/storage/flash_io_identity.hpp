// uses-cert: stamp-file GOLD 35D5-3C06-4749-06BC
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
// uses-cert: stamp GOLD 982A-AB66-08C8-B14D
class FlashIoIdentity final : public IExternalFlashIdentity {
public:
    /// The transport must outlive this object.
    // uses-cert: stamp GOLD A3AB-936D-6159-D140
    explicit FlashIoIdentity(IFlashIo& io) noexcept : io_{io} {}

    /// The ID that the transport reads.
    // uses-cert: stamp GOLD 67DB-08C5-6B38-C38A
    [[nodiscard]] platform::PlatformResult<JedecId> readId() override
    {
        return io_.identity();
    }

private:
    IFlashIo& io_;
};

}  // namespace storage
