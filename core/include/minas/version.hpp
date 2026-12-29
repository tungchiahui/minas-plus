#pragma once

#include <string_view>

namespace minas
{

[[nodiscard]] auto version() noexcept -> std::string_view;

} // namespace minas
