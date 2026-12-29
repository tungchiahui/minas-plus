#include <minas/storage/device_repository.hpp>

#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

#include <utility>

namespace minas::storage
{
namespace
{

auto text_from_entity_id(const minas::EntityId& value) -> QString
{
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

auto entity_id_from_text(const QString& value) -> minas::EntityId
{
    const auto bytes = value.toUtf8();
    return {bytes.constData(), static_cast<std::size_t>(bytes.size())};
}

auto set_query_error(QString* error, const QSqlQuery& query) -> bool
{
    if (error != nullptr) {
        *error = query.lastError().text();
    }
    return false;
}

} // namespace

DeviceRepository::DeviceRepository(QString connection_name)
    : connection_name_(connection_name.isEmpty()
                           ? QStringLiteral("minas-storage-%1")
                                 .arg(QUuid::createUuid().toString(QUuid::WithoutBraces))
                           : std::move(connection_name))
{
}

DeviceRepository::~DeviceRepository()
{
    close();
}

auto DeviceRepository::open(const QString& database_path) -> bool
{
    close();
    last_error_.clear();
    database_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connection_name_);
    database_.setDatabaseName(database_path);
    if (!database_.open()) {
        return set_error(database_.lastError().text());
    }
    QSqlQuery pragma(database_);
    if (!pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"))) {
        return set_query_error(&last_error_, pragma);
    }
    return migrate();
}

auto DeviceRepository::close() -> void
{
    if (!database_.isValid()) {
        return;
    }
    const auto connection_name = database_.connectionName();
    database_.close();
    database_ = {};
    QSqlDatabase::removeDatabase(connection_name);
}

auto DeviceRepository::is_open() const -> bool
{
    return database_.isValid() && database_.isOpen();
}

auto DeviceRepository::schema_version() const -> int
{
    if (!is_open()) {
        return 0;
    }
    QSqlQuery query(database_);
    if (!query.exec(QStringLiteral("SELECT value FROM schema_meta WHERE key = 'version'")) ||
        !query.next()) {
        return 0;
    }
    return query.value(0).toInt();
}

auto DeviceRepository::last_error() const -> QString
{
    return last_error_;
}

auto DeviceRepository::add(const minas::Device& device) -> bool
{
    if (!is_open() || !minas::is_valid(device)) {
        return set_error(is_open() ? QStringLiteral("设备数据无效。")
                                   : QStringLiteral("仓储未打开。"));
    }
    QSqlQuery query(database_);
    query.prepare(QStringLiteral("INSERT INTO devices (id, display_name) VALUES (:id, :name)"));
    query.bindValue(QStringLiteral(":id"), text_from_entity_id(device.id));
    query.bindValue(QStringLiteral(":name"),
                    QString::fromUtf8(device.display_name.data(),
                                      static_cast<qsizetype>(device.display_name.size())));
    return query.exec() || set_query_error(&last_error_, query);
}

auto DeviceRepository::add(const minas::Account& account) -> bool
{
    if (!is_open() || !minas::is_valid(account)) {
        return set_error(is_open() ? QStringLiteral("账号数据无效。")
                                   : QStringLiteral("仓储未打开。"));
    }
    QSqlQuery query(database_);
    query.prepare(QStringLiteral("INSERT INTO accounts (id, device_id, username, credential_ref) "
                                 "VALUES (:id, :device_id, :username, :credential_ref)"));
    query.bindValue(QStringLiteral(":id"), text_from_entity_id(account.id));
    query.bindValue(QStringLiteral(":device_id"), text_from_entity_id(account.device_id));
    query.bindValue(QStringLiteral(":username"),
                    QString::fromUtf8(account.username.data(),
                                      static_cast<qsizetype>(account.username.size())));
    query.bindValue(QStringLiteral(":credential_ref"), text_from_entity_id(account.credential_ref));
    return query.exec() || set_query_error(&last_error_, query);
}

auto DeviceRepository::add(const minas::Endpoint& endpoint) -> bool
{
    if (!is_open() || !minas::is_valid(endpoint)) {
        return set_error(is_open() ? QStringLiteral("访问端点数据无效。")
                                   : QStringLiteral("仓储未打开。"));
    }
    QSqlQuery query(database_);
    query.prepare(QStringLiteral("INSERT INTO endpoints (id, device_id, protocol, host, port) "
                                 "VALUES (:id, :device_id, :protocol, :host, :port)"));
    query.bindValue(QStringLiteral(":id"), text_from_entity_id(endpoint.id));
    query.bindValue(QStringLiteral(":device_id"), text_from_entity_id(endpoint.device_id));
    query.bindValue(QStringLiteral(":protocol"),
                    QString::fromLatin1(minas::endpoint_protocol_name(endpoint.protocol).data()));
    query.bindValue(
        QStringLiteral(":host"),
        QString::fromUtf8(endpoint.host.data(), static_cast<qsizetype>(endpoint.host.size())));
    query.bindValue(QStringLiteral(":port"), endpoint.port);
    return query.exec() || set_query_error(&last_error_, query);
}

auto DeviceRepository::add(const minas::Share& share) -> bool
{
    if (!is_open() || !minas::is_valid(share)) {
        return set_error(is_open() ? QStringLiteral("共享数据无效。")
                                   : QStringLiteral("仓储未打开。"));
    }
    QSqlQuery query(database_);
    query.prepare(QStringLiteral("INSERT INTO shares (id, device_id, name) "
                                 "VALUES (:id, :device_id, :name)"));
    query.bindValue(QStringLiteral(":id"), text_from_entity_id(share.id));
    query.bindValue(QStringLiteral(":device_id"), text_from_entity_id(share.device_id));
    query.bindValue(
        QStringLiteral(":name"),
        QString::fromUtf8(share.name.data(), static_cast<qsizetype>(share.name.size())));
    return query.exec() || set_query_error(&last_error_, query);
}

auto DeviceRepository::add_device_bundle(const minas::Device& device, const minas::Account& account,
                                         const minas::Endpoint& endpoint) -> bool
{
    if (!is_open()) {
        return set_error(QStringLiteral("仓储未打开。"));
    }
    if (!minas::is_valid(device) || !minas::is_valid(account) || !minas::is_valid(endpoint) ||
        account.device_id != device.id || endpoint.device_id != device.id) {
        return set_error(QStringLiteral("设备、账号和访问端点数据不一致。"));
    }
    if (!database_.transaction()) {
        return set_error(QStringLiteral("无法开始设备元数据事务。"));
    }
    if (!add(device) || !add(account) || !add(endpoint)) {
        database_.rollback();
        return false;
    }
    if (!database_.commit()) {
        return set_error(database_.lastError().text());
    }
    return true;
}

auto DeviceRepository::devices() const -> std::vector<minas::Device>
{
    std::vector<minas::Device> result;
    if (!is_open()) {
        return result;
    }
    QSqlQuery query(database_);
    if (!query.exec(QStringLiteral("SELECT id, display_name FROM devices ORDER BY id"))) {
        return result;
    }
    while (query.next()) {
        result.push_back({entity_id_from_text(query.value(0).toString()),
                          query.value(1).toString().toUtf8().toStdString()});
    }
    return result;
}

auto DeviceRepository::device_count() const -> int
{
    if (!is_open()) {
        return 0;
    }
    QSqlQuery query(database_);
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM devices")) || !query.next()) {
        return 0;
    }
    return query.value(0).toInt();
}

