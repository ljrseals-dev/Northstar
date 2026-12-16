#ifndef NORTHSTAR_ROBOTICS_TRANSPORT_HPP
#define NORTHSTAR_ROBOTICS_TRANSPORT_HPP

#include "core.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace northstar { namespace robotics { namespace transport {

enum class LinkState { Closed, Opening, Open, Faulted };

class IByteTransport {
public:
    virtual ~IByteTransport() = default;
    virtual Result<void> open() = 0;
    virtual Result<void> close() = 0;
    virtual LinkState state() const = 0;
    virtual Result<std::size_t> write(const std::uint8_t* data,
                                      std::size_t size,
                                      std::uint64_t deadline_ms) = 0;
    virtual Result<std::size_t> read(std::uint8_t* data,
                                     std::size_t capacity,
                                     std::uint64_t deadline_ms) = 0;
};

enum class SerialParity { None, Even, Odd };
struct SerialConfiguration {
    std::string port;
    std::uint32_t baud_rate = 115200;
    std::uint8_t data_bits = 8;
    SerialParity parity = SerialParity::None;
    std::uint8_t stop_bits = 1;
    std::uint64_t io_timeout_ms = 100;

    Result<void> validate() const {
        if (port.empty())
            return Result<void>::failure(ErrorCode::InvalidArgument, "serial port path is empty");
        if (baud_rate < 1200 || baud_rate > 4000000)
            return Result<void>::failure(ErrorCode::InvalidArgument, "serial baud rate is outside supported configuration bounds");
        if (data_bits != 7 && data_bits != 8)
            return Result<void>::failure(ErrorCode::InvalidArgument, "serial data bits must be 7 or 8");
        if (stop_bits != 1 && stop_bits != 2)
            return Result<void>::failure(ErrorCode::InvalidArgument, "serial stop bits must be 1 or 2");
        if (io_timeout_ms == 0 || io_timeout_ms > 60000)
            return Result<void>::failure(ErrorCode::InvalidArgument, "serial I/O timeout must be between 1 and 60000 ms");
        return Result<void>::success();
    }
};

// OS-specific serial implementations must implement IByteTransport and must not
// silently change the requested baud/parity/timeout configuration.
class ISerialTransport : public IByteTransport {
public:
    virtual SerialConfiguration configuration() const = 0;
};

struct CanFrame {
    std::uint32_t identifier = 0;
    bool extended_identifier = false;
    bool fd = false;
    std::uint8_t size = 0;
    std::array<std::uint8_t, 64> data{};
};

inline Result<void> validate_can_frame(const CanFrame& frame) {
    const std::uint32_t maximum_id = frame.extended_identifier ? 0x1FFFFFFFU : 0x7FFU;
    const std::uint8_t maximum_size = frame.fd ? 64U : 8U;
    if (frame.identifier > maximum_id)
        return Result<void>::failure(ErrorCode::InvalidArgument, "CAN identifier exceeds selected identifier width");
    if (frame.size > maximum_size)
        return Result<void>::failure(ErrorCode::LimitExceeded, "CAN payload exceeds selected frame format");
    return Result<void>::success();
}

class ICanTransport {
public:
    virtual ~ICanTransport() = default;
    virtual Result<void> open() = 0;
    virtual Result<void> close() = 0;
    virtual LinkState state() const = 0;
    virtual Result<void> send(const CanFrame& frame, std::uint64_t deadline_ms) = 0;
    virtual Result<CanFrame> receive(std::uint64_t deadline_ms) = 0;
};

}}} // namespace northstar::robotics::transport
#endif
