#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QLocalSocket>
#include <QObject>
#include <QString>

namespace minas::ipc
{

class LocalRpcClient final : public QObject
{
    Q_OBJECT

public:
    explicit LocalRpcClient(QString server_name, QObject* parent = nullptr);

    auto connect_to_server() -> void;
    auto disconnect_from_server() -> void;
    [[nodiscard]] auto is_connected() const -> bool;
    auto send_request(const QJsonObject& request) -> bool;

signals:
    void connected_to_server();
    void disconnected_from_server();
    void message_received(const QJsonObject& message);
    void error_occurred(const QString& message);

private:
    auto read_available_messages() -> void;
    auto fail(const QString& message) -> void;

    QString server_name_;
    QLocalSocket socket_;
    QByteArray receive_buffer_;
};

} // namespace minas::ipc
