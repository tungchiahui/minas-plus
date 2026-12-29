#include <minas/ipc/rpc_protocol.hpp>

#include <QJsonDocument>

namespace minas::ipc
{

auto default_server_name() -> QString
{
    return QStringLiteral("minas-plus-rpc-v1");
}

auto make_request(const QJsonValue& id, const QString& method,
                  const QJsonObject& params) -> QJsonObject
{
    return {{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
            {QStringLiteral("id"), id},
            {QStringLiteral("method"), method},
            {QStringLiteral("params"), params}};
}

auto encode_frame(const QJsonObject& message, QByteArray* frame, QString* error) -> bool
{
    if (frame == nullptr) {
        if (error != nullptr) {
            *error = QStringLiteral("JSON-RPC 帧输出参数无效。");
        }
        return false;
    }

    auto encoded = QJsonDocument(message).toJson(QJsonDocument::Compact);
    if (encoded.size() > kMaximumFrameBytes) {
        if (error != nullptr) {
            *error = QStringLiteral("JSON-RPC 消息超过允许大小。");
        }
        return false;
    }
    encoded.append('\n');
    *frame = encoded;
    return true;
}

} // namespace minas::ipc
