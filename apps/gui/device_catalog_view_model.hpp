#pragma once

#include <minas/storage/credential_store.hpp>
#include <minas/storage/device_repository.hpp>

#include <QObject>
#include <QStringList>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

class DeviceCatalogViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int deviceCount READ device_count NOTIFY devices_changed FINAL)
    Q_PROPERTY(QStringList deviceNames READ device_names NOTIFY devices_changed FINAL)
    Q_PROPERTY(QString errorMessage READ error_message NOTIFY error_message_changed FINAL)

public:
    explicit DeviceCatalogViewModel(QObject* parent = nullptr);

    [[nodiscard]] auto device_count() const -> int;
    [[nodiscard]] auto device_names() const -> QStringList;
    [[nodiscard]] auto error_message() const -> QString;

    // NOLINTNEXTLINE(modernize-use-trailing-return-type): Qt MOC needs a leading return type.
    Q_INVOKABLE bool add_device(const QVariantMap& details);
    Q_INVOKABLE void clear_error();

signals:
    void devices_changed();
    void error_message_changed();

private:
    auto reload() -> bool;
    auto set_error(const QString& message) -> void;

    minas::storage::DeviceRepository repository_;
    minas::storage::SystemCredentialStore credential_store_;
    QStringList device_names_;
    QString error_message_;
};
