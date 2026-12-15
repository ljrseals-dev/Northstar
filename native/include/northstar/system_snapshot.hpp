#pragma once

#include <cstdint>
#include <string>

namespace northstar {

enum class ProviderState {
    connected,
    unsupported,
    error
};

struct SystemSnapshot {
    ProviderState state{ProviderState::unsupported};
    std::string platform;
    std::string kernel_name;
    std::string kernel_release;
    std::string machine;
    std::string product_version;
    std::uint32_t logical_cpus{0};
    std::uint64_t memory_bytes{0};
};

// Read-only host inspection. This function never changes system state,
// starts processes, opens network connections, or reads user files.
SystemSnapshot read_system_snapshot();
const char* provider_state_name(ProviderState state) noexcept;
std::string snapshot_to_json(const SystemSnapshot& snapshot);

} // namespace northstar
