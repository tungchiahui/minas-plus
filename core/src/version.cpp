#include <minas/version.hpp>

namespace minas
{

auto version() noexcept -> std::string_view
{
    return MINAS_VERSION;
}

} // namespace minas
