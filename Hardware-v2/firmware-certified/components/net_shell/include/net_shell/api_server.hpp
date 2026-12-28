// uses-cert: stamp-file GOLD 4FBE-4366-0464-F936
/// @file
/// Registers the application API on the HTTP server of the boot path.
///
/// Composition, in the composition root: build the ports, the command gate
/// (api::HttpCommandGate), the endpoints of net_api and the long worker,
/// pass them in an ApiEndpoints and a LongApiParts to an ApiServer over the
/// same IEspHttpApi as the boot
/// HttpServer, and call start() only after the boot HttpServer has started:
/// this class never starts the server, it only adds routes to it. Everything
/// given to it, and the ApiServer itself, must live as long as the server.
#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <span>

#include "api/route_table.hpp"
#include "boot/http_listener.hpp"
#include "boot/boot_error.hpp"
#include "boot/endpoint.hpp"
#include "boot_shell/endpoint_route.hpp"
#include "boot_shell/esp_http_api.hpp"
#include "boot_shell/shell_constants.hpp"
#include "net_shell/long_route.hpp"
#include "net_shell/slide_route.hpp"
#include "net_shell/static_page_route.hpp"
#include "net_shell/tagged_page.hpp"
#include "net_shell/long_worker.hpp"

namespace net_shell {

static_assert(api::kApiRouteCount <= boot_shell::kApplicationRouteSlots,
              "the HTTP server has no room for the API route table");

/// What the slide route is built of.
// uses-cert: stamp GOLD B750-A3DB-9DA6-C1F1
struct SlideParts {
    /// The slide received.
    const api::ISlideStore& store;
    /// Decides whether the read is admitted.
    const api::ICommandGate& gate;
};

/// The endpoints of the curve of the DAB antenna.
// uses-cert: stamp GOLD 1CC8-E773-B2E6-032E
struct CurveApiEndpoints {
    /// GET and POST of the curve.
    boot::IEndpoint& job;
    /// POST the cancel.
    boot::IEndpoint& cancel;
    /// POST the apply of the proposal.
    boot::IEndpoint& apply;
    /// POST the return to the factory line.
    boot::IEndpoint& factory;
};

/// The endpoints of the crystal job.
// uses-cert: stamp GOLD DFB9-3ECC-94CA-5AA5
struct CrystalJobApiEndpoints {
    /// GET and POST of the job.
    boot::IEndpoint& job;
    /// POST the cancel.
    boot::IEndpoint& cancel;
    /// POST the erase of the NVS record.
    boot::IEndpoint& factory;
};

/// The endpoints of the extended radio rows.
// uses-cert: stamp GOLD F0AB-4FDC-EE39-E2D1
struct RadioApiEndpoints {
    /// GET and POST of the alternate frequency following.
    boot::IEndpoint& follow;
    /// GET the signal quality.
    boot::IEndpoint& signal;
    /// GET and POST of the band sweep.
    boot::IEndpoint& spectrum;
    /// GET the slide.
    SlideParts slide;
    /// POST the antenna calibration.
    boot::IEndpoint& antenna;
    /// The curve of the DAB antenna.
    CurveApiEndpoints curve;
    /// The crystal job.
    CrystalJobApiEndpoints crystal;
};

/// The endpoints of the tuner.
// uses-cert: stamp GOLD D60F-BCDA-BA5F-217C
struct TunerApiEndpoints {
    /// GET the state.
    boot::IEndpoint& status;
    /// GET the DAB programmes.
    boot::IEndpoint& services;
    /// POST a tune.
    boot::IEndpoint& tune;
    /// POST a play.
    boot::IEndpoint& play;
    /// The extended radio routes.
    RadioApiEndpoints radio;
};

/// The endpoints of the analog domain, all POST.
// uses-cert: stamp GOLD 4597-78B1-F0EF-B700
struct AnalogApiEndpoints {
    /// Power on.
    boot::IEndpoint& on;
    /// Power off.
    boot::IEndpoint& off;
    /// Power on by itself after boot.
    boot::IEndpoint& autoOn;
    /// Power on only on a command.
    boot::IEndpoint& autoOff;
    /// The stop of a person, muted first.
    boot::IEndpoint& stop;
};

/// The endpoints of the saved stations.
// uses-cert: stamp GOLD F2E4-862F-C425-67FD
struct StationApiEndpoints {
    /// GET the list and POST a station.
    boot::IEndpoint& list;
    /// POST a removal.
    boot::IEndpoint& remove;
    /// POST a move.
    boot::IEndpoint& reorder;
    /// POST the reset of an unreadable list.
    boot::IEndpoint& reset;
    /// POST the recall of a station.
    boot::IEndpoint& tune;
};

/// The endpoints of the battery: its declaration and its reading.
// uses-cert: stamp GOLD 98A0-5CE0-7A84-E34B
struct BatteryApiEndpoints {
    /// POST that a battery is fitted.
    boot::IEndpoint& yes;
    /// POST that no battery is fitted.
    boot::IEndpoint& no;
    /// GET the reading of the gauge and of the charger.
    boot::IEndpoint& reading;
    /// GET the electrical figures.
    boot::IEndpoint& electrical;
};

/// The sources of the gzip pages; they outlive the server.
// uses-cert: stamp GOLD 1CD5-058D-1E4F-A3CC
struct PageContents {
    /// Served by GET /; the composition gives a SwitchedPage here.
    const ITaggedPageSource& board;
    /// Served by GET /update.
    const ITaggedPageSource& update;
    /// Served by GET /setup.
    const ITaggedPageSource& setup;
};

/// The endpoints of the Wi-Fi credentials, both POST.
// uses-cert: stamp GOLD 0014-D778-C057-15F0
struct WifiApiEndpoints {
    /// POST the Wi-Fi credentials.
    boot::IEndpoint& provision;
    /// POST the erase of the Wi-Fi credentials.
    boot::IEndpoint& reset;
};

/// The endpoints of Wi-Fi and system, all on the server task.
// uses-cert: stamp GOLD 8C37-E6CC-2709-158C
struct SystemApiEndpoints {
    /// The Wi-Fi credentials.
    WifiApiEndpoints wifi;
    /// POST the boot of the safe image.
    boot::IEndpoint& safe;
    /// GET and POST the standby.
    boot::IEndpoint& power;
    /// The battery declaration and reading.
    BatteryApiEndpoints battery;
    /// GET the running version.
    boot::IEndpoint& version;
    /// POST the format of a missing filesystem.
    boot::IEndpoint& fsFormat;
    /// The gzip pages.
    PageContents pages;
};

/// The endpoints of the timers and the clock.
// uses-cert: stamp GOLD 7FC5-DAA0-0662-D328
struct TimerApiEndpoints {
    /// GET and POST the sleep timer.
    boot::IEndpoint& sleep;
    /// GET the alarm table.
    boot::IEndpoint& alarms;
    /// PUT the alarm table, refused in this release.
    boot::IEndpoint& alarmRefusal;
    /// GET and POST the clock.
    boot::IEndpoint& clock;
};

/// The endpoints that change the enhancements and the test tone, all POST.
// uses-cert: stamp GOLD EAD7-2292-84BB-E0D7
struct EnhancementApiEndpoints {
    /// POST the stereo level.
    boot::IEndpoint& stereo;
    /// POST the bass level.
    boot::IEndpoint& bass;
    /// POST the test tone.
    boot::IEndpoint& beep;
    /// POST the factory sound.
    boot::IEndpoint& reset;
};

/// The endpoints that read and drive the DSP.
// uses-cert: stamp GOLD 54F0-B872-9446-97F1
struct DspApiEndpoints {
    /// GET the levels.
    boot::IEndpoint& levels;
    /// GET the meters.
    boot::IEndpoint& vu;
    /// GET the cells and PUT one.
    boot::IEndpoint& params;
    /// GET and PUT the features.
    boot::IEndpoint& features;
    /// POST that opens the bridge.
    boot::IEndpoint& bridgeOn;
    /// POST that closes it.
    boot::IEndpoint& bridgeOff;
    /// GET the EEPROM report and POST a read of it.
    boot::IEndpoint& eeprom;
};

/// Endpoints of the sound preset routes.
// uses-cert: stamp GOLD F8BE-C01D-1414-2504
struct PresetApiEndpoints {
    /// GET the bank.
    boot::IEndpoint& list;
    /// POST a recall.
    boot::IEndpoint& apply;
    /// POST a save.
    boot::IEndpoint& save;
    /// POST an erase.
    boot::IEndpoint& erase;
    /// POST the defaults.
    boot::IEndpoint& defaults;
};

/// Endpoints of the ESP32 I2S option of the board.
// uses-cert: stamp GOLD 11E4-A44C-12B0-A86E
struct EspI2sApiEndpoints {
    /// GET the option.
    boot::IEndpoint& query;
    /// POST that stores on.
    boot::IEndpoint& on;
    /// POST that stores off.
    boot::IEndpoint& off;
};

/// The endpoints of the Bluetooth commands, all POST.
// uses-cert: stamp GOLD 3316-7E74-352B-AE4C
struct BluetoothCommandEndpoints {
    /// Opens the pairing window.
    boot::IEndpoint& pair;
    /// Closes it.
    boot::IEndpoint& pairStop;
    /// Drops the connection.
    boot::IEndpoint& disconnect;
    /// Keeps the reconnection attempts.
    boot::IEndpoint& autoReconnect;
};

/// The endpoints of the Bluetooth rows.
// uses-cert: stamp GOLD 3397-0D4D-D914-637A
struct BluetoothApiEndpoints {
    /// GET the state of the module.
    boot::IEndpoint& status;
    /// GET the paired devices.
    boot::IEndpoint& paired;
    /// GET and POST the codec.
    boot::IEndpoint& codec;
    /// GET, POST and DELETE the saved speaker.
    boot::IEndpoint& speaker;
    /// The commands.
    BluetoothCommandEndpoints commands;
};

/// The endpoints of the mixer, the equalizer and the outputs.
// uses-cert: stamp GOLD EF6B-7C15-A1D1-EC29
struct MixingApiEndpoints {
    /// GET and PUT of the mixer.
    boot::IEndpoint& mixer;
    /// GET, POST, PUT and DELETE of its scenes.
    boot::IEndpoint& scenes;
    /// GET, PUT, POST and DELETE of the equalizer.
    boot::IEndpoint& equalizer;
    /// GET and PUT of the speaker's output.
    boot::IEndpoint& speaker;
    /// GET and PUT of the optical output.
    boot::IEndpoint& toslink;
    /// GET and PUT of the ESP32 output.
    boot::IEndpoint& esp32;
};

/// The endpoints of the sound, of the DSP and of the Bluetooth output.
// uses-cert: stamp GOLD F559-D5BD-28CF-9E10
struct AudioApiEndpoints {
    /// GET and PUT of the audio profile.
    boot::IEndpoint& profile;
    /// The enhancements.
    EnhancementApiEndpoints enhancement;
    /// The DSP.
    DspApiEndpoints dsp;
    /// The sound presets.
    PresetApiEndpoints presets;
    /// The board option.
    EspI2sApiEndpoints espI2s;
    /// The Bluetooth module.
    BluetoothApiEndpoints bluetooth;
    /// Mixer, equalizer and outputs.
    MixingApiEndpoints mixing;
};

/// The endpoints of the application API, grouped by topic.
// uses-cert: stamp GOLD C622-708C-D86E-6CF0
struct ApiEndpoints {
    /// The tuner.
    TunerApiEndpoints tuner;
    /// The sound.
    AudioApiEndpoints audio;
    /// The saved stations.
    StationApiEndpoints stations;
    /// GET the diagnostics.
    boot::IEndpoint& diag;
    /// The analog domain.
    AnalogApiEndpoints analog;
    /// Wi-Fi and system.
    SystemApiEndpoints system;
    /// Timers and clock.
    TimerApiEndpoints timer;
};

/// The long endpoints of the radio, all POST.
// uses-cert: stamp GOLD 97A8-E8F7-FC42-0A4F
struct RadioLongEndpoints {
    /// The seek.
    api::ILongEndpoint& seek;
    /// The search of one station.
    api::ILongEndpoint& stationScan;
    /// The scan of a band.
    api::ILongEndpoint& bandScan;
    /// The measure of the crystal.
    api::ILongEndpoint& xtalMeasure;
    /// The confirmation of the crystal.
    api::ILongEndpoint& xtalCalibrate;
};

/// The long endpoints of the Bluetooth module, all POST.
// uses-cert: stamp GOLD 2F02-D63A-17F1-BCD3
struct BluetoothLongEndpoints {
    /// Switches the module on.
    api::ILongEndpoint& enable;
    /// Switches it off.
    api::ILongEndpoint& disable;
    /// The search of speakers.
    api::ILongEndpoint& scan;
    /// The connection to a speaker.
    api::ILongEndpoint& connect;
    /// The connection to the saved speaker.
    api::ILongEndpoint& reconnect;
};

/// What the long routes are built of; everything outlives the server.
// uses-cert: stamp GOLD F1B1-455B-A399-E1F1
struct LongApiParts {
    /// Completes the long operations.
    ILongWorker& worker;
    /// Holds a request while it is completed.
    boot_shell::IDeferringApi& deferring;
    /// POST the search of the networks.
    api::ILongEndpoint& wifiScan;
    /// The radio.
    RadioLongEndpoints radio;
    /// The Bluetooth module.
    BluetoothLongEndpoints bluetooth;
};

/// Serves every row of api::kApiRouteTable with its endpoint.
// uses-cert: stamp GOLD 3D3A-F365-D308-0631
class ApiServer final : public boot::IHttpListener {
public:
    /// Uses the seam, the endpoints and the long parts, which must outlive
    /// the server.
    ApiServer(boot_shell::IEspHttpApi& http, const ApiEndpoints& endpoints,
              const LongApiParts& parts);

    /// Registers the routes on the listening server. Stops at the first
    /// refusal and answers ListenFailed; a later call resumes at that row,
    /// since the server refuses a route it already has.
    [[nodiscard]] std::expected<void, boot::BootError> start() override;

    /// True once at least one request of the API has been answered.
    [[nodiscard]] bool isServing() const noexcept;

private:
    [[nodiscard]] boot_shell::IEspHttpHandler& handlerOf(std::size_t row);

    boot_shell::IEspHttpApi& http_;
    std::array<boot_shell::EndpointRoute, api::kEndpointRouteCount> routes_;
    SlideRoute slide_;
    std::array<StaticPageRoute, api::kPageRouteCount> pages_;
    std::array<LongRoute, api::kLongRouteCount> longRoutes_;
    /// Rows of the tables registered so far.
    std::size_t registered_ = 0;
};

}  // namespace net_shell
