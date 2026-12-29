#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace minas
{

using EntityId = std::string;

enum class EndpointProtocol : std::uint8_t {
    local,
    smb,
};

struct Device {
    EntityId id;
    std::string display_name;
};

struct Account {
    EntityId id;
    EntityId device_id;
    std::string username;
    std::string credential_ref;
};

struct Endpoint {
    EntityId id;
    EntityId device_id;
    EndpointProtocol protocol = EndpointProtocol::local;
    std::string host;
    std::uint16_t port = 0;
};

struct Share {
    EntityId id;
    EntityId device_id;
    std::string name;
};

[[nodiscard]] auto is_valid_entity_id(std::string_view value) noexcept -> bool;
[[nodiscard]] auto is_valid(const Device& device) noexcept -> bool;
[[nodiscard]] auto is_valid(const Account& account) noexcept -> bool;
[[nodiscard]] auto is_valid(const Endpoint& endpoint) noexcept -> bool;
[[nodiscard]] auto is_valid(const Share& share) noexcept -> bool;
[[nodiscard]] auto endpoint_protocol_name(EndpointProtocol protocol) noexcept -> std::string_view;
[[nodiscard]] auto
endpoint_protocol_from_name(std::string_view name) noexcept -> std::optional<EndpointProtocol>;

} // namespace minas
