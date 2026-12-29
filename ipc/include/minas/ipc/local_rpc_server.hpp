#pragma once

#include <QHash>
#include <QJsonObject>
#include <QJsonValue>
#include <QLocalServer>
#include <QLocalSocket>
#include <QObject>
#include <QSet>
#include <QString>

namespace minas::ipc
{

struct LocalRpcServerOptions {
    QString server_name;
    QString application_version;
};

class LocalRpcServer final : public QObject
{
    Q_OBJECT

public:
    explicit LocalRpcServer(LocalRpcServerOptions options, QObject* parent = nullptr);

    auto listen() -> bool;
    auto close() -> void;
    [[nodiscard]] auto is_listening() const -> bool;
    [[nodiscard]] auto server_name() const -> QString;
    [[nodiscard]] auto last_error() const -> QString;

private:
    auto accept_connections() -> void;
    auto read_available_messages(QLocalSocket* socket) -> void;
    auto process_message(QLocalSocket* socket, const QByteArray& frame) -> void;
    auto handle_request(QLocalSocket* socket, const QJsonObject& request) -> void;
    auto send_response(QLocalSocket* socket, const QJsonObject& response) -> void;
    auto send_error(QLocalSocket* socket, const QJsonValue& id, int code,
                    const QString& message) -> void;
    auto fail_socket(QLocalSocket* socket, const QString& message) -> void;

    QString server_name_;
    QString application_version_;
    QString last_error_;
    QLocalServer server_;
    QHash<QLocalSocket*, QByteArray> receive_buffers_;
    QSet<QLocalSocket*> negotiated_sockets_;
};

} // namespace minas::ipc
