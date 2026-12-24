// uses-cert: stamp-file GOLD 8FF2-A6C2-12E3-B764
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
// uses-cert: stamp GOLD 7DE9-737D-A763-4BF5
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
// uses-cert: stamp GOLD 2A1F-1B9B-6EB0-30B1
std::expected<U14Signature, U14Error> Eeprom25aa1024::signature()
{
    std::array<std::uint8_t, 1> reply{};
    const auto command = addressed(kU14OpSignature, U14Address::first());
    return link_.receive(command, reply).transform([&reply] {
        return U14Signature{std::byte{reply[0]}};
    });
}

// uses-cert: stamp GOLD F932-0D60-FEA4-7F8C
std::expected<U14Status, U14Error> Eeprom25aa1024::status()
{
    const std::array<std::uint8_t, 1> command{kU14OpReadStatus};
    std::array<std::uint8_t, 1> reply{};
    return link_.receive(command, reply).and_then([&reply] {
        return U14Status::parse(std::byte{reply[0]});
    });
}

// uses-cert: stamp GOLD B2E0-C39B-AEB2-E8A4
std::expected<void, U14Error> Eeprom25aa1024::read(
    U14Address at, std::span<std::uint8_t> out)
{
    return link_.receive(addressed(kU14OpRead, at), out);
}

}  // namespace dsp
