// uses-cert: stamp-file GOLD AC26-CAA6-C66C-CCFF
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

namespace boot {

/// Receives a new image on the OTA path and writes it into the slot that is
/// neither running nor safe. The write is checked twice, once when the slot
/// is chosen and once right before the first byte, so a changed table can
/// never send bytes into the safe image.
// uses-cert: stamp GOLD 6FC2-CD9E-7B52-55A3
class OtaEndpoint {
public:
    /// Binds the endpoint to the slot table, the sink and the boot control.
    OtaEndpoint(ISlotTable& slots, IOtaSink& sink,
                IBootControl& control) noexcept;

    /// Stores the body as the new image and boots it; answers the request.
    /// With a restart pending the answer is a conflict and nothing is
    /// written: the slot just activated must stay as it is.
    [[nodiscard]] HttpResponse upload(IBodyReader& body);

private:
    [[nodiscard]] std::expected<void, EndpointFailure> transfer(
        IBodyReader& body, std::size_t length);
    [[nodiscard]] std::expected<std::uint8_t, EndpointFailure> chooseTarget();
    [[nodiscard]] std::expected<std::uint8_t, EndpointFailure> confirmTarget(
        std::uint8_t target);
    [[nodiscard]] std::expected<SlotInfo, EndpointFailure> describeSlot(
        std::uint8_t index);
    [[nodiscard]] std::expected<void, EndpointFailure> streamBody(
        IBodyReader& body, OtaSession& session);
    [[nodiscard]] std::expected<void, EndpointFailure> commit(
        OtaSession& session, std::uint8_t target);

    ISlotTable& slots_;
    IOtaSink& sink_;
    IBootControl& control_;
};

}  // namespace boot
