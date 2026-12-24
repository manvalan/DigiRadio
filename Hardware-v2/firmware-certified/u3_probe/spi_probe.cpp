// uses-cert: stamp-file GOLD 32F3-5356-F6F6-193E
/// @file
/// Bus, device, wake, two reads, and everything given back.
#include "spi_probe.hpp"

#include <algorithm>
#include <array>
#include <span>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_private/gpio.h"
#include "esp_rom_gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "pad_state.hpp"
#include "platform_shell/bus_constants.hpp"
#include "storage/spi_nor_constants.hpp"
#include "storage/u3_constants.hpp"
#include "storage/u3_reader.hpp"

namespace u3probe {
namespace {

/// Opcode and at most the three ID bytes.
using Frame = std::array<std::uint8_t, 1 + storage::kJedecIdBytes>;

/// The Q input signal of the controller.
// uses-cert: stamp GOLD FFDD-272F-6229-89B0
std::uint32_t qSignalOf(spi_host_device_t host) noexcept
{
    return host == SPI2_HOST ? SPI2_Q_PAD_IN_IDX : SPI3_Q_PAD_IN_IDX;
}

/// The opcode of a read: one of the two, whatever the value.
// uses-cert: stamp GOLD BF22-031E-5189-7B89
std::uint8_t opcodeOf(storage::U3ReadCommand command) noexcept
{
    return command == storage::U3ReadCommand::JedecId
               ? storage::kOpReadJedecId
               : storage::kOpReadStatus;
}

/// The device of one probe and where its answers land.
// uses-cert: stamp GOLD 07B1-B1A4-13F2-79D9
struct Device {
    spi_device_handle_t handle;
    RxStore store;
};

/// One full duplex polling frame; reply gets the bytes after the opcode.
// uses-cert: stamp GOLD 559F-0476-0364-0BAC
esp_err_t readFrame(const Device& device, storage::U3ReadCommand command,
                    std::span<std::uint8_t> reply)
{
    const Frame out{opcodeOf(command)};
    Frame in{};
    spi_transaction_t transaction{};
    transaction.length = (1 + reply.size()) * platform_shell::kBitsPerByte;
    transaction.rxlength = transaction.length;
    transaction.tx_buffer = out.data();
    if (device.store == RxStore::InTransaction) {
        transaction.flags = SPI_TRANS_USE_RXDATA;
    } else {
        transaction.rx_buffer = in.data();
    }
    const esp_err_t code =
        spi_device_polling_transmit(device.handle, &transaction);
    if (device.store == RxStore::InTransaction) {
        std::ranges::copy(transaction.rx_data, in.begin());
    }
    std::ranges::copy_n(in.begin() + 1, reply.size(), reply.begin());
    return code;
}

/// AB, then the wait of the old path.
// uses-cert: stamp GOLD F29D-6A77-42F9-5AE6
esp_err_t wake(const Device& device)
{
    const std::array<std::uint8_t, 1> out{storage::kOpReleasePowerDown};
    spi_transaction_t transaction{};
    transaction.length = out.size() * platform_shell::kBitsPerByte;
    transaction.tx_buffer = out.data();
    const esp_err_t code =
        spi_device_polling_transmit(device.handle, &transaction);
    vTaskDelay(pdMS_TO_TICKS(storage::kReleaseWaitMs));
    return code;
}

/// Wake, ID, status; the first failure stops.
// uses-cert: stamp GOLD E420-968B-0DBB-68E9
esp_err_t readAll(const Device& device, ProbeResult& result)
{
    std::array<std::uint8_t, storage::kJedecIdBytes> id{};
    std::array<std::uint8_t, 1> status{};
    esp_err_t code = wake(device);
    if (code == ESP_OK) {
        code = readFrame(device, storage::U3ReadCommand::JedecId, id);
    }
    if (code == ESP_OK) {
        code = readFrame(device, storage::U3ReadCommand::ReadStatus, status);
    }
    result.id = storage::parseJedecId(id);
    result.status = status.front();
    return code;
}

/// The bus of the old path, on the controller and DMA of the variant.
// uses-cert: stamp GOLD 1852-58B9-ADBB-ABCA
esp_err_t openBus(const SpiVariant& variant)
{
    const auto& pins = storage::kU3BusSetup.pins;
    spi_bus_config_t config{};
    config.mosi_io_num = pins.mosi.value();
    config.miso_io_num = pins.miso.value();
    config.sclk_io_num = pins.sclk.value();
    config.quadwp_io_num = GPIO_NUM_NC;
    config.quadhd_io_num = GPIO_NUM_NC;
    if (variant.dma != SPI_DMA_DISABLED) {
        config.max_transfer_sz =
            static_cast<int>(storage::kU3MaxTransfer.value());
    }
    return spi_bus_initialize(variant.host, &config, variant.dma);
}

/// Probe (d): GPIO function, input enable and matrix route, set by hand.
// uses-cert: stamp GOLD AF90-570F-B3A3-A94F
void routeAgain(const SpiVariant& variant)
{
    const auto miso = static_cast<gpio_num_t>(
        storage::kU3BusSetup.pins.miso.value());
    static_cast<void>(gpio_func_sel(miso, PIN_FUNC_GPIO));
    static_cast<void>(gpio_input_enable(miso));
    esp_rom_gpio_connect_in_signal(miso, qSignalOf(variant.host), false);
}

/// Adds the device of the old path, reads through it and removes it.
// uses-cert: stamp GOLD BB5A-280C-1F1B-9750
esp_err_t readOnBus(const SpiVariant& variant, ProbeResult& result)
{
    spi_device_interface_config_t config{};
    config.clock_speed_hz = storage::kU3RawDevice.clock.value();
    config.spics_io_num = storage::kU3RawDevice.cs.value();
    config.queue_size = storage::kU3RawDevice.queue.transactions;
    Device device{nullptr, variant.store};
    esp_err_t code =
        spi_bus_add_device(variant.host, &config, &device.handle);
    if (code != ESP_OK) {
        return code;
    }
    result.pad = readPadState(qSignalOf(variant.host));
    code = readAll(device, result);
    const esp_err_t removed = spi_bus_remove_device(device.handle);
    return code != ESP_OK ? code : removed;
}

}  // namespace

// uses-cert: stamp GOLD 7F29-C32B-03AF-5E6D
ProbeResult probeSpi(const SpiVariant& variant)
{
    ProbeResult result{variant.label, ESP_OK, 0, {}, {}};
    result.error = openBus(variant);
    if (result.error != ESP_OK) {
        return result;
    }
    if (variant.routing == MisoRouting::SetAgain) {
        routeAgain(variant);
    }
    const esp_err_t read = readOnBus(variant, result);
    const esp_err_t freed = spi_bus_free(variant.host);
    result.error = read != ESP_OK ? read : freed;
    return result;
}

}  // namespace u3probe
