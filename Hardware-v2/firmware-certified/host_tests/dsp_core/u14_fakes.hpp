// uses-cert: stamp-file GOLD 22C7-F586-60BE-66C4
/// @file
/// A 25AA1024 in memory, seen transaction by transaction.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "dsp/big_endian.hpp"
#include "dsp/u14_link.hpp"
#include "service_bench.hpp"

namespace dsp::test {

/// Answers the read instructions over a content that starts erased, and
/// records every command it was given.
// uses-cert: stamp GOLD 8E09-A15E-E587-974F
class FakeU14Link : public dsp::IU14Link {
public:
    // uses-cert: stamp GOLD 0839-FDF6-E080-3D11
    std::expected<void, dsp::U14Error> receive(
        std::span<const std::uint8_t> command,
        std::span<std::uint8_t> reply) override
    {
        commands.emplace_back(command.begin(), command.end());
        if (commands.size() == failAt) {
            return std::unexpected(dsp::U14Error::Bus);
        }
        answer(command, reply);
        return {};
    }

    /// Puts the bytes at the start of the chip.
    // uses-cert: stamp GOLD 0C13-7A79-B9FB-7AAB
    void store(std::span<const std::uint8_t> bytes)
    {
        std::ranges::copy(bytes, content.begin());
    }

    /// Every command received.
    std::vector<Buffer> commands;
    /// Ordinal (from 1) of the transaction that fails; 0 for none.
    std::size_t failAt = 0;
    /// Byte the signature instruction answers.
    std::uint8_t signature = dsp::kU14SignatureValue;
    /// Byte the status instruction answers.
    std::uint8_t status = 0;
    /// The stored bytes.
    Buffer content = Buffer(dsp::kU14CapacityBytes, dsp::kU14ErasedByte);

private:
    // uses-cert: stamp GOLD E0DB-F749-2567-0E28
    void answer(std::span<const std::uint8_t> command,
        std::span<std::uint8_t> reply)
    {
        if (command[0] == dsp::kU14OpSignature) {
            std::ranges::fill(reply, signature);
        } else if (command[0] == dsp::kU14OpReadStatus) {
            std::ranges::fill(reply, status);
        } else {
            const std::size_t at = dsp::readBigEndian(command.subspan(1));
            std::ranges::copy_n(content.begin() + at, reply.size(),
                reply.begin());
        }
    }
};

}  // namespace dsp::test
