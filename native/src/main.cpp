#include "northstar/system_snapshot.hpp"

#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc > 2 || (argc == 2 && std::string(argv[1]) != "--json")) {
        std::cerr << "usage: northstar-system-status [--json]\n";
        return 64;
    }

    const auto snapshot = northstar::read_system_snapshot();
    std::cout << northstar::snapshot_to_json(snapshot) << '\n';

    if (snapshot.state == northstar::ProviderState::error) {
        return 1;
    }
    if (snapshot.state == northstar::ProviderState::unsupported) {
        return 2;
    }
    return 0;
}
