// uses-cert: stamp-file GOLD B76F-FFB2-B36B-1374
/// @file
/// The JSON of the USB.
#include "usb/usb_health.hpp"

#include <string>

#include "boot/json_writer.hpp"
#include "usb/usb_constants.hpp"
#include "usb/usb_words.hpp"

namespace usb {

namespace {

/// The object of the view, members in the order of the plan.
// uses-cert: stamp GOLD 4245-09A4-9CC5-7AED
std::string jsonOf(const UsbHealthView& view)
{
    boot::JsonObjectBuilder json;
    json.addText(kCableField, wordOf(view.cable));
    json.addText(kLinkField, wordOf(view.link));
    json.addText(kSpeedField, wordOf(view.speed));
    json.addText(kChipField, textOf(view.chip));
    json.addText(kDownloadField, wordOf(view.lastDownload));
    return json.str();
}

}  // namespace

// uses-cert: stamp GOLD 68FE-A921-6753-36C5
void UsbHealth::publish(const UsbHealthView& view)
{
    const std::lock_guard lock{mutex_};
    view_ = view;
}

// uses-cert: stamp GOLD F240-4543-0C40-7E0E
boot::SectionName UsbHealth::name() const
{
    return boot::SectionName::fixed(kUsbSectionName);
}

// uses-cert: stamp GOLD 6EDD-A1F6-2D72-687F
std::optional<boot::SectionValue> UsbHealth::renderValue() const
{
    std::optional<UsbHealthView> view;
    {
        const std::lock_guard lock{mutex_};
        view = view_;
    }
    if (!view.has_value()) {
        return std::nullopt;
    }
    return boot::sectionValueOrNone(jsonOf(*view));
}

}  // namespace usb
