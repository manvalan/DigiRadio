// uses-cert: stamp-file GOLD A6F9-E9AB-1777-42F8
/// @file
/// Endpoint that receives a firmware image and boots it from the other slot.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>

#include "boot/body_reader.hpp"
#include "boot/boot_control.hpp"
#include "boot/endpoint_response.hpp"
#include "boot/http_types.hpp"
#include "boot/ota_session.hpp"
#include "boot/ota_sink.hpp"
#include "boot/slot_info.hpp"
#include "boot/slot_table.hpp"
#include "boot/update_power.hpp"

namespace boot {

/// Receives a new image on the OTA path and writes it into the slot that is
/// neither running nor safe. The write is checked twice, once when the slot
/// is chosen and once right before the first byte, so a changed table can
/// never send bytes into the safe image.
// uses-cert: stamp GOLD 9BF1-C0BE-9372-AB52
class OtaEndpoint {
public:
    /// Binds the endpoint to the slot table, the sink, the boot control and
    /// the power an update needs; all outlive it.
    OtaEndpoint(ISlotTable& slots, IOtaSink& sink, IBootControl& control,
                const IUpdatePower& power) noexcept;

    /// Stores the body as the new image and boots it; answers the request.
    /// With a restart pending the answer is a conflict and nothing is
    /// written: the slot just activated must stay as it is. On a low
    /// battery the answer is a conflict too: an update cut short by a flat
    /// cell would leave half an image. While the recovery image is being
    /// installed the answer is the conflict recovery_installing.
    [[nodiscard]] HttpResponse upload(IBodyReader& body);

private:
    [[nodiscard]] std::expected<void, EndpointFailure> transfer(
        IBodyReader& body, core::Size<core::bytes> length);
    [[nodiscard]] std::expected<core::SlotIndex, EndpointFailure>
    chooseTarget();
    [[nodiscard]] std::expected<core::SlotIndex, EndpointFailure> confirmTarget(
        core::SlotIndex target);
    [[nodiscard]] std::expected<SlotInfo, EndpointFailure> describeSlot(
        SlotNumber number);
    [[nodiscard]] std::expected<void, EndpointFailure> streamBody(
        IBodyReader& body, OtaSession& session);
    [[nodiscard]] std::expected<void, EndpointFailure> commit(
        OtaSession& session, core::SlotIndex target);

    ISlotTable& slots_;
    IOtaSink& sink_;
    IBootControl& control_;
    const IUpdatePower& power_;
};

}  // namespace boot
