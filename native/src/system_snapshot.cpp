#include "northstar/system_snapshot.hpp"

#include <sstream>
#include <string>

#if defined(__APPLE__)
#include <sys/sysctl.h>
#include <sys/utsname.h>
#endif

namespace northstar {
namespace {

#if defined(__APPLE__)
template <typename T>
bool read_sysctl(const char* key, T& value) {
    std::size_t length = sizeof(T);
    return sysctlbyname(key, &value, &length, nullptr, 0) == 0 &&
           length == sizeof(T);
}

bool read_sysctl_string(const char* key, std::string& value) {
    std::size_t length = 0;
    if (sysctlbyname(key, nullptr, &length, nullptr, 0) != 0 || length == 0) {
        return false;
    }

    std::string buffer(length, '\0');
    if (sysctlbyname(key, buffer.data(), &length, nullptr, 0) != 0) {
        return false;
    }

    if (!buffer.empty() && buffer.back() == '\0') {
        buffer.pop_back();
    }
    value = buffer;
    return true;
}
#endif

std::string json_escape(const std::string& input) {
    std::ostringstream out;
    for (unsigned char ch : input) {
        switch (ch) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\b': out << "\\b"; break;
        case '\f': out << "\\f"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (ch < 0x20) {
                static const char hex[] = "0123456789abcdef";
                out << "\\u00" << hex[(ch >> 4) & 0x0f] << hex[ch & 0x0f];
            } else {
                out << static_cast<char>(ch);
            }
        }
    }
    return out.str();
}

} // namespace

SystemSnapshot read_system_snapshot() {
    SystemSnapshot snapshot;

#if defined(__APPLE__)
    struct utsname info {};
    if (uname(&info) != 0) {
        snapshot.state = ProviderState::error;
        return snapshot;
    }

    snapshot.kernel_name = info.sysname;
    snapshot.kernel_release = info.release;
    snapshot.machine = info.machine;
    snapshot.platform = "darwin";

    // These fields are supplemental. Missing keys remain empty/zero and are
    // never replaced with guessed values.
    read_sysctl_string("kern.osproductversion", snapshot.product_version);
    read_sysctl("hw.ncpu", snapshot.logical_cpus);
    read_sysctl("hw.memsize", snapshot.memory_bytes);

    snapshot.state = ProviderState::connected;
#else
    // No Linux /proc or /sys fallback: this provider is intentionally Darwin-only.
    snapshot.state = ProviderState::unsupported;
#endif

    return snapshot;
}

const char* provider_state_name(ProviderState state) noexcept {
    switch (state) {
    case ProviderState::connected: return "connected";
    case ProviderState::unsupported: return "unsupported";
    case ProviderState::error: return "error";
    }
    return "error";
}

std::string snapshot_to_json(const SystemSnapshot& snapshot) {
    std::ostringstream out;
    out << "{"
        << "\"provider\":\"darwin-system-snapshot\","
        << "\"state\":\"" << provider_state_name(snapshot.state) << "\","
        << "\"platform\":\"" << json_escape(snapshot.platform) << "\","
        << "\"kernel_name\":\"" << json_escape(snapshot.kernel_name) << "\","
        << "\"kernel_release\":\"" << json_escape(snapshot.kernel_release) << "\","
        << "\"machine\":\"" << json_escape(snapshot.machine) << "\","
        << "\"product_version\":\"" << json_escape(snapshot.product_version) << "\","
        << "\"logical_cpus\":" << snapshot.logical_cpus << ","
        << "\"memory_bytes\":" << snapshot.memory_bytes
        << "}";
    return out.str();
}

} // namespace northstar