auto DeviceRepository::migrate() -> bool
{
    QSqlQuery query(database_);
    if (!query.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS schema_meta (key TEXT PRIMARY KEY, "
                                   "value TEXT NOT NULL)"))) {
        return set_query_error(&last_error_, query);
    }

    const auto version = schema_version();
    if (version > kCurrentSchemaVersion) {
        return set_error(QStringLiteral("数据库版本高于当前程序支持的版本。"));
    }
    if (version == kCurrentSchemaVersion) {
        return true;
    }
    if (version != 0 || !database_.transaction()) {
        return set_error(QStringLiteral("无法开始数据库迁移。"));
    }

    const QStringList statements = {
        QStringLiteral("CREATE TABLE devices ("
                       "id TEXT PRIMARY KEY, display_name TEXT NOT NULL)"),
        QStringLiteral(
            "CREATE TABLE accounts ("
            "id TEXT PRIMARY KEY, device_id TEXT NOT NULL, username TEXT NOT NULL, "
            "credential_ref TEXT NOT NULL, FOREIGN KEY(device_id) REFERENCES devices(id) "
            "ON DELETE CASCADE)"),
        QStringLiteral("CREATE TABLE endpoints ("
                       "id TEXT PRIMARY KEY, device_id TEXT NOT NULL, protocol TEXT NOT NULL, "
                       "host TEXT NOT NULL, port INTEGER NOT NULL, "
                       "FOREIGN KEY(device_id) REFERENCES devices(id) ON DELETE CASCADE)"),
        QStringLiteral("CREATE TABLE shares ("
                       "id TEXT PRIMARY KEY, device_id TEXT NOT NULL, name TEXT NOT NULL, "
                       "FOREIGN KEY(device_id) REFERENCES devices(id) ON DELETE CASCADE)"),
        QStringLiteral("CREATE INDEX accounts_device_id ON accounts(device_id)"),
        QStringLiteral("CREATE INDEX endpoints_device_id ON endpoints(device_id)"),
        QStringLiteral("CREATE INDEX shares_device_id ON shares(device_id)"),
        QStringLiteral("INSERT INTO schema_meta (key, value) VALUES ('version', '1')"),
    };
    for (const auto& statement : statements) {
        if (!query.exec(statement)) {
            database_.rollback();
            return set_query_error(&last_error_, query);
        }
    }
    if (!database_.commit()) {
        return set_error(database_.lastError().text());
    }
    return true;
}

auto DeviceRepository::set_error(const QString& error) -> bool
{
    last_error_ = error;
    return false;
}

} // namespace minas::storage
