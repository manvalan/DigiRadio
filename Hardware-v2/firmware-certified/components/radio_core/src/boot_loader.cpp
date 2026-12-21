// uses-cert: stamp-file GOLD 7D21-7A96-2C7E-EB31
/// @file
/// Boot of the Si4684.

#include "radio/boot_loader.hpp"

#include "radio/image_verifier.hpp"

namespace radio {

// uses-cert: stamp GOLD CE68-1674-10F5-E4E0
BootLoader::BootLoader(const BootPorts& ports,
                       const BootImages& images,
                       const PowerUpParams& params) noexcept
    : ports_(ports), images_(images), params_(params)
{
}

// uses-cert: stamp GOLD 5A80-8DEB-295D-C6AB
RadioStatus BootLoader::boot(Band band)
{
    const RadioStatus checked = checkImages(band);
    if (!checked) {
        state_ = BootState::failed(checked.error());
    }
    return checked;
}

// uses-cert: stamp GOLD D7E9-894F-BE3E-7F86
const BootState& BootLoader::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD 393D-63D7-FB74-9C61
const BootReport& BootLoader::report() const noexcept
{
    return report_;
}

// uses-cert: stamp GOLD 0537-2A09-F0A3-33AC
RadioStatus BootLoader::checkImages(Band band)
{
    return ImageVerifier::verify(images_.patch, scratch_).and_then([&] {
        return ImageVerifier::verify(images_.application(band), scratch_);
    });
}

}  // namespace radio
