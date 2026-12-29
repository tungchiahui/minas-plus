#include <minas/version.hpp>
#ifdef MINAS_HAS_IPC
#include <minas/ipc/local_rpc_server.hpp>
#include <minas/ipc/rpc_protocol.hpp>
#endif

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QTextStream>
#include <QTimer>

#include <cstdlib>

auto main(int argc, char* argv[]) -> int
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("minas-daemon"));
    QCoreApplication::setApplicationVersion(QString::fromLatin1(minas::version()));

    QCommandLineParser parser;
    parser.setApplicationDescription(QObject::tr("MiNAS Plus 前台服务进程。"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption smoke_test(QStringLiteral("smoke-test"),
                                        QObject::tr("启动事件循环后立即退出。"));
    parser.addOption(smoke_test);
    parser.process(app);
    if (!parser.positionalArguments().isEmpty()) {
        parser.showHelp(EXIT_FAILURE);
    }
    if (parser.isSet(smoke_test)) {
        QTimer::singleShot(0, &app, &QCoreApplication::quit);
    }
#ifdef MINAS_HAS_IPC
    minas::ipc::LocalRpcServer rpc_server(
        {minas::ipc::default_server_name(), QString::fromLatin1(minas::version())});
    if (!parser.isSet(smoke_test) && !rpc_server.listen()) {
        QTextStream(stderr)
            << QObject::tr("无法启动本地 IPC 服务：%1\n").arg(rpc_server.last_error());
        return EXIT_FAILURE;
    }
#endif
    return app.exec();
}
