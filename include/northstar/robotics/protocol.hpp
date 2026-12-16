#ifndef NORTHSTAR_ROBOTICS_PROTOCOL_HPP
#define NORTHSTAR_ROBOTICS_PROTOCOL_HPP

#include "core.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace northstar { namespace robotics { namespace protocol {

static constexpr std::uint8_t kProtocolVersion = 1;
static constexpr std::size_t kMaximumPayload = 4096;
static constexpr std::size_t kHeaderSize = 12;
static constexpr std::size_t kTrailerSize = 4;

enum class MessageType : std::uint8_t {
    Discover = 1, Identity = 2, ReadState = 3, State = 4,
    Command = 5, Acknowledge = 6, Fault = 7, Heartbeat = 8
};

struct Frame {
    MessageType type = MessageType::Discover;
    std::uint32_t sequence = 0;
    std::vector<std::uint8_t> payload;
};

inline std::uint32_t crc32(const std::uint8_t* data, std::size_t size) {
    std::uint32_t crc = 0xFFFFFFFFU;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1U) ^ ((crc & 1U) ? 0xEDB88320U : 0U);
    }
    return crc ^ 0xFFFFFFFFU;
}

inline void append_u16(std::vector<std::uint8_t>& out, std::uint16_t value) {
    out.push_back(static_cast<std::uint8_t>((value >> 8U) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>(value & 0xFFU));
}
inline void append_u32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    out.push_back(static_cast<std::uint8_t>((value >> 24U) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((value >> 16U) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((value >> 8U) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>(value & 0xFFU));
}
inline std::uint16_t read_u16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8U) | p[1]);
}
inline std::uint32_t read_u32(const std::uint8_t* p) {
    return (static_cast<std::uint32_t>(p[0]) << 24U) |
           (static_cast<std::uint32_t>(p[1]) << 16U) |
           (static_cast<std::uint32_t>(p[2]) << 8U) |
           static_cast<std::uint32_t>(p[3]);
}
inline bool valid_type(std::uint8_t type) {
    return type >= static_cast<std::uint8_t>(MessageType::Discover) &&
           type <= static_cast<std::uint8_t>(MessageType::Heartbeat);
}

inline Result<std::vector<std::uint8_t>> encode(const Frame& frame) {
    if (!valid_type(static_cast<std::uint8_t>(frame.type)))
        return Result<std::vector<std::uint8_t>>::failure(ErrorCode::InvalidArgument, "unknown protocol message type");
    if (frame.payload.size() > kMaximumPayload)
        return Result<std::vector<std::uint8_t>>::failure(ErrorCode::LimitExceeded, "protocol payload exceeds maximum size");
    std::vector<std::uint8_t> bytes;
    bytes.reserve(kHeaderSize + frame.payload.size() + kTrailerSize);
    bytes.push_back('N'); bytes.push_back('S'); bytes.push_back('R'); bytes.push_back('B');
    bytes.push_back(kProtocolVersion);
    bytes.push_back(static_cast<std::uint8_t>(frame.type));
    append_u32(bytes, frame.sequence);
    append_u16(bytes, static_cast<std::uint16_t>(frame.payload.size()));
    bytes.insert(bytes.end(), frame.payload.begin(), frame.payload.end());
    append_u32(bytes, crc32(bytes.data(), bytes.size()));
    return Result<std::vector<std::uint8_t>>::success(std::move(bytes));
}

inline Result<Frame> decode(const std::vector<std::uint8_t>& bytes) {
    if (bytes.size() < kHeaderSize + kTrailerSize)
        return Result<Frame>::failure(ErrorCode::InvalidArgument, "protocol frame is shorter than header and checksum");
    if (bytes[0] != 'N' || bytes[1] != 'S' || bytes[2] != 'R' || bytes[3] != 'B')
        return Result<Frame>::failure(ErrorCode::InvalidArgument, "protocol magic does not match");
    if (bytes[4] != kProtocolVersion)
        return Result<Frame>::failure(ErrorCode::Unsupported, "protocol version is unsupported");
    if (!valid_type(bytes[5]))
        return Result<Frame>::failure(ErrorCode::InvalidArgument, "protocol message type is unknown");
    const std::size_t payload_size = read_u16(bytes.data() + 10);
    if (payload_size > kMaximumPayload || bytes.size() != kHeaderSize + payload_size + kTrailerSize)
        return Result<Frame>::failure(ErrorCode::InvalidArgument, "protocol frame length does not match payload length");
    const std::uint32_t expected = read_u32(bytes.data() + kHeaderSize + payload_size);
    const std::uint32_t actual = crc32(bytes.data(), kHeaderSize + payload_size);
    if (expected != actual)
        return Result<Frame>::failure(ErrorCode::SensorInvalid, "protocol checksum mismatch");
    Frame frame;
    frame.type = static_cast<MessageType>(bytes[5]);
    frame.sequence = read_u32(bytes.data() + 6);
    frame.payload.assign(bytes.begin() + static_cast<std::ptrdiff_t>(kHeaderSize),
                         bytes.begin() + static_cast<std::ptrdiff_t>(kHeaderSize + payload_size));
    return Result<Frame>::success(std::move(frame));
}

}}} // namespace northstar::robotics::protocol
#endif
