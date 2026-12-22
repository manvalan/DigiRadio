// uses-cert: stamp-file GOLD FC24-9DAC-6B14-FA81
/// @file
/// Reading U14 in steps short enough for the DSP task.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <vector>

#include "core/quantity.hpp"
#include "dsp/eeprom_25aa1024.hpp"
#include "dsp/u14_classify.hpp"
#include "dsp/u14_types.hpp"

namespace dsp {

/// The signature and the status first, then the bytes chunk by chunk, then
/// the signature again: a chip that stopped answering halfway gives an error,
/// never a content.
// uses-cert: stamp GOLD 063E-6085-4EE2-9F2A
class U14ReadJob {
public:
    /// Uses the chip, which must outlive this object.
    // uses-cert: stamp GOLD A3FC-4693-2254-16DD
    explicit U14ReadJob(Eeprom25aa1024& eeprom) noexcept : eeprom_(eeprom) {}

    /// Forgets what was read and aims at this many bytes from address 0.
    void start(core::Size<core::bytes> length);

    /// One step. Done at once when the chip is not a 25AA1024.
    [[nodiscard]] std::expected<U14Progress, U14Error> step();

    /// What was read so far; it lives until the next start.
    [[nodiscard]] U14Sample sample() const;

    /// Share of the bytes read.
    [[nodiscard]] core::Ratio<core::percent> done() const;

private:
    std::expected<void, U14Error> probe();
    std::expected<void, U14Error> chunk();
    std::expected<void, U14Error> confirm();

    Eeprom25aa1024& eeprom_;
    std::vector<std::uint8_t> buffer_;
    std::size_t next_ = 0;
    std::optional<U14Signature> signature_;
};

}  // namespace dsp
