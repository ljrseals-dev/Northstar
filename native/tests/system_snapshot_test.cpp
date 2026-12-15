#include "northstar/system_snapshot.hpp"

#include <cassert>
#include <string>

int main() {
    const auto snapshot = northstar::read_system_snapshot();
    const std::string json = northstar::snapshot_to_json(snapshot);

    assert(json.find("\"provider\":\"darwin-system-snapshot\"") != std::string::npos);
    assert(json.find("\"state\":") != std::string::npos);
    assert(json.find("\"logical_cpus\":") != std::string::npos);
    assert(json.find("\"memory_bytes\":") != std::string::npos);

#if defined(__APPLE__)
    assert(snapshot.state == northstar::ProviderState::connected);
    assert(snapshot.platform == "darwin");
    assert(!snapshot.kernel_name.empty());
    assert(!snapshot.kernel_release.empty());
    assert(!snapshot.machine.empty());
#else
    assert(snapshot.state == northstar::ProviderState::unsupported);
    assert(snapshot.platform.empty());
    assert(snapshot.logical_cpus == 0);
    assert(snapshot.memory_bytes == 0);
#endif

    return 0;
}
