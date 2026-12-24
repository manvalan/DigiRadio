// uses-cert: stamp-file GOLD 81E3-24A0-CD51-5876
/// @file
/// The image file on U3 when no filesystem is built.
#include "radio_shell/absent_u3_store.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 465E-E4C7-5DA2-F153
radio::RadioResult<std::size_t> AbsentU3Store::read(
    radio::StoreOffset /*offset*/, std::span<std::uint8_t> /*out*/) const
{
    return std::unexpected(radio::RadioError::Bus);
}

// uses-cert: stamp GOLD 8CB8-3584-2839-40FF
std::optional<radio::FallbackReason> AbsentU3Store::unavailability() const
{
    return radio::FallbackReason::NotMounted;
}

}  // namespace radio_shell
