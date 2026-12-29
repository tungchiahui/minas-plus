#include "app_view_model.hpp"

#include <minas/ipc/rpc_protocol.hpp>
#include <minas/version.hpp>

#include <utility>

AppViewModel::AppViewModel(QObject* parent)
    : QObject(parent), rpc_client_(minas::ipc::default_server_name())
{
    reconnect_timer_.setInterval(3000);
    reconnect_timer_.setSingleShot(true);
    connect(&reconnect_timer_, &QTimer::timeout, this, [this] { rpc_client_.connect_to_server(); });
    connect(&rpc_client_, &minas::ipc::LocalRpcClient::connected_to_server, this, [this] {
        reconnect_timer_.stop();
        set_daemon_state(tr("正在协商后台服务…"), false);
        request_step_ = 1;
        rpc_client_.send_request(minas::ipc::make_request(
            1, QStringLiteral("system.hello"),
            {{QStringLiteral("min_protocol"), minas::ipc::kProtocolVersion},
             {QStringLiteral("max_protocol"), minas::ipc::kProtocolVersion}}));
    });
    connect(&rpc_client_, &minas::ipc::LocalRpcClient::message_received, this,
            &AppViewModel::handle_daemon_message);
    connect(&rpc_client_, &minas::ipc::LocalRpcClient::error_occurred, this, [this] {
        set_daemon_state(tr("后台服务不可用"), false);
        reconnect_timer_.start();
    });
    connect(&rpc_client_, &minas::ipc::LocalRpcClient::disconnected_from_server, this, [this] {
        set_daemon_state(tr("后台服务已断开"), false);
        reconnect_timer_.start();
    });
    set_daemon_state(tr("正在连接后台服务…"), false);
    rpc_client_.connect_to_server();
}

auto AppViewModel::version() const -> QString
{
    return QString::fromLatin1(minas::version());
}

auto AppViewModel::qt_version() const -> QString
{
    return QString::fromLatin1(qVersion());
}

auto AppViewModel::daemon_connected() const -> bool
{
    return daemon_connected_;
}

auto AppViewModel::daemon_version() const -> QString
{
    return daemon_version_;
}

auto AppViewModel::daemon_state() const -> QString
{
    return daemon_state_;
}

auto AppViewModel::set_daemon_state(QString state, const bool connected, QString version) -> void
{
    if (daemon_state_ == state && daemon_connected_ == connected && daemon_version_ == version) {
        return;
    }
    daemon_state_ = std::move(state);
    daemon_connected_ = connected;
    daemon_version_ = std::move(version);
    emit daemon_state_changed();
}

auto AppViewModel::handle_daemon_message(const QJsonObject& message) -> void
{
    if (message.contains(QStringLiteral("error"))) {
        set_daemon_state(tr("后台服务协议协商失败"), false);
        return;
    }
    const auto id = message.value(QStringLiteral("id")).toInt(-1);
    const auto result = message.value(QStringLiteral("result")).toObject();
    if (id == 1 && request_step_ == 1) {
        if (result.value(QStringLiteral("protocol_version")).toInt() !=
            minas::ipc::kProtocolVersion) {
            set_daemon_state(tr("后台服务协议版本不兼容"), false);
            return;
        }
        const auto application_version =
            result.value(QStringLiteral("application_version")).toString();
        set_daemon_state(tr("正在读取后台服务状态…"), false, application_version);
        request_step_ = 2;
        rpc_client_.send_request(minas::ipc::make_request(2, QStringLiteral("system.status")));
        return;
    }
    if (id == 2 && request_step_ == 2) {
        set_daemon_state(tr("后台服务就绪"), true,
                         result.value(QStringLiteral("application_version")).toString());
    }
}
