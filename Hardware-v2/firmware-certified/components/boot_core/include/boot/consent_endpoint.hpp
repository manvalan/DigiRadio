// uses-cert: stamp-file GOLD 7523-B00D-4EEB-028C
/// @file
/// Endpoint that records the consent to confirm the running image.
#pragma once

#include "boot/confirm_consent.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"

namespace boot {

/// Gives the consent on POST and answers with it. It has no access to the
/// boot control: it cannot confirm an image. Any other method changes nothing.
// uses-cert: stamp GOLD 2884-6600-09ED-C1D3
class ConsentEndpoint final : public IEndpoint {
public:
    /// Binds the endpoint to the consent, which must outlive it.
    explicit ConsentEndpoint(IConfirmConsent& consent) noexcept;

    /// Records the consent on POST, or refuses.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;

private:
    IConfirmConsent& consent_;
};

}  // namespace boot
