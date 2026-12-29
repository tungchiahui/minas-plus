#include <minas/version.hpp>

#include <cstdlib>
#include <iostream>

auto main(int argc, char* argv[]) -> int
{
    const auto actual = minas::version();
    if (argc != 2 || actual.empty() || actual != argv[1]) {
        std::cerr << "Unexpected core version: " << actual << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
