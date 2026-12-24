// uses-cert: stamp-file GOLD 42A5-1623-37C6-4C3A
/// @file
/// The gate to writing U3: it opens only for the part that the boot probe
/// saw and only while no update runs.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "storage/flash_io.hpp"
#include "storage/ota_state.hpp"
#include "storage/u3_probe.hpp"

namespace storage {

/// Why a write session did not open.
enum class FlashRefusal : std::uint8_t {
    /// A firmware update is running.
    OtaRunning,
    /// The boot probe read no ID, so there is nothing to compare with.
    NotProbed,
    /// The ID could not be read now.
    ReadFailed,
    /// The part answers another ID than the probe saw.
    IdentityChanged,
};

/// Leave to write U3, given only by FlashSession::open. It carries the
/// transport; it adds no check of its own.
// uses-cert: stamp GOLD 6050-DE74-E941-5512
class WriteSession {
public:
    /// Fills out from the address on.
    // uses-cert: stamp GOLD 2F23-08D9-8AAB-0F28
    [[nodiscard]] platform::PlatformStatus read(
        U3Address from, std::span<std::uint8_t> out)
    {
        return io_->read(from, out);
    }

    /// Programs a page and reads it back.
    // uses-cert: stamp GOLD 5906-2475-8397-7535
    [[nodiscard]] platform::PlatformStatus program(
        PageAddress at, std::span<const std::uint8_t> data)
    {
        return io_->program(at, data);
    }

    /// Erases a sector and reads it back.
    // uses-cert: stamp GOLD ED44-1DFD-E7C1-D8EC
    [[nodiscard]] platform::PlatformStatus eraseSector(SectorAddress at)
    {
        return io_->eraseSector(at);
    }

private:
    friend class FlashSession;

    // uses-cert: stamp GOLD C99F-D09E-B420-87A5
    explicit WriteSession(IFlashIo& io) noexcept : io_{&io} {}

    IFlashIo* io_;
};

/// Opens write sessions on U3.
// uses-cert: stamp GOLD 1044-93BE-B26F-C791
class FlashSession {
public:
    /// The probe is the one of this boot. The transport and the update
    /// state must outlive the gate.
    // uses-cert: stamp GOLD 140F-1CCA-2D21-B2AB
    FlashSession(IFlashIo& io, const U3Probe& probe,
                 const IOtaState& ota) noexcept
        : io_{io}, probe_{probe}, ota_{ota}
    {
    }

    /// A session, after the ID read now equals the ID of the probe and no
    /// update runs.
    [[nodiscard]] std::expected<WriteSession, FlashRefusal> open();

private:
    IFlashIo& io_;
    U3Probe probe_;
    const IOtaState& ota_;
};

}  // namespace storage
