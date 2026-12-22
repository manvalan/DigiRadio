// uses-cert: stamp-file GOLD 5E5E-A4E2-6D79-7BE2
/// @file
/// Endpoint that records the consent to confirm the running image.
#pragma once

#include "boot/confirm_consent.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"

namespace boot {

/// Changes the consent on POST and answers with it. The body "granted", or no
/// body, gives it, only once the hour and the checks are matured; the body
/// "withheld" takes it back. A confirmed image takes neither. It has no
/// access to the boot control: it cannot confirm an image. Any other method
/// changes nothing.
// uses-cert: stamp GOLD 1C84-CCD1-FC77-76E9
class ConsentEndpoint final : public IEndpoint {
public:
    /// Binds the endpoint to the consent and to the progress of the
    /// confirmation, which must outlive it.
    ConsentEndpoint(IConfirmConsent& consent,
                    ConfirmProgress& progress) noexcept;

    /// Changes the consent on POST, or refuses.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;

private:
    [[nodiscard]] HttpResponse apply(ConfirmConsent asked);

    IConfirmConsent& consent_;
    ConfirmProgress& progress_;
};

}  // namespace boot
