#include "northstar/mach_status_protocol.hpp"

#include <servers/bootstrap.h>
#include <mach/message.h>

#include <iostream>

namespace {

struct ReplyStorage {
    northstar::StatusReplyMessage message;
    char trailer[MAX_TRAILER_SIZE];
};

union MessageBuffer {
    northstar::StatusRequestMessage request;
    ReplyStorage reply;
};

} // namespace

int main() {
    mach_port_t service_port = MACH_PORT_NULL;
    kern_return_t result = bootstrap_look_up(
        bootstrap_port, northstar::kStatusMachService, &service_port);
    if (result != KERN_SUCCESS) {
        std::cerr << "NORTHSTAR status service unavailable (" << result << ")\n";
        return 2;
    }

    mach_port_t reply_port = MACH_PORT_NULL;
    result = mach_port_allocate(mach_task_self(), MACH_PORT_RIGHT_RECEIVE,
                                &reply_port);
    if (result != KERN_SUCCESS) {
        mach_port_deallocate(mach_task_self(), service_port);
        std::cerr << "Unable to allocate reply port (" << result << ")\n";
        return 2;
    }

    MessageBuffer message{};
    message.request.header.msgh_bits =
        MACH_MSGH_BITS(MACH_MSG_TYPE_COPY_SEND, MACH_MSG_TYPE_MAKE_SEND_ONCE);
    message.request.header.msgh_size = sizeof(message.request);
    message.request.header.msgh_remote_port = service_port;
    message.request.header.msgh_local_port = reply_port;
    message.request.header.msgh_id = northstar::kStatusRequestMessageId;
    message.request.protocol_version = northstar::kStatusProtocolVersion;
    message.request.operation = northstar::kStatusOperationSnapshot;

    result = mach_msg(
        &message.request.header,
        MACH_SEND_MSG | MACH_RCV_MSG | MACH_SEND_TIMEOUT | MACH_RCV_TIMEOUT,
        sizeof(message.request), sizeof(message.reply), reply_port, 5000,
        MACH_PORT_NULL);

    int exit_code = 0;
    if (result != KERN_SUCCESS) {
        std::cerr << "NORTHSTAR status request failed (" << result << ")\n";
        exit_code = 2;
    } else {
        std::cerr << "NORTHSTAR: reply id=" << message.reply.message.header.msgh_id
                  << " size=" << message.reply.message.header.msgh_size
                  << " version=" << message.reply.message.protocol_version
                  << " result=" << message.reply.message.result
                  << " json_first=" << static_cast<unsigned int>(
                         static_cast<unsigned char>(message.reply.message.json[0]))
                  << "\n";

        if (message.reply.message.header.msgh_id != northstar::kStatusReplyMessageId ||
            message.reply.message.protocol_version != northstar::kStatusProtocolVersion ||
            message.reply.message.result != northstar::kStatusResultOk) {
            std::cerr << "NORTHSTAR status service returned an invalid response\n";
            exit_code = 1;
        } else {
            message.reply.message.json[sizeof(message.reply.message.json) - 1] = '\0';
            if (message.reply.message.json[0] == '\0') {
                std::cerr << "NORTHSTAR status response was empty\n";
                exit_code = 1;
            } else {
                std::cout << message.reply.message.json << '\n';
            }
        }
    }

    (void)mach_port_mod_refs(mach_task_self(), reply_port,
                            MACH_PORT_RIGHT_RECEIVE, -1);
    mach_port_deallocate(mach_task_self(), service_port);
    return exit_code;
}
