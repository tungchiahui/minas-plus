#include "device_catalog_view_model.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <QUuid>

DeviceCatalogViewModel::DeviceCatalogViewModel(QObject* parent)
    : QObject(parent), repository_(QStringLiteral("minas-gui-storage"))
{
    const auto data_path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (data_path.isEmpty() || !QDir().mkpath(data_path)) {
        set_error(tr("无法创建本地应用数据目录。"));
        return;
    }
    const auto database_path = QDir(data_path).filePath(QStringLiteral("catalog.sqlite"));
    if (!repository_.open(database_path)) {
        set_error(tr("无法打开本地设备目录：%1").arg(repository_.last_error()));
        return;
    }
    reload();
}

auto DeviceCatalogViewModel::device_count() const -> int
{
    return static_cast<int>(device_names_.size());
}

auto DeviceCatalogViewModel::device_names() const -> QStringList
{
    return device_names_;
}

auto DeviceCatalogViewModel::error_message() const -> QString
{
    return error_message_;
}

auto DeviceCatalogViewModel::add_device(const QVariantMap& details) -> bool
{
    const auto name = details.value(QStringLiteral("display_name")).toString().trimmed();
    const auto endpoint_host = details.value(QStringLiteral("host")).toString().trimmed();
    const auto account_name = details.value(QStringLiteral("username")).toString().trimmed();
    const auto secret = details.value(QStringLiteral("secret")).toString();
    if (name.isEmpty() || endpoint_host.isEmpty() || account_name.isEmpty() || secret.isEmpty()) {
        set_error(tr("设备名称、地址、账号和凭据均不能为空。"));
        return false;
    }
    if (!repository_.is_open()) {
        set_error(tr("本地设备目录未打开。"));
        return false;
    }

    const auto device_id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const auto credential_ref = QStringLiteral("credential/%1").arg(device_id);
    QString credential_error;
    if (!credential_store_.store(credential_ref, secret.toUtf8(), &credential_error)) {
        set_error(credential_error);
        return false;
    }

    const minas::Device device{device_id.toStdString(), name.toUtf8().toStdString()};
    const minas::Account account{QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString(),
                                 device_id.toStdString(), account_name.toUtf8().toStdString(),
                                 credential_ref.toStdString()};
    const minas::Endpoint endpoint{QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString(),
                                   device_id.toStdString(), minas::EndpointProtocol::smb,
                                   endpoint_host.toUtf8().toStdString(), 445};
    if (!repository_.add_device_bundle(device, account, endpoint)) {
        QString cleanup_error;
        credential_store_.remove(credential_ref, &cleanup_error);
        set_error(tr("无法保存设备元数据：%1").arg(repository_.last_error()));
        return false;
    }
    if (!reload()) {
        return false;
    }
    clear_error();
    return true;
}

auto DeviceCatalogViewModel::clear_error() -> void
{
    if (error_message_.isEmpty()) {
        return;
    }
    error_message_.clear();
    emit error_message_changed();
}

auto DeviceCatalogViewModel::reload() -> bool
{
    if (!repository_.is_open()) {
        set_error(tr("本地设备目录未打开。"));
        return false;
    }
    QStringList names;
    for (const auto& device : repository_.devices()) {
        names.append(QString::fromUtf8(device.display_name.data(),
                                       static_cast<qsizetype>(device.display_name.size())));
    }
    device_names_ = names;
    emit devices_changed();
    return true;
}

auto DeviceCatalogViewModel::set_error(const QString& message) -> void
{
    if (error_message_ == message) {
        return;
    }
    error_message_ = message;
    emit error_message_changed();
}
