// uses-cert: stamp-file GOLD 06EB-3001-8491-7F29
/// @file
/// The image file on U3 when no filesystem is built.
#include "radio_shell/absent_u3_store.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD EC22-5EC7-61A2-CE06
radio::RadioResult<std::size_t> AbsentU3Store::read(
    radio::StoreOffset /*offset*/, std::span<std::uint8_t> /*out*/) const
{
    return std::unexpected(radio::RadioError::Bus);
}

// uses-cert: stamp GOLD 2AAB-9869-09F2-69F4
std::optional<radio::FallbackReason> AbsentU3Store::unavailability() const
{
    return radio::FallbackReason::NotMounted;
}

}  // namespace radio_shell
