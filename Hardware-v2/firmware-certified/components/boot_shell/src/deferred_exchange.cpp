// uses-cert: stamp-file GOLD AC05-46D6-941D-A1F7
/// @file
/// The one way a held request is ended.

#include "boot_shell/deferred_exchange.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD A6A4-5CDF-957C-3EFA
void replyAndRelease(IDeferredExchange& exchange,
                     const boot::HttpResponse& response)
{
    static_cast<void>(exchange.reply(response));
    exchange.release();
}

}  // namespace boot_shell
