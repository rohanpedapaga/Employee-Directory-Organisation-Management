#include "cli/CLIHandler.hpp"
#include "service/DirectoryService.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

#include <iostream>

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    DirectoryService service("data/employees.db");

    if (!service.initialize()) {
        std::cerr << "Failed to initialize application: "
                  << service.getLastError() << '\n';
        return 1;
    }

    CLIHandler cli(service);
    cli.run();

    return 0;
}
