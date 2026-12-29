#pragma once

#include <minas/storage/credential_store.hpp>
#include <minas/storage/device_repository.hpp>

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class DeviceCatalogViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int deviceCount READ device_count NOTIFY devicesChanged FINAL)
    Q_PROPERTY(QStringList deviceNames READ device_names NOTIFY devicesChanged FINAL)
    Q_PROPERTY(QString errorMessage READ error_message NOTIFY errorMessageChanged FINAL)

public:
    explicit DeviceCatalogViewModel(QObject* parent = nullptr);

    [[nodiscard]] auto device_count() const -> int;
    [[nodiscard]] auto device_names() const -> QStringList;
    [[nodiscard]] auto error_message() const -> QString;

    Q_INVOKABLE auto add_device(const QString& display_name, const QString& host,
                                const QString& username, const QString& secret) -> bool;
    Q_INVOKABLE auto clear_error() -> void;

signals:
    void devicesChanged();
    void errorMessageChanged();

private:
    auto reload() -> bool;
    auto set_error(const QString& message) -> void;

    minas::storage::DeviceRepository repository_;
    minas::storage::SystemCredentialStore credential_store_;
    QStringList device_names_;
    QString error_message_;
};
