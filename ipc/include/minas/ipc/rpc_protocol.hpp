#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>

namespace minas::ipc
{

inline constexpr int kProtocolVersion = 1;
inline constexpr qsizetype kMaximumFrameBytes = 64 * 1024;

[[nodiscard]] auto default_server_name() -> QString;
[[nodiscard]] auto make_request(const QJsonValue& id, const QString& method,
                                const QJsonObject& params = {}) -> QJsonObject;
[[nodiscard]] auto encode_frame(const QJsonObject& message, QByteArray* frame,
                                QString* error = nullptr) -> bool;

} // namespace minas::ipc
