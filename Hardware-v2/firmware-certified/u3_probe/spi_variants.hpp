// uses-cert: stamp-file GOLD 5713-6B02-8FDB-0C05
/// @file
/// The five ways U3 is read through SPI. This file holds values only.
#pragma once

#include <array>
#include <cstdint>

#include "driver/spi_common.h"
#include "soc/gpio_sig_map.h"

namespace u3probe {

/// Who routes DO to the Q input of the host.
enum class MisoRouting : std::uint8_t {
    /// spi_bus_initialize alone.
    DriverOnly,
    /// spi_bus_initialize, then the pad and the matrix set again by hand.
    SetAgain,
};

/// Where the driver puts the bytes read.
enum class RxStore : std::uint8_t {
    /// In the buffer of the caller.
    Buffer,
    /// In rx_data of the transaction.
    InTransaction,
};

/// One way of reading.
// uses-cert: stamp GOLD CAEB-2C08-1B4B-62F5
struct SpiVariant {
    /// Its letter.
    char label;
    /// The controller.
    spi_host_device_t host;
    /// Its DMA.
    spi_dma_chan_t dma;
    /// The route of DO.
    MisoRouting routing;
    /// Where the answer lands.
    RxStore store;
};

/// In the order they run; (b) is the path that read 00 00 00.
inline constexpr std::array kSpiVariants{
    SpiVariant{'b', SPI3_HOST, SPI_DMA_CH_AUTO, MisoRouting::DriverOnly,
               RxStore::Buffer},
    SpiVariant{'c', SPI3_HOST, SPI_DMA_DISABLED, MisoRouting::DriverOnly,
               RxStore::Buffer},
    SpiVariant{'d', SPI3_HOST, SPI_DMA_DISABLED, MisoRouting::SetAgain,
               RxStore::Buffer},
    SpiVariant{'e', SPI2_HOST, SPI_DMA_DISABLED, MisoRouting::DriverOnly,
               RxStore::Buffer},
    SpiVariant{'f', SPI3_HOST, SPI_DMA_DISABLED, MisoRouting::DriverOnly,
               RxStore::InTransaction}};

}  // namespace u3probe
