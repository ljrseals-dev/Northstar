#pragma once

#include <mach/mach.h>

#include <cstddef>
#include <cstdint>

namespace northstar {

inline constexpr char kStatusMachService[] = "org.northstar.system-status";
inline constexpr mach_msg_id_t kStatusRequestMessageId = 0x4e530001;
inline constexpr mach_msg_id_t kStatusReplyMessageId = 0x4e530002;
inline constexpr std::uint32_t kStatusProtocolVersion = 1;
inline constexpr std::uint32_t kStatusOperationSnapshot = 1;
inline constexpr std::uint32_t kStatusResultOk = 0;
inline constexpr std::uint32_t kStatusResultInvalidRequest = 1;
inline constexpr std::uint32_t kStatusResultProviderError = 2;
inline constexpr std::size_t kStatusJsonCapacity = 2048;

struct StatusRequestMessage {
    mach_msg_header_t header;
    std::uint32_t protocol_version;
    std::uint32_t operation;
};

struct StatusReplyMessage {
    mach_msg_header_t header;
    std::uint32_t protocol_version;
    std::uint32_t result;
    char json[kStatusJsonCapacity];
};

} // namespace northstar
