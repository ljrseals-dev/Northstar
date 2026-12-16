#ifndef NORTHSTAR_ROBOTICS_DEVICE_SESSION_HPP
#define NORTHSTAR_ROBOTICS_DEVICE_SESSION_HPP

#include "protocol.hpp"
#include "transport.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace northstar { namespace robotics { namespace device {

struct DeviceDescriptor {
    std::string device_id;
    std::string manufacturer;
    std::string model;
    std::string hardware_revision;
    std::string firmware_version;
    std::string protocol_name;
    std::uint8_t protocol_version = 0;
};

struct DeviceCommand {
    std::uint32_t sequence = 0;
    std::uint64_t issued_at_ms = 0;
    std::uint64_t expires_at_ms = 0;
    bool authorized = false;
    protocol::MessageType type = protocol::MessageType::Command;
    std::vector<std::uint8_t> payload;
};

class FramedDeviceSession {
public:
    explicit FramedDeviceSession(transport::IByteTransport& transport)
        : transport_(transport) {}

    Result<void> connect() {
        const auto opened = transport_.open();
        if (!opened) return opened;
        if (transport_.state() != transport::LinkState::Open) {
            transport_.close();
            return Result<void>::failure(ErrorCode::CommunicationLost,
                                         "transport did not enter the open state");
        }
        return Result<void>::success();
    }

    Result<void> disconnect() { return transport_.close(); }

    Result<void> send(const DeviceCommand& command, std::uint64_t now_ms) {
        if (transport_.state() != transport::LinkState::Open)
            return Result<void>::failure(ErrorCode::CommunicationLost, "device transport is not open");
        if (!command.authorized)
            return Result<void>::failure(ErrorCode::Unauthorized, "device command is not authorized");
        if (command.issued_at_ms > now_ms || command.expires_at_ms <= now_ms)
            return Result<void>::failure(ErrorCode::Expired, "device command is future-dated or expired");
        if (command.type != protocol::MessageType::Command &&
            command.type != protocol::MessageType::Heartbeat)
            return Result<void>::failure(ErrorCode::InvalidArgument, "only command or heartbeat messages may be sent through command API");
        protocol::Frame frame;
        frame.type = command.type;
        frame.sequence = command.sequence;
        frame.payload = command.payload;
        const auto encoded = protocol::encode(frame);
        if (!encoded) return Result<void>::failure(encoded.error(), encoded.message());
        const auto written = transport_.write(encoded.value().data(), encoded.value().size(),
                                               command.expires_at_ms);
        if (!written) return Result<void>::failure(written.error(), written.message());
        if (written.value() != encoded.value().size())
            return Result<void>::failure(ErrorCode::CommunicationLost, "transport performed a partial frame write");
        return Result<void>::success();
    }

private:
    transport::IByteTransport& transport_;
};

}}} // namespace northstar::robotics::device
#endif
