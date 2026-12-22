// uses-cert: stamp-file GOLD B4F5-4EFD-251C-CE98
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
// uses-cert: stamp GOLD 2C73-4646-F9E2-76FE
class FakeU14Link : public dsp::IU14Link {
public:
    // uses-cert: stamp GOLD 3CC0-83F9-D86D-AD35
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
    // uses-cert: stamp GOLD 0EA3-C490-E52C-57AE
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
    // uses-cert: stamp GOLD 81FD-423C-787F-9078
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
