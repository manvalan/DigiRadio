// uses-cert: stamp-file GOLD 50BE-E715-6A5F-AE25
/// @file
/// The injection of a DAB tune.

#include "radio/tune_injection.hpp"

namespace radio {

// uses-cert: stamp GOLD 9027-9CC9-49BA-1886
TuneInjection injectionOf(const ITuneInjection* port) noexcept
{
    return port == nullptr ? TuneInjection::Automatic : port->injection();
}

}  // namespace radio
