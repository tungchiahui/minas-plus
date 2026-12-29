#include <minas/version.hpp>
#ifdef MINAS_HAS_IPC
#include <minas/ipc/local_rpc_client.hpp>
#include <minas/ipc/rpc_protocol.hpp>
#endif

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QJsonObject>
#include <QTextStream>
#include <QTimer>

#include <cstdlib>

auto main(int argc, char* argv[]) -> int
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("minas-cli"));
    QCoreApplication::setApplicationVersion(QString::fromLatin1(minas::version()));

    QCommandLineParser parser;
    parser.setApplicationDescription(QObject::tr("MiNAS Plus 命令行客户端。"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption daemon_status(QStringLiteral("daemon-status"),
                                           QObject::tr("查询独立后台服务状态。"));
    parser.addOption(daemon_status);
    parser.process(app);
    if (!parser.positionalArguments().isEmpty()) {
        parser.showHelp(EXIT_FAILURE);
    }
    if (parser.isSet(daemon_status)) {
#ifdef MINAS_HAS_IPC
        minas::ipc::LocalRpcClient client(minas::ipc::default_server_name());
        auto finished = false;
        auto request_status = false;
        const auto finish = [&app, &finished](const int exit_code) {
            if (!finished) {
                finished = true;
                QCoreApplication::exit(exit_code);
            }
        };
        QObject::connect(&client, &minas::ipc::LocalRpcClient::connected_to_server, &app,
                         [&client, &request_status, &finish] {
                             request_status = client.send_request(minas::ipc::make_request(
                                 1, QStringLiteral("system.hello"),
                                 {{QStringLiteral("min_protocol"), minas::ipc::kProtocolVersion},
                                  {QStringLiteral("max_protocol"), minas::ipc::kProtocolVersion}}));
                             if (!request_status) {
                                 finish(EXIT_FAILURE);
                             }
                         });
        QObject::connect(
            &client, &minas::ipc::LocalRpcClient::message_received, &app,
            [&client, &request_status, &finish](const QJsonObject& response) {
                if (response.contains(QStringLiteral("error"))) {
                    QTextStream(stderr) << response.value(QStringLiteral("error"))
                                               .toObject()
                                               .value(QStringLiteral("message"))
                                               .toString()
                                        << '\n';
                    finish(EXIT_FAILURE);
                    return;
                }
                const auto id = response.value(QStringLiteral("id")).toInt();
                if (id == 1) {
                    const auto result = response.value(QStringLiteral("result")).toObject();
                    if (result.value(QStringLiteral("protocol_version")).toInt() !=
                        minas::ipc::kProtocolVersion) {
                        QTextStream(stderr)
                            << QObject::tr("后台服务返回了不兼容的 IPC 协议版本。\n");
                        finish(EXIT_FAILURE);
                        return;
                    }
                    request_status = client.send_request(
                        minas::ipc::make_request(2, QStringLiteral("system.status")));
                    if (!request_status) {
                        finish(EXIT_FAILURE);
                    }
                    return;
                }
                if (id != 2) {
                    QTextStream(stderr) << QObject::tr("后台服务返回了意外的响应编号。\n");
                    finish(EXIT_FAILURE);
                    return;
                }
                const auto result = response.value(QStringLiteral("result")).toObject();
                QTextStream(stdout)
                    << QObject::tr("后台服务：%1（版本 %2，协议 %3）\n")
                           .arg(result.value(QStringLiteral("state")).toString(),
                                result.value(QStringLiteral("application_version")).toString(),
                                QString::number(minas::ipc::kProtocolVersion));
                finish(EXIT_SUCCESS);
            });
        QObject::connect(&client, &minas::ipc::LocalRpcClient::error_occurred, &app,
                         [&finish](const QString& message) {
                             QTextStream(stderr) << message << '\n';
                             finish(EXIT_FAILURE);
                         });
        QTimer::singleShot(3000, &app, [&finish] { finish(EXIT_FAILURE); });
        client.connect_to_server();
        return app.exec();
#else
        QTextStream(stderr) << QObject::tr("当前构建未启用本地 IPC。\n");
        return EXIT_FAILURE;
#endif
    }
    parser.showHelp(EXIT_SUCCESS);
}
