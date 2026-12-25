// uses-cert: stamp-file GOLD EFAC-1AAF-00DA-5411
/// @file
/// ESP-IDF forwarder of the edge interrupt. The handler only reads the level
/// and the time and writes them into the ring; gpio_get_level is in IRAM by
/// CONFIG_GPIO_CTRL_FUNC_IN_IRAM.

#include "boot_shell/idf_gpio_isr_api.hpp"

#include <new>

#include "boot/boot_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_intr_alloc.h"
#include "esp_timer.h"

namespace boot_shell {

namespace {

/// What the handler of one pin works on.
// uses-cert: stamp GOLD 5E22-F1C8-ED4E-5B83
struct Watch {
    /// The pin.
    gpio_num_t pin;
    /// Where its edges go.
    button::EdgeRing ring{};
};

/// The level and the time of one edge into the ring.
// uses-cert: stamp GOLD 7E26-E1A4-ECD6-F068
void IRAM_ATTR onEdge(void* context)
{
    Watch* watch = static_cast<Watch*>(context);
    watch->ring.push(esp_timer_get_time(),
                     gpio_get_level(watch->pin) == boot::kButtonPressedLevel
                         ? boot::ButtonLevel::Pressed
                         : boot::ButtonLevel::Released);
}

/// The interrupt service of the GPIO pins, in IRAM; it may be there already.
// uses-cert: stamp GOLD 4FA3-FB7F-3E9E-9CC4
esp_err_t installService() noexcept
{
    const esp_err_t code = gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
    return code == ESP_ERR_INVALID_STATE ? ESP_OK : code;
}

/// The handler of the pin on both edges.
// uses-cert: stamp GOLD 6FEB-5135-9888-6BDD
esp_err_t attach(Watch& watch) noexcept
{
    esp_err_t code = installService();
    if (code == ESP_OK) {
        code = gpio_set_intr_type(watch.pin, GPIO_INTR_ANYEDGE);
    }
    // Adding the handler enables the interrupt; it is the last call, so a
    // failure never leaves a handler over memory given back.
    return code == ESP_OK
               ? gpio_isr_handler_add(watch.pin, &onEdge, &watch)
               : code;
}

}  // namespace

// uses-cert: stamp GOLD 86E0-9BF3-44DF-1141
EspResult<button::EdgeRing*> IdfGpioIsrApi::watchBothEdges(std::uint8_t pin)
{
    void* memory = heap_caps_malloc(sizeof(Watch),
                                    MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (memory == nullptr) {
        return std::unexpected(ESP_ERR_NO_MEM);
    }
    Watch* watch = new (memory) Watch{static_cast<gpio_num_t>(pin)};
    const esp_err_t code = attach(*watch);
    if (code != ESP_OK) {
        heap_caps_free(memory);
    }
    return valueOf(code, &watch->ring);
}

}  // namespace boot_shell
