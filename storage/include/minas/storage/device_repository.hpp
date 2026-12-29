#pragma once

#include <minas/storage_entities.hpp>

#include <QSqlDatabase>
#include <QString>

#include <vector>

namespace minas::storage
{

class DeviceRepository final
{
public:
    static constexpr int kCurrentSchemaVersion = 1;

    explicit DeviceRepository(QString connection_name = {});
    ~DeviceRepository();

    DeviceRepository(const DeviceRepository&) = delete;
    auto operator=(const DeviceRepository&) -> DeviceRepository& = delete;
    DeviceRepository(DeviceRepository&&) = delete;
    auto operator=(DeviceRepository&&) -> DeviceRepository& = delete;

    auto open(const QString& database_path) -> bool;
    auto close() -> void;

    [[nodiscard]] auto is_open() const -> bool;
    [[nodiscard]] auto schema_version() const -> int;
    [[nodiscard]] auto last_error() const -> QString;

    auto add(const minas::Device& device) -> bool;
    auto add(const minas::Account& account) -> bool;
    auto add(const minas::Endpoint& endpoint) -> bool;
    auto add(const minas::Share& share) -> bool;
    auto add_device_bundle(const minas::Device& device, const minas::Account& account,
                           const minas::Endpoint& endpoint) -> bool;

    [[nodiscard]] auto devices() const -> std::vector<minas::Device>;
    [[nodiscard]] auto device_count() const -> int;

private:
    auto migrate() -> bool;
    auto set_error(const QString& error) -> bool;

    QString connection_name_;
    QString last_error_;
    QSqlDatabase database_;
};

} // namespace minas::storage
