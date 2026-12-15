#include "northstar/system_snapshot.hpp"
#include "northstar/mach_status_protocol.hpp"

#include <servers/bootstrap.h>
#include <mach/message.h>

#include <cstdio>
#include <cstring>
#include <string>

namespace {

void send_reply(const northstar::StatusRequestMessage& request,
                std::uint32_t result,
                const std::string& json) {
    if (request.header.msgh_remote_port == MACH_PORT_NULL) {
        std::fprintf(stderr, "NORTHSTAR: request has no reply port\n");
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

    const kern_return_t sent = mach_msg(
        &reply.header, MACH_SEND_MSG, reply.header.msgh_size, 0,
        MACH_PORT_NULL, MACH_MSG_TIMEOUT_NONE, MACH_PORT_NULL);
    if (sent != KERN_SUCCESS) {
        std::fprintf(stderr, "NORTHSTAR: Mach reply send failed: %d\n", sent);
    }
}

} // namespace

int main() {
    mach_port_t service_port = MACH_PORT_NULL;
    const kern_return_t check_in = bootstrap_check_in(
        bootstrap_port, northstar::kStatusMachService, &service_port);
    if (check_in != KERN_SUCCESS) {
        std::fprintf(stderr, "NORTHSTAR: bootstrap_check_in failed: %d\n",
                     check_in);
        return 1;
    }

    for (;;) {
        struct RequestStorage {
            northstar::StatusRequestMessage message;
            char trailer[MAX_TRAILER_SIZE];
        } storage{};
        auto& request = storage.message;
        const kern_return_t received = mach_msg(
            &request.header, MACH_RCV_MSG, 0, sizeof(storage), service_port,
            MACH_MSG_TIMEOUT_NONE, MACH_PORT_NULL);

        if (received != KERN_SUCCESS) {
            std::fprintf(stderr, "NORTHSTAR: Mach receive failed: %d\n",
                         received);
            continue;
        }

        std::fprintf(stderr,
                     "NORTHSTAR: request id=%d size=%u version=%u operation=%u reply_port=%u\n",
                     request.header.msgh_id, request.header.msgh_size,
                     request.protocol_version, request.operation,
                     request.header.msgh_remote_port);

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
