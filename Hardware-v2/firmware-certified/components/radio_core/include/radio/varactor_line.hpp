// uses-cert: stamp-file GOLD CF60-0E4F-09FD-CCCC
/// @file
/// The DAB varactor line the chip is given after each boot (0x1710 and
/// 0x1711), and where it is kept.
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "radio/curve_types.hpp"
#include "radio/varactor_constants.hpp"
#include "radio/xtal_record.hpp"

namespace radio {

/// VARM and VARB that give a capacitor of the chip on the whole Band III.
// uses-cert: stamp GOLD 9D0C-7ED9-52A7-B29A
class VaractorLine {
public:
    /// OutOfLimits unless the line gives kVaractorMin to kVaractorMax from
    /// 5A to 13F.
    [[nodiscard]] static std::expected<VaractorLine, CurveError> make(
        VaractorCodes codes) noexcept;

    /// The DAB row of AN851 (kDabFrontEndSlope, kDabFrontEndIntercept).
    [[nodiscard]] static VaractorLine factory() noexcept;

    /// The codes.
    [[nodiscard]] VaractorCodes codes() const noexcept;

    /// Same codes.
    [[nodiscard]] bool operator==(const VaractorLine&) const noexcept =
        default;

private:
    explicit VaractorLine(VaractorCodes codes) noexcept;

    VaractorCodes codes_;
};

/// What a record holds: a line only when it is Valid.
// uses-cert: stamp GOLD 00E6-08FB-7094-CFFC
struct VaractorRead {
    /// What was found.
    RecordState state;
    /// The line, when Valid.
    std::optional<VaractorLine> line{};
};

/// Why the record could not be changed.
enum class VaractorStoreError : std::uint8_t {
    /// The new record is not durable; the old one stays.
    SaveFailed,
    /// The record could not be removed.
    EraseFailed,
};

/// The record of this firmware, in NVS.
// uses-cert: stamp GOLD F80A-0C2A-BA06-0671
class IVaractorStore {
public:
    /// Lets the concrete store release its resources.
    virtual ~IVaractorStore() = default;

    /// What the record holds now.
    [[nodiscard]] virtual VaractorRead read() const noexcept = 0;

    /// Replaces the record.
    [[nodiscard]] virtual std::expected<void, VaractorStoreError> save(
        const VaractorLine& line) noexcept = 0;

    /// Removes the record: the factory line is used from the next boot.
    [[nodiscard]] virtual std::expected<void, VaractorStoreError>
    erase() noexcept = 0;
};

/// The DAB varactor line of the next boot.
// uses-cert: stamp GOLD A8D7-2625-6445-0B19
class IVaractorSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IVaractorSource() = default;

    /// The line the chip is given after a DAB boot.
    [[nodiscard]] virtual VaractorLine dabLine() const = 0;
};

/// A line that never changes.
// uses-cert: stamp GOLD EEBC-9F4D-2EA6-DCE1
class ConstantVaractor final : public IVaractorSource {
public:
    /// Always gives this line.
    explicit ConstantVaractor(const VaractorLine& line) noexcept;

    /// See the interface.
    [[nodiscard]] VaractorLine dabLine() const override;

private:
    VaractorLine line_;
};

/// Where the line in use comes from.
enum class VaractorOrigin : std::uint8_t {
    /// The NVS record.
    Nvs,
    /// The factory row.
    Factory,
};

/// The line the chip is given and why.
// uses-cert: stamp GOLD 949A-D87A-D948-45F9
struct ResolvedVaractor {
    /// The line.
    VaractorLine line;
    /// Where it comes from.
    VaractorOrigin origin;
    /// State of the NVS record.
    RecordState nvs;
};

/// Chooses the line: a valid NVS record, else the factory row. It only
/// reads, at every call.
// uses-cert: stamp GOLD EE61-3280-CA2B-02F9
class VaractorResolver final : public IVaractorSource {
public:
    /// The store must outlive the resolver.
    explicit VaractorResolver(const IVaractorStore& store) noexcept;

    /// The line of the next boot.
    [[nodiscard]] ResolvedVaractor resolve() const noexcept;

    /// The line of resolve().
    [[nodiscard]] VaractorLine dabLine() const override;

private:
    const IVaractorStore& store_;
};

/// The record as bytes.
using VaractorRecordBytes = std::array<std::uint8_t, kVaractorRecordBytes>;

/// The record of a line, with version and CRC-32.
[[nodiscard]] VaractorRecordBytes encodeVaractorRecord(
    const VaractorLine& line);

/// Reads a record. Corrupt for a wrong length, version or CRC, and for a
/// line out of the band.
[[nodiscard]] VaractorRead decodeVaractorRecord(
    std::span<const std::uint8_t> bytes) noexcept;

}  // namespace radio
