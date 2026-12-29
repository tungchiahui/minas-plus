#include <minas/ipc/local_rpc_client.hpp>

#include <minas/ipc/rpc_protocol.hpp>

#include <QJsonDocument>
#include <QJsonParseError>

#include <utility>

namespace minas::ipc
{

LocalRpcClient::LocalRpcClient(QString server_name, QObject* parent)
    : QObject(parent), server_name_(std::move(server_name))
{
    connect(&socket_, &QLocalSocket::connected, this, &LocalRpcClient::connected_to_server);
    connect(&socket_, &QLocalSocket::disconnected, this,
            [this] { emit disconnected_from_server(); });
    connect(&socket_, &QLocalSocket::readyRead, this, &LocalRpcClient::read_available_messages);
    connect(&socket_, &QLocalSocket::errorOccurred, this,
            [this](QLocalSocket::LocalSocketError) { emit error_occurred(socket_.errorString()); });
}

auto LocalRpcClient::connect_to_server() -> void
{
    if (socket_.state() == QLocalSocket::UnconnectedState) {
        receive_buffer_.clear();
        socket_.connectToServer(server_name_, QIODevice::ReadWrite);
    }
}

auto LocalRpcClient::disconnect_from_server() -> void
{
    socket_.disconnectFromServer();
}

auto LocalRpcClient::is_connected() const -> bool
{
    return socket_.state() == QLocalSocket::ConnectedState;
}

auto LocalRpcClient::send_request(const QJsonObject& request) -> bool
{
    if (!is_connected()) {
        emit error_occurred(QStringLiteral("尚未连接到本地服务。"));
        return false;
    }
    QByteArray frame;
    QString error;
    if (!encode_frame(request, &frame, &error)) {
        emit error_occurred(error);
        return false;
    }
    if (socket_.write(frame) != frame.size()) {
        emit error_occurred(socket_.errorString());
        return false;
    }
    return true;
}

auto LocalRpcClient::read_available_messages() -> void
{
    while (true) {
        const auto frame_end = receive_buffer_.indexOf('\n');
        if (frame_end < 0 && receive_buffer_.size() > kMaximumFrameBytes) {
            fail(QStringLiteral("本地服务返回了过大的 JSON-RPC 帧。"));
            return;
        }
        if (frame_end < 0) {
            if (socket_.bytesAvailable() == 0) {
                return;
            }
            const auto read_limit = kMaximumFrameBytes + 1 - receive_buffer_.size();
            receive_buffer_.append(socket_.read(read_limit));
            continue;
        }
        if (frame_end > kMaximumFrameBytes) {
            fail(QStringLiteral("本地服务返回了过大的 JSON-RPC 帧。"));
            return;
        }

        auto frame = receive_buffer_.left(frame_end);
        receive_buffer_.remove(0, frame_end + 1);
        if (frame.endsWith('\r')) {
            frame.chop(1);
        }
        QJsonParseError parse_error;
        const auto document = QJsonDocument::fromJson(frame, &parse_error);
        if (parse_error.error != QJsonParseError::NoError || !document.isObject()) {
            fail(QStringLiteral("本地服务返回了无效的 JSON-RPC 响应。"));
            return;
        }
        const auto message = document.object();
        if (message.value(QStringLiteral("jsonrpc")).toString() != QStringLiteral("2.0") ||
            !message.contains(QStringLiteral("id")) ||
            (!message.contains(QStringLiteral("result")) &&
             !message.contains(QStringLiteral("error")))) {
            fail(QStringLiteral("本地服务返回了不符合 JSON-RPC 2.0 的响应。"));
            return;
        }
        emit message_received(message);
    }
}

auto LocalRpcClient::fail(const QString& message) -> void
{
    emit error_occurred(message);
    socket_.abort();
}

} // namespace minas::ipc
