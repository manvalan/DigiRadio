// uses-cert: stamp-file GOLD 8225-6CF2-8BF7-78D5
/// @file
/// Plan of one safeload of the ADAU1452.

#include "dsp/safeload.hpp"

namespace dsp {

// uses-cert: stamp GOLD 14FD-32AC-95B2-F3DB
std::span<const CellWrite> SafeloadPlan::writes() const
{
    return std::span{cells_}.first(size_);
}

// uses-cert: stamp GOLD 77CA-03DC-A2DA-F318
void SafeloadPlan::add(std::uint16_t address, std::int32_t value)
{
    cells_[size_] = CellWrite{address, value};
    ++size_;
}

// uses-cert: stamp GOLD 3DE1-E28F-FA2E-29D4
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

// uses-cert: stamp GOLD B0F3-04A5-AFA2-C2A2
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

// uses-cert: stamp GOLD 1AFC-4B8B-5647-05FD
std::int32_t cellValue(const std::array<std::uint8_t, kCellBytes>& bytes)
{
    std::uint32_t bits = 0;
    for (const std::uint8_t byte : bytes) {
        bits = (bits << kByteBits) | byte;
    }
    return static_cast<std::int32_t>(bits);
}

}  // namespace dsp
