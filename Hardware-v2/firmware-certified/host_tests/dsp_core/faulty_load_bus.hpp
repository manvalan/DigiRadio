// uses-cert: stamp-file GOLD C0EA-69F4-0568-8F36
/// @file
/// A fake bus on which the safeloads of one cell keep failing, until healed.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "dsp/safeload.hpp"
#include "fakes.hpp"

namespace dsp::test {

/// The safeloads to refuse: those of this target, and only those whose last
/// word is this one when a word is given.
// uses-cert: stamp GOLD D517-B9CA-44C0-C237
struct LoadFault {
    std::uint16_t cell;
    std::optional<std::int32_t> word;
};

/// The bus of the chip with a cell that cannot be loaded.
// uses-cert: stamp GOLD 40E5-D3D3-9F97-B9B5
class FaultyLoadBus : public dsp::fakes::ScriptedCoreBus {
public:
    using ScriptedCoreBus::ScriptedCoreBus;

    /// Fails the safeloads of this fault from now on; none with empty.
    // uses-cert: stamp GOLD B9CA-3634-209F-5834
    void refuse(std::optional<LoadFault> fault) noexcept { fault_ = fault; }

    /// Records one write, and fails the target of a refused safeload.
    // uses-cert: stamp GOLD E878-BABA-AA82-CD75
    std::expected<void, dsp::DspError> write(
        std::uint16_t address, std::span<const std::uint8_t> data) override
    {
        const auto done = ScriptedCoreBus::write(address, data);
        if (address == dsp::kSafeloadTarget && refused()) {
            return std::unexpected(dsp::DspError::Spi);
        }
        return done;
    }

private:
    /// Whether the target just written, after its words, is refused.
    // uses-cert: stamp GOLD 9195-3E60-4BFF-1C06
    [[nodiscard]] bool refused() const
    {
        const std::size_t count = writes().size();
        if (!fault_ || count < 2) {
            return false;
        }
        const auto target = dsp::cellBytes(fault_->cell);
        return std::ranges::equal(writes()[count - 1].data, target)
            && (!fault_->word || std::ranges::equal(writes()[count - 2].data,
                    dsp::cellBytes(*fault_->word)));
    }

    std::optional<LoadFault> fault_;
};

}  // namespace dsp::test
