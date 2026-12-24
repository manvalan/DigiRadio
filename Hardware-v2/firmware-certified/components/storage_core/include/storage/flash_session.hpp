// uses-cert: stamp-file GOLD F71B-8C28-C504-78FC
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
// uses-cert: stamp GOLD 159F-F950-9757-0A6D
class WriteSession {
public:
    /// Fills out from the address on.
    // uses-cert: stamp GOLD F57C-D2FE-0E02-F80B
    [[nodiscard]] platform::PlatformStatus read(
        U3Address from, std::span<std::uint8_t> out)
    {
        return io_->read(from, out);
    }

    /// Programs a page and reads it back.
    // uses-cert: stamp GOLD 7542-5556-8CF3-503B
    [[nodiscard]] platform::PlatformStatus program(
        PageAddress at, std::span<const std::uint8_t> data)
    {
        return io_->program(at, data);
    }

    /// Erases a sector and reads it back.
    // uses-cert: stamp GOLD 7A21-EEB4-672F-49CD
    [[nodiscard]] platform::PlatformStatus eraseSector(SectorAddress at)
    {
        return io_->eraseSector(at);
    }

private:
    friend class FlashSession;

    // uses-cert: stamp GOLD AC49-EA5F-7AD0-7816
    explicit WriteSession(IFlashIo& io) noexcept : io_{&io} {}

    IFlashIo* io_;
};

/// Opens write sessions on U3.
// uses-cert: stamp GOLD 5092-1EEB-E678-6147
class FlashSession {
public:
    /// The probe is the one of this boot. The transport and the update
    /// state must outlive the gate.
    // uses-cert: stamp GOLD F3AE-6726-EC30-0949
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
