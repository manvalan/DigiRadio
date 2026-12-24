// uses-cert: stamp-file GOLD 4821-664F-1608-82A4
/// @file
/// Values of the FSC-BT1058 AT interface: the lines the board sends and the
/// limits of the device name. Everything here is a fact of the module or of
/// its use in the board, kept apart from the code that sends it.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace bt1058 {

/// Longest device name in bytes.
constexpr std::size_t kBtNameMaxBytes = 31;

/// First and last character of the printable ASCII range of a name.
constexpr char kBtFirstPrintable = ' ';
constexpr char kBtLastPrintable = '~';

/// Character that ends the name in the AT line, so a name must not hold it.
constexpr char kBtFieldSeparator = ',';

/// End of every AT line.
constexpr char kBtLineEnd[] = "\r\n";

/// Lines without arguments, with the line end.
constexpr char kAtPing[] = "AT\r\n";
constexpr char kAtVersion[] = "AT+VER\r\n";
constexpr char kAtAddress[] = "AT+ADDR\r\n";
constexpr char kAtNameGet[] = "AT+NAME\r\n";
constexpr char kAtModeGet[] = "AT+MODCFG\r\n";
constexpr char kAtAuxGet[] = "AT+AUXCFG\r\n";
constexpr char kAtI2sGet[] = "AT+I2SCFG\r\n";
constexpr char kAtPairOn[] = "AT+PAIR=1\r\n";
constexpr char kAtPairOff[] = "AT+PAIR=0\r\n";
constexpr char kAtA2dpStatus[] = "AT+A2DPSTAT\r\n";
constexpr char kAtA2dpDisconnect[] = "AT+A2DPDISC\r\n";
constexpr char kAtA2dpAudioOn[] = "AT+A2DPAUDIO=1\r\n";
constexpr char kAtA2dpAudioOff[] = "AT+A2DPAUDIO=0\r\n";
constexpr char kAtReboot[] = "AT+REBOOT\r\n";

/// Settings the board needs, as the legacy driver sent them and as the
/// module manual is still to confirm: MODCFG 1 (source), AUXCFG 3 (I2S
/// input), I2SCFG 35 (slave, 48 kHz, left aligned, 1 bit delay, 24 bit).
constexpr char kAtModeSetSource[] = "AT+MODCFG=1\r\n";
constexpr char kAtAuxSetI2s[] = "AT+AUXCFG=3\r\n";
constexpr char kAtI2sSetSlave48k[] = "AT+I2SCFG=35\r\n";

/// Asks the role of a firmware without MODCFG.
constexpr char kAtProfileGet[] = "AT+PROFILE\r\n";

/// Start of the name line, and the two endings that say whether the module
/// adds the end of its address to the name.
constexpr char kAtNameSetPrefix[] = "AT+NAME=";
constexpr char kAtNameNoSuffix[] = ",0\r\n";
constexpr char kAtNameMacSuffix[] = ",1\r\n";

/// Longest line of the module that is kept, in bytes. A longer one is
/// dropped whole and counted, so that a noisy UART never grows a buffer. A
/// +SCAN line may carry a name of 248 bytes.
constexpr std::size_t kBtLineMaxBytes = 320;

/// Lines that wait to be read; one more is dropped and counted.
constexpr std::size_t kBtPendingLinesMax = 16;

/// Replies of the module.
constexpr char kReplyOk[] = "OK";
constexpr char kReplyError[] = "ERROR";

/// Start of an event or of a value line, and what separates its key.
constexpr char kReplyPlus = '+';
constexpr char kReplyEquals = '=';

/// Keys of the lines that have their own meaning.
constexpr char kKeyVersion[] = "VER";
constexpr char kKeyDeviceStatus[] = "DEVSTAT";
constexpr char kKeyA2dpStatus[] = "A2DPSTAT";
constexpr char kKeyPair[] = "PAIR";
/// The remote control keys of the speaker, sent with no value, and the state
/// of its playback: 0 stopped, 1 playing, 2 paused.
constexpr char kKeyRemotePlay[] = "CTPLAY";
constexpr char kKeyRemotePause[] = "CTPAUSE";
constexpr char kKeyRemoteStop[] = "CTSTOP";
constexpr char kKeyPlayStatus[] = "PLAYSTAT";
constexpr std::uint32_t kPlayStatusStopped = 0;
constexpr std::uint32_t kPlayStatusPlaying = 1;
constexpr std::uint32_t kPlayStatusPaused = 2;

/// Bits of the published word of the speaker that hold its state; the
/// instant of its change takes the rest.
constexpr unsigned kBtListeningStateBits = 8;

/// The lines of the stream the module sends by itself.
constexpr char kKeyI2sRate[] = "I2SSR";
constexpr char kKeyA2dpRate[] = "A2DPSR";
constexpr char kKeyA2dpEncoder[] = "A2DPENC";
/// Values of +A2DPENC: 1 SBC, 2 AAC, as boot::A2dpCodec numbers them.
constexpr std::uint32_t kA2dpEncoderFirst = 1;
constexpr std::uint32_t kA2dpEncoderLast = 2;

/// Highest count of the lines of the format dropped as not valid.
constexpr std::uint16_t kBtDiscardedLinesMax = 65535;

/// Highest value of +A2DPSTAT: 0 unsupported, 1 standby, 2 connecting,
/// 3 connected, 4 streaming, 5 paused in the manual, streaming on V2.1.2.
constexpr unsigned kA2dpStatusMax = 5;

/// The +A2DPSTAT a connection ends with, the audio running.
constexpr unsigned kA2dpStatusSettled = 5;

/// Characters that end a line, and the ones trimmed around it.
constexpr char kLineEndChars[] = "\r\n";
constexpr char kTrimChars[] = " \t\r\n";

/// Time RESET and SYS_CTRL stay low in the normal power-up, in ms.
constexpr std::uint32_t kBtResetLowMs = 100;

/// Time they stay low when the module did not answer the last time: long
/// enough for its own reset protection to power it down completely.
constexpr std::uint32_t kBtRecoveryResetLowMs = 2500;

/// Time the module has to say it is alive after the pins went high, in ms:
/// its banner, or OK to an AT. The legacy driver waited as long.
constexpr std::uint32_t kBtBannerTimeoutMs = 25000;

/// Time after the pins went high before the first AT is sent, and between
/// two ATs, in ms.
constexpr std::uint32_t kBtFirstPingMs = 5000;
constexpr std::uint32_t kBtPingPeriodMs = 1000;

/// Time to wait after a failed power-up before the next one, in ms.
constexpr std::uint32_t kBtRetryPauseMs = 30000;

/// The pauses after one, two, three... failures in a row, in ms; the last
/// one is the ceiling.
inline constexpr auto kBtRetryPausesMs = std::to_array<std::uint32_t>(
    {kBtRetryPauseMs, 60000, 120000, 300000});

}  // namespace bt1058
