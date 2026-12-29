#include <minas/ipc/local_rpc_client.hpp>
#include <minas/ipc/local_rpc_server.hpp>
#include <minas/ipc/rpc_protocol.hpp>

#include <QCoreApplication>
#include <QJsonObject>
#include <QTimer>
#include <QUuid>

#include <cstdlib>
#include <iostream>

namespace
{

auto fail(QCoreApplication& application, const char* message) -> void
{
    std::cerr << message << '\n';
    application.exit(EXIT_FAILURE);
}

auto has_error(const QJsonObject& response, const int expected_code) -> bool
{
    return response.value(QStringLiteral("error"))
               .toObject()
               .value(QStringLiteral("code"))
               .toInt() == expected_code;
}

} // namespace

auto main(int argc, char* argv[]) -> int
{
    QCoreApplication application(argc, argv);
    auto frame = QByteArray{};
    QString frame_error;
    if (!minas::ipc::encode_frame(minas::ipc::make_request(1, QStringLiteral("system.hello")),
                                  &frame, &frame_error) ||
        !frame.endsWith('\n')) {
        std::cerr << "Could not encode a newline-delimited JSON-RPC frame.\n";
        return EXIT_FAILURE;
    }
    if (minas::ipc::encode_frame({{QStringLiteral("payload"),
                                   QString(minas::ipc::kMaximumFrameBytes, QLatin1Char('x'))}},
                                 &frame, &frame_error)) {
        std::cerr << "Oversized JSON-RPC frames should be rejected.\n";
        return EXIT_FAILURE;
    }

    const auto server_name =
        QStringLiteral("minas-test-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    minas::ipc::LocalRpcServer server({server_name, QStringLiteral("0.0.2")});
    if (!server.listen()) {
        std::cerr << server.last_error().toStdString() << '\n';
        return EXIT_FAILURE;
    }
    minas::ipc::LocalRpcClient client(server_name);
    auto phase = 0;
    auto connection_count = 0;
    QObject::connect(&client, &minas::ipc::LocalRpcClient::connected_to_server, &application, [&] {
        ++connection_count;
        if (connection_count == 1) {
            phase = 1;
            client.send_request(minas::ipc::make_request(1, QStringLiteral("system.status")));
        } else {
            phase = 6;
            client.send_request(minas::ipc::make_request(5, QStringLiteral("system.status")));
        }
    });
    QObject::connect(
        &client, &minas::ipc::LocalRpcClient::message_received, &application,
        [&](const QJsonObject& response) {
            const auto id = response.value(QStringLiteral("id")).toInt(-1);
            if (phase == 1 && id == 1) {
                if (!has_error(response, -32002)) {
                    fail(application, "An unnegotiated method should be rejected.");
                    return;
                }
                phase = 2;
                client.send_request(minas::ipc::make_request(
                    2, QStringLiteral("system.hello"),
                    {{QStringLiteral("min_protocol"), minas::ipc::kProtocolVersion},
                     {QStringLiteral("max_protocol"), minas::ipc::kProtocolVersion}}));
                return;
            }
            if (phase == 2 && id == 2) {
                const auto result = response.value(QStringLiteral("result")).toObject();
                if (result.value(QStringLiteral("protocol_version")).toInt() !=
                    minas::ipc::kProtocolVersion) {
                    fail(application, "The server selected an unexpected protocol.");
                    return;
                }
                phase = 3;
                client.send_request(minas::ipc::make_request(3, QStringLiteral("system.status")));
                return;
            }
            if (phase == 3 && id == 3) {
                const auto result = response.value(QStringLiteral("result")).toObject();
                if (result.value(QStringLiteral("state")).toString() != QStringLiteral("ready")) {
                    fail(application, "The daemon status should be ready.");
                    return;
                }
                phase = 4;
                client.send_request(minas::ipc::make_request(
                    4, QStringLiteral("system.hello"),
                    {{QStringLiteral("min_protocol"), minas::ipc::kProtocolVersion + 1},
                     {QStringLiteral("max_protocol"), minas::ipc::kProtocolVersion + 2}}));
                return;
            }
            if (phase == 4 && id == 4) {
                if (!has_error(response, -32001)) {
                    fail(application, "Incompatible protocol versions should be rejected.");
                    return;
                }
                phase = 5;
                client.disconnect_from_server();
                return;
            }
            if (phase == 6 && id == 5) {
                if (!has_error(response, -32002)) {
                    fail(application, "A reconnected client must renegotiate its protocol.");
                    return;
                }
                phase = 7;
                application.exit(EXIT_SUCCESS);
            }
        });
    QObject::connect(
        &client, &minas::ipc::LocalRpcClient::disconnected_from_server, &application, [&] {
            if (phase == 5) {
                QTimer::singleShot(20, &client, [&client] { client.connect_to_server(); });
            }
        });
    QObject::connect(&client, &minas::ipc::LocalRpcClient::error_occurred, &application,
                     [&](const QString& message) {
                         std::cerr << message.toStdString() << '\n';
                         application.exit(EXIT_FAILURE);
                     });
    QTimer::singleShot(5000, &application, [&] {
        if (phase != 7) {
            std::cerr << "IPC exchange stalled at phase " << phase << " after " << connection_count
                      << " connections.\n";
            fail(application, "The local JSON-RPC exchange timed out.");
        }
    });
    client.connect_to_server();
    const auto result = application.exec();
    server.close();
    return result;
}
