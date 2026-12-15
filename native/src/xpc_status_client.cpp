#include "northstar/xpc_status_protocol.hpp"

#include <xpc/xpc.h>

#include <iostream>

int main() {
    xpc_connection_t connection = xpc_connection_create_mach_service(
        northstar::kStatusMachService, nullptr, 0);
    if (connection == nullptr) {
        std::cerr << "NORTHSTAR status service unavailable\n";
        return 2;
    }

    xpc_connection_set_event_handler(connection, ^(xpc_object_t) {});
    xpc_connection_resume(connection);

    xpc_object_t request = xpc_dictionary_create(nullptr, nullptr, 0);
    xpc_dictionary_set_string(request, "operation", northstar::kStatusOperation);
    xpc_dictionary_set_uint64(request, "protocol_version",
                              northstar::kStatusProtocolVersion);

    xpc_object_t reply = xpc_connection_send_message_with_reply_sync(
        connection, request);

    int result = 0;
    if (reply == nullptr || xpc_get_type(reply) == XPC_TYPE_ERROR) {
        std::cerr << "NORTHSTAR status service request failed\n";
        result = 2;
    } else if (!xpc_dictionary_get_bool(reply, "ok") ||
               xpc_dictionary_get_uint64(reply, "protocol_version") !=
                   northstar::kStatusProtocolVersion) {
        std::cerr << "NORTHSTAR status service rejected the request\n";
        result = 1;
    } else {
        const char* json = xpc_dictionary_get_string(reply, "json");
        if (json == nullptr) {
            std::cerr << "NORTHSTAR status service returned an invalid response\n";
            result = 1;
        } else {
            std::cout << json << '\n';
        }
    }

    if (reply != nullptr) {
        xpc_release(reply);
    }
    xpc_release(request);
    xpc_connection_cancel(connection);
    xpc_release(connection);
    return result;
}
