// uses-cert: stamp-file GOLD 9EE1-5A87-161B-754E
/// @file
/// Asking U3 who it is by hand, read only, with the sequence of the safe
/// firmware. No SPI peripheral takes part.
#pragma once

#include <cstdint>
#include <span>

#include "platform/platform_error.hpp"
#include "storage/external_flash_identity.hpp"
#include "storage/u3_bit_bang.hpp"
#include "storage/u3_boot_look.hpp"

namespace storage {

/// The only commands a read of U3 can send. There is no way to name another.
enum class U3ReadCommand : std::uint8_t {
    /// 9F, the three ID bytes.
    JedecId,
    /// 05, status register 1.
    ReadStatus,
};

/// One read frame between two edges of CS: the opcode of the command, then
/// reply is filled. Call it only with the pads claimed.
void readU3Frame(IU3ReadPins& pins, U3ReadCommand command,
                 std::span<std::uint8_t> reply);

/// U3 read through its pads, which are let go after every look and read.
/// Call it from one task at a time.
// uses-cert: stamp GOLD 952C-C931-03FF-5523
class U3BitBangReader final : public IExternalFlashIdentity {
public:
    /// Uses the pads, which must outlive this object, without touching them.
    // uses-cert: stamp GOLD 9A6A-0FB4-8739-1ACA
    explicit U3BitBangReader(IU3ReadPins& pins) noexcept : pins_{pins} {}

    /// The look of the boot: the recovery, then status and ID. NotPowered
    /// when the pads cannot be taken. It does not wait for a busy part.
    [[nodiscard]] U3Look look();

    /// Status and ID again, without the recovery. Fails only when the pads
    /// cannot be taken; a line that nothing drives reads as an ID.
    [[nodiscard]] platform::PlatformResult<JedecId> readId() override;

private:
    /// What the two frames answered.
    // uses-cert: stamp GOLD 4801-89AB-A53D-240E
    struct Sample {
        std::uint8_t status;
        JedecId id;
    };

    /// Status, then ID; the pads are claimed.
    [[nodiscard]] Sample sample();

    /// The verdict of the look on what was read.
    [[nodiscard]] static U3Look judged(const Sample& seen);

    IU3ReadPins& pins_;
};

}  // namespace storage
