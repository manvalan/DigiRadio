// uses-cert: stamp-file GOLD B5A4-024C-2B8C-D8A2
/// @file
/// Values of the recovery image. This file holds values only.
#pragma once

#include <cstddef>
#include <cstdint>

namespace recovery_app {

/// The one route of the tracer bullet; it only reads.
constexpr char kStatusPath[] = "/api/safe/status";

/// Fixed answer of the status route.
constexpr char kStatusBody[] = R"({"app":"digiradio-recovery","step":"R.00"})";

/// Name announced on mDNS. R.6 replaces it with the name of the production.
constexpr char kHostName[] = "digiradio-recovery";

/// Network of the access point. Deliberately not the "SAFE" name: this
/// image is not a recovery image yet.
constexpr char kApName[] = "DigiRadio-R00";

/// Characters of the throwaway passphrase of the access point.
constexpr std::size_t kApPassphraseChars = 32;

/// Characters the throwaway passphrase is drawn from.
constexpr char kApAlphabet[] = "abcdefghijklmnopqrstuvwxyz";

/// Radio channel of the access point.
constexpr std::uint8_t kApChannel = 1;

/// Stations the access point accepts.
constexpr std::uint8_t kApStations = 1;

}  // namespace recovery_app
