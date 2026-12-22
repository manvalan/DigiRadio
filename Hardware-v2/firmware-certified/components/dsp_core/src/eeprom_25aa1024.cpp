// uses-cert: stamp-file GOLD 572D-A176-00D9-28EC
/// @file
/// The read instructions of the 25AA1024.

#include "dsp/eeprom_25aa1024.hpp"

#include <array>

#include "dsp/big_endian.hpp"

namespace dsp {

namespace {

/// An instruction followed by its 24-bit address.
using Addressed = std::array<std::uint8_t, kU14AddressedBytes>;

/// The instruction with the address behind it, high byte first.
// uses-cert: stamp GOLD 0D02-0D97-3988-4C08
Addressed addressed(std::uint8_t instruction, U14Address at)
{
    Addressed command{};
    writeBigEndian(command,
        static_cast<std::uint32_t>(at.offset().value()));
    command[0] = instruction;
    return command;
}

}  // namespace

/// The signature follows three dummy address bytes (data sheet, p. 19).
// uses-cert: stamp GOLD 65A3-4A3B-0100-F8FF
std::expected<U14Signature, U14Error> Eeprom25aa1024::signature()
{
    std::array<std::uint8_t, 1> reply{};
    const auto command = addressed(kU14OpSignature, U14Address::first());
    return link_.receive(command, reply).transform([&reply] {
        return U14Signature{std::byte{reply[0]}};
    });
}

// uses-cert: stamp GOLD E79F-6294-CFDC-F724
std::expected<U14Status, U14Error> Eeprom25aa1024::status()
{
    const std::array<std::uint8_t, 1> command{kU14OpReadStatus};
    std::array<std::uint8_t, 1> reply{};
    return link_.receive(command, reply).and_then([&reply] {
        return U14Status::parse(std::byte{reply[0]});
    });
}

// uses-cert: stamp GOLD 899A-003A-71C5-7B49
std::expected<void, U14Error> Eeprom25aa1024::read(
    U14Address at, std::span<std::uint8_t> out)
{
    return link_.receive(addressed(kU14OpRead, at), out);
}

}  // namespace dsp
