// uses-cert: stamp-file GOLD 2155-6DA2-6525-B062
/// @file
/// Reference by hand, then the SPI variants.
#include "probe_run.hpp"

#include <array>

#include "esp_err.h"
#include "soc/gpio_sig_map.h"

#include "pad_state.hpp"
#include "spi_probe.hpp"
#include "storage/u3_read_constants.hpp"
#include "storage/u3_reader.hpp"
#include "storage/u3_recovery.hpp"

namespace u3probe {
namespace {

static_assert(1 + kSpiVariants.size() == kProbeCount);

/// Status then ID, as the existing reader asks them; pads claimed.
// uses-cert: stamp GOLD 7F89-B83D-5899-6374
void readByHand(storage::IU3ReadPins& pins, ProbeResult& result)
{
    std::array<std::uint8_t, 1> status{};
    std::array<std::uint8_t, storage::kJedecIdBytes> id{};
    storage::readU3Frame(pins, storage::U3ReadCommand::ReadStatus, status);
    pins.delay(storage::kStatusGapWait);
    storage::readU3Frame(pins, storage::U3ReadCommand::JedecId, id);
    result.status = status.front();
    result.id = storage::parseJedecId(id);
}

/// Probe (a).
// uses-cert: stamp GOLD 895E-0FA3-A4E3-6A1B
ProbeResult probeByHand(storage::IU3ReadPins& pins)
{
    ProbeResult result{kBitBangLabel, ESP_OK, 0, {}, {}};
    if (storage::recoverU3(pins)) {
        result.pad = readPadState(SPI3_Q_PAD_IN_IDX);
        readByHand(pins, result);
    } else {
        result.error = ESP_FAIL;
    }
    pins.park();
    return result;
}

/// The recovery, the pads released, then the SPI read.
// uses-cert: stamp GOLD DE10-91B4-D45B-5A8E
ProbeResult probeAfterRecovery(storage::IU3ReadPins& pins,
                               const SpiVariant& variant)
{
    const bool recovered = storage::recoverU3(pins).has_value();
    pins.park();
    if (!recovered) {
        return ProbeResult{variant.label, ESP_FAIL, 0, {}, {}};
    }
    return probeSpi(variant);
}

}  // namespace

// uses-cert: stamp GOLD F3BA-5A37-A0D1-6326
void runProbes(storage::IU3ReadPins& pins, ProbeRecord& record)
{
    record.keep(0, probeByHand(pins));
    std::size_t place = 1;
    for (const SpiVariant& variant : kSpiVariants) {
        record.keep(place, probeAfterRecovery(pins, variant));
        ++place;
    }
    record.publish();
}

}  // namespace u3probe
