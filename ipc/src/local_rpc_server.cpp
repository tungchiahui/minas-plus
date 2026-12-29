#include <minas/ipc/local_rpc_server.hpp>

#include <minas/ipc/rpc_protocol.hpp>

#include <QJsonDocument>
#include <QJsonParseError>

#include <cmath>
#include <utility>

namespace minas::ipc
{
namespace
{

constexpr int kParseError = -32700;
constexpr int kInvalidRequest = -32600;
constexpr int kMethodNotFound = -32601;
constexpr int kInvalidParams = -32602;
constexpr int kProtocolMismatch = -32001;
constexpr int kNegotiationRequired = -32002;

auto valid_request_id(const QJsonValue& id) -> bool
{
    return id.isString() || id.isDouble();
}

auto valid_protocol_bound(const QJsonValue& value) -> bool
{
    return value.isDouble() && std::isfinite(value.toDouble()) &&
           std::floor(value.toDouble()) == value.toDouble();
}

} // namespace

LocalRpcServer::LocalRpcServer(LocalRpcServerOptions options, QObject* parent)
    : QObject(parent), server_name_(std::move(options.server_name)),
      application_version_(std::move(options.application_version))
{
    connect(&server_, &QLocalServer::newConnection, this, &LocalRpcServer::accept_connections);
}

auto LocalRpcServer::listen() -> bool
{
    if (server_.isListening()) {
        return true;
    }
    last_error_.clear();
    server_.setSocketOptions(QLocalServer::UserAccessOption);
    if (!server_.listen(server_name_)) {
        last_error_ = server_.errorString();
        return false;
    }
    return true;
}

auto LocalRpcServer::close() -> void
{
    server_.close();
    const auto sockets = receive_buffers_.keys();
    for (auto* socket : sockets) {
        socket->disconnectFromServer();
    }
}

auto LocalRpcServer::is_listening() const -> bool
{
    return server_.isListening();
}

auto LocalRpcServer::server_name() const -> QString
{
    return server_name_;
}

auto LocalRpcServer::last_error() const -> QString
{
    return last_error_;
}

auto LocalRpcServer::accept_connections() -> void
{
    while (server_.hasPendingConnections()) {
        auto* socket = server_.nextPendingConnection();
        if (socket == nullptr) {
            continue;
        }
        receive_buffers_.insert(socket, {});
        connect(socket, &QLocalSocket::readyRead, this,
                [this, socket] { read_available_messages(socket); });
        connect(socket, &QLocalSocket::disconnected, this, [this, socket] {
            receive_buffers_.remove(socket);
            negotiated_sockets_.remove(socket);
            socket->deleteLater();
        });
    }
}

auto LocalRpcServer::read_available_messages(QLocalSocket* socket) -> void
{
    auto buffer_iterator = receive_buffers_.find(socket);
    if (buffer_iterator == receive_buffers_.end()) {
        return;
    }
    while (true) {
        const auto frame_end = buffer_iterator.value().indexOf('\n');
        if (frame_end < 0) {
            if (buffer_iterator.value().size() > kMaximumFrameBytes) {
                fail_socket(socket, QStringLiteral("JSON-RPC 帧超过允许大小。"));
                return;
            }
            if (socket->bytesAvailable() == 0) {
                return;
            }
            const auto read_limit = kMaximumFrameBytes + 1 - buffer_iterator.value().size();
            buffer_iterator.value().append(socket->read(read_limit));
            continue;
        }
        if (frame_end > kMaximumFrameBytes) {
            fail_socket(socket, QStringLiteral("JSON-RPC 帧超过允许大小。"));
            return;
        }

        auto frame = buffer_iterator.value().left(frame_end);
        buffer_iterator.value().remove(0, frame_end + 1);
        if (frame.endsWith('\r')) {
            frame.chop(1);
        }
        process_message(socket, frame);
        if (socket->state() != QLocalSocket::ConnectedState) {
            return;
        }
    }
}

auto LocalRpcServer::process_message(QLocalSocket* socket, const QByteArray& frame) -> void
{
    QJsonParseError parse_error;
    const auto document = QJsonDocument::fromJson(frame, &parse_error);
    if (parse_error.error != QJsonParseError::NoError || !document.isObject()) {
        send_error(socket, QJsonValue::Null, kParseError,
                   QStringLiteral("无法解析 JSON-RPC 请求。"));
        return;
    }
    handle_request(socket, document.object());
}

auto LocalRpcServer::handle_request(QLocalSocket* socket, const QJsonObject& request) -> void
{
    const auto id = request.value(QStringLiteral("id"));
    if (!valid_request_id(id) ||
        request.value(QStringLiteral("jsonrpc")).toString() != QStringLiteral("2.0") ||
        !request.value(QStringLiteral("method")).isString()) {
        send_error(socket, valid_request_id(id) ? id : QJsonValue::Null, kInvalidRequest,
                   QStringLiteral("JSON-RPC 请求格式无效。"));
        return;
    }

    const auto method = request.value(QStringLiteral("method")).toString();
    const auto params_value = request.value(QStringLiteral("params"));
    if (!params_value.isUndefined() && !params_value.isObject()) {
        send_error(socket, id, kInvalidParams, QStringLiteral("请求参数必须是 JSON 对象。"));
        return;
    }
    const auto params = params_value.toObject();

    if (method == QStringLiteral("system.hello")) {
        const auto minimum = params.value(QStringLiteral("min_protocol"));
        const auto maximum = params.value(QStringLiteral("max_protocol"));
        if (!valid_protocol_bound(minimum) || !valid_protocol_bound(maximum) ||
            minimum.toDouble() > maximum.toDouble()) {
            send_error(socket, id, kInvalidParams, QStringLiteral("协议版本范围参数无效。"));
            return;
        }
        if (minimum.toDouble() > kProtocolVersion || maximum.toDouble() < kProtocolVersion) {
            send_error(socket, id, kProtocolMismatch,
                       QStringLiteral("客户端与服务端没有共同支持的 IPC 协议版本。"));
            return;
        }
        negotiated_sockets_.insert(socket);
        send_response(
            socket, {{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
                     {QStringLiteral("id"), id},
                     {QStringLiteral("result"),
                      QJsonObject{{QStringLiteral("protocol_version"), kProtocolVersion},
                                  {QStringLiteral("application_version"), application_version_}}}});
        return;
    }

    if (!negotiated_sockets_.contains(socket)) {
        send_error(socket, id, kNegotiationRequired,
                   QStringLiteral("调用其他方法前必须先协商 IPC 协议版本。"));
        return;
    }
    if (method == QStringLiteral("system.status")) {
        send_response(
            socket, {{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
                     {QStringLiteral("id"), id},
                     {QStringLiteral("result"),
                      QJsonObject{{QStringLiteral("state"), QStringLiteral("ready")},
                                  {QStringLiteral("application_version"), application_version_}}}});
        return;
    }
    send_error(socket, id, kMethodNotFound, QStringLiteral("找不到请求的方法。"));
}

auto LocalRpcServer::send_response(QLocalSocket* socket, const QJsonObject& response) -> void
{
    QByteArray frame;
    QString error;
    if (!encode_frame(response, &frame, &error)) {
        last_error_ = error;
        socket->disconnectFromServer();
        return;
    }
    if (socket->write(frame) != frame.size()) {
        last_error_ = error.isEmpty() ? socket->errorString() : error;
        socket->disconnectFromServer();
    }
}

auto LocalRpcServer::send_error(QLocalSocket* socket, const QJsonValue& id, const int code,
                                const QString& message) -> void
{
    send_response(socket,
                  {{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
                   {QStringLiteral("id"), id},
                   {QStringLiteral("error"), QJsonObject{{QStringLiteral("code"), code},
                                                         {QStringLiteral("message"), message}}}});
}

auto LocalRpcServer::fail_socket(QLocalSocket* socket, const QString& message) -> void
{
    send_error(socket, QJsonValue::Null, kInvalidRequest, message);
    socket->disconnectFromServer();
}

} // namespace minas::ipc
