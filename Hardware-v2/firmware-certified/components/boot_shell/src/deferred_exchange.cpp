// uses-cert: stamp-file GOLD 7059-78ED-99DB-6705
/// @file
/// The one way a held request is ended.

#include "boot_shell/deferred_exchange.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 4541-BFF0-5C8D-CDA4
void replyAndRelease(IDeferredExchange& exchange,
                     const boot::HttpResponse& response)
{
    static_cast<void>(exchange.reply(response));
    exchange.release();
}

}  // namespace boot_shell
