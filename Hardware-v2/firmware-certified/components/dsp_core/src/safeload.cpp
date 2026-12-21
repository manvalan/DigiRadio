// uses-cert: stamp-file GOLD 7452-425C-D6E6-EF1D
/// @file
/// Plan of one safeload of the ADAU1452.

#include "dsp/safeload.hpp"

namespace dsp {

// uses-cert: stamp GOLD ABB3-AED8-407C-0D48
std::span<const CellWrite> SafeloadPlan::writes() const
{
    return std::span{cells_}.first(size_);
}

// uses-cert: stamp GOLD A98C-7282-2BF9-2666
void SafeloadPlan::add(std::uint16_t address, std::int32_t value)
{
    cells_[size_] = CellWrite{address, value};
    ++size_;
}

// uses-cert: stamp GOLD 7018-B26A-0243-F5D8
std::expected<SafeloadPlan, DspError> planSafeload(
    std::uint16_t target, std::span<const std::int32_t> words)
{
    if (words.empty() || words.size() > kSafeloadMaxWords) {
        return std::unexpected(DspError::BadArgument);
    }
    SafeloadPlan plan;
    std::uint16_t slot = kSafeloadData;
    for (const std::int32_t word : words) {
        plan.add(slot++, word);
    }
    plan.add(kSafeloadTarget, target);
    plan.add(kSafeloadCount, static_cast<std::int32_t>(words.size()));
    return plan;
}

// uses-cert: stamp GOLD D71B-83DC-5168-E65A
std::array<std::uint8_t, kCellBytes> cellBytes(std::int32_t value)
{
    const auto bits = static_cast<std::uint32_t>(value);
    std::array<std::uint8_t, kCellBytes> bytes{};
    unsigned shift = kCellBytes * kByteBits;
    for (std::uint8_t& byte : bytes) {
        shift -= kByteBits;
        byte = static_cast<std::uint8_t>((bits >> shift) & kByteMask);
    }
    return bytes;
}

// uses-cert: stamp GOLD 6AAF-513E-8BB6-152E
std::int32_t cellValue(const std::array<std::uint8_t, kCellBytes>& bytes)
{
    std::uint32_t bits = 0;
    for (const std::uint8_t byte : bytes) {
        bits = (bits << kByteBits) | byte;
    }
    return static_cast<std::int32_t>(bits);
}

}  // namespace dsp
