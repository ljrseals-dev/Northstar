#include "northstar/system_snapshot.hpp"
#include "northstar/mach_status_protocol.hpp"

#include <servers/bootstrap.h>

#include <cstring>
#include <string>

namespace {

void send_reply(const northstar::StatusRequestMessage& request,
                std::uint32_t result,
                const std::string& json) {
    if (request.header.msgh_remote_port == MACH_PORT_NULL) {
        return;
    }

    northstar::StatusReplyMessage reply{};
    reply.header.msgh_bits = MACH_MSGH_BITS(MACH_MSG_TYPE_MOVE_SEND_ONCE, 0);
    reply.header.msgh_size = sizeof(reply);
    reply.header.msgh_remote_port = request.header.msgh_remote_port;
    reply.header.msgh_local_port = MACH_PORT_NULL;
    reply.header.msgh_id = northstar::kStatusReplyMessageId;
    reply.protocol_version = northstar::kStatusProtocolVersion;
    reply.result = result;

    if (!json.empty()) {
        std::strncpy(reply.json, json.c_str(), sizeof(reply.json) - 1);
    }

    (void)mach_msg(&reply.header, MACH_SEND_MSG, reply.header.msgh_size, 0,
                   MACH_PORT_NULL, MACH_MSG_TIMEOUT_NONE, MACH_PORT_NULL);
}

} // namespace

int main() {
    mach_port_t service_port = MACH_PORT_NULL;
    const kern_return_t check_in = bootstrap_check_in(
        bootstrap_port, northstar::kStatusMachService, &service_port);
    if (check_in != KERN_SUCCESS) {
        return 1;
    }

    for (;;) {
        northstar::StatusRequestMessage request{};
        const kern_return_t received = mach_msg(
            &request.header, MACH_RCV_MSG, 0, sizeof(request), service_port,
            MACH_MSG_TIMEOUT_NONE, MACH_PORT_NULL);

        if (received != KERN_SUCCESS) {
            continue;
        }

        if (request.header.msgh_id != northstar::kStatusRequestMessageId ||
            request.header.msgh_size != sizeof(request) ||
            request.protocol_version != northstar::kStatusProtocolVersion ||
            request.operation != northstar::kStatusOperationSnapshot) {
            send_reply(request, northstar::kStatusResultInvalidRequest, "");
            continue;
        }

        const auto snapshot = northstar::read_system_snapshot();
        const auto json = northstar::snapshot_to_json(snapshot);
        const auto result = snapshot.state == northstar::ProviderState::error
                                ? northstar::kStatusResultProviderError
                                : northstar::kStatusResultOk;
        send_reply(request, result, json);
    }
}
