#include "northstar/system_snapshot.hpp"
#include "northstar/xpc_status_protocol.hpp"

#include <dispatch/dispatch.h>
#include <xpc/xpc.h>

namespace {

void handle_peer(xpc_connection_t peer) {
    xpc_connection_set_event_handler(peer, ^(xpc_object_t event) {
        if (xpc_get_type(event) != XPC_TYPE_DICTIONARY) {
            return;
        }

        xpc_object_t reply = xpc_dictionary_create_reply(event);
        if (reply == nullptr) {
            return;
        }

        const char* operation = xpc_dictionary_get_string(event, "operation");
        const auto version = xpc_dictionary_get_uint64(event, "protocol_version");

        if (operation == nullptr ||
            version != northstar::kStatusProtocolVersion ||
            __builtin_strcmp(operation, northstar::kStatusOperation) != 0) {
            xpc_dictionary_set_bool(reply, "ok", false);
            xpc_dictionary_set_string(reply, "error", "unsupported request");
        } else {
            const auto snapshot = northstar::read_system_snapshot();
            const auto json = northstar::snapshot_to_json(snapshot);
            xpc_dictionary_set_bool(reply, "ok", true);
            xpc_dictionary_set_uint64(reply, "protocol_version",
                                      northstar::kStatusProtocolVersion);
            xpc_dictionary_set_string(reply, "json", json.c_str());
        }

        xpc_connection_send_message(peer, reply);
        xpc_release(reply);
    });

    xpc_connection_resume(peer);
}

} // namespace

int main() {
#if defined(__APPLE__)
    xpc_connection_t listener = xpc_connection_create_mach_service(
        northstar::kStatusMachService, nullptr,
        XPC_CONNECTION_MACH_SERVICE_LISTENER);

    if (listener == nullptr) {
        return 1;
    }

    xpc_connection_set_event_handler(listener, ^(xpc_object_t peer) {
        if (xpc_get_type(peer) == XPC_TYPE_CONNECTION) {
            handle_peer((xpc_connection_t)peer);
        }
    });

    xpc_connection_resume(listener);
    dispatch_main();
#else
    return 2;
#endif
}
