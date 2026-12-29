#pragma once

#include <minas/ipc/local_rpc_client.hpp>

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class AppViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString version READ version CONSTANT FINAL)
    Q_PROPERTY(QString qtVersion READ qt_version CONSTANT FINAL)
    Q_PROPERTY(bool daemonConnected READ daemon_connected NOTIFY daemon_state_changed FINAL)
    Q_PROPERTY(QString daemonVersion READ daemon_version NOTIFY daemon_state_changed FINAL)
    Q_PROPERTY(QString daemonState READ daemon_state NOTIFY daemon_state_changed FINAL)

public:
    explicit AppViewModel(QObject* parent = nullptr);

    [[nodiscard]] auto version() const -> QString;
    [[nodiscard]] auto qt_version() const -> QString;
    [[nodiscard]] auto daemon_connected() const -> bool;
    [[nodiscard]] auto daemon_version() const -> QString;
    [[nodiscard]] auto daemon_state() const -> QString;

signals:
    void daemon_state_changed();

private:
    auto set_daemon_state(QString state, bool connected, QString version = {}) -> void;
    auto handle_daemon_message(const QJsonObject& message) -> void;

    minas::ipc::LocalRpcClient rpc_client_;
    QTimer reconnect_timer_;
    bool daemon_connected_ = false;
    int request_step_ = 0;
    QString daemon_version_;
    QString daemon_state_;
};
