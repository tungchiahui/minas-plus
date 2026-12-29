#include <minas/storage_entities.hpp>

#include <algorithm>
#include <cctype>

namespace minas
{
namespace
{

[[nodiscard]] auto is_non_empty_printable(std::string_view value) noexcept -> bool
{
    return !value.empty() && std::ranges::all_of(value, [](const auto character) {
        const auto byte = static_cast<unsigned char>(character);
        return byte >= 0x20 && byte != 0x7f;
    });
}

} // namespace

auto is_valid_entity_id(const std::string_view value) noexcept -> bool
{
    return is_non_empty_printable(value) && std::ranges::none_of(value, [](const auto character) {
               return std::isspace(static_cast<unsigned char>(character)) != 0;
           });
}

auto is_valid(const Device& device) noexcept -> bool
{
    return is_valid_entity_id(device.id) && is_non_empty_printable(device.display_name);
}

auto is_valid(const Account& account) noexcept -> bool
{
    return is_valid_entity_id(account.id) && is_valid_entity_id(account.device_id) &&
           is_non_empty_printable(account.username) && is_valid_entity_id(account.credential_ref);
}

auto is_valid(const Endpoint& endpoint) noexcept -> bool
{
    if (!is_valid_entity_id(endpoint.id) || !is_valid_entity_id(endpoint.device_id)) {
        return false;
    }
    if (endpoint.protocol == EndpointProtocol::local) {
        return endpoint.host.empty() && endpoint.port == 0;
    }
    return endpoint.protocol == EndpointProtocol::smb && is_non_empty_printable(endpoint.host) &&
           endpoint.port != 0;
}

auto is_valid(const Share& share) noexcept -> bool
{
    return is_valid_entity_id(share.id) && is_valid_entity_id(share.device_id) &&
           is_non_empty_printable(share.name);
}

auto endpoint_protocol_name(const EndpointProtocol protocol) noexcept -> std::string_view
{
    switch (protocol) {
    case EndpointProtocol::local:
        return "local";
    case EndpointProtocol::smb:
        return "smb";
    }
    return "unknown";
}

auto endpoint_protocol_from_name(const std::string_view name) noexcept
    -> std::optional<EndpointProtocol>
{
    if (name == "local") {
        return EndpointProtocol::local;
    }
    if (name == "smb") {
        return EndpointProtocol::smb;
    }
    return std::nullopt;
}

} // namespace minas
