// uses-cert: stamp-file GOLD 57E7-6BC2-17C5-3BAF
/// @file
/// Port that tells whether the home network is copied for the safe image.
#pragma once

#include <cstdint>

namespace api {

/// Where the copy of the home network stands; only Copied lets an update
/// that goes through the safe image start. The names and the password
/// themselves are never told.
enum class SafeNetworkState : std::uint8_t {
    /// The safe image has the network the radio is on.
    Copied,
    /// No copy has been tried yet.
    NotTried,
    /// The name is longer than the safe image reads.
    SsidTooLong,
    /// The key is 64 hexadecimal digits, which the safe image would cut.
    KeyIsHex64,
    /// The write did not succeed.
    StoreFailed,
    /// The name or the key holds a byte the safe image cannot keep, such as
    /// a NUL.
    ValueNotCopyable
};

/// The state of the copy. A read changes nothing.
// uses-cert: stamp GOLD 7C9D-352F-D6D8-51EF
class ISafeNetworkStatus {
public:
    /// Lets the concrete port release its resources.
    virtual ~ISafeNetworkStatus() = default;

    /// Where the copy stands.
    [[nodiscard]] virtual SafeNetworkState state() const noexcept = 0;
};

/// Stands in while nothing on the board copies the network.
// uses-cert: stamp GOLD A6C4-0D84-1824-BE6F
class NoSafeNetworkCopy final : public ISafeNetworkStatus {
public:
    /// Always NotTried.
    // uses-cert: stamp GOLD C229-9C4F-0980-DF54
    [[nodiscard]] SafeNetworkState state() const noexcept override
    {
        return SafeNetworkState::NotTried;
    }
};

}  // namespace api
