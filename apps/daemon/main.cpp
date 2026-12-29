#include <minas/version.hpp>

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QTimer>

#include <cstdlib>

auto main(int argc, char* argv[]) -> int
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("minas-daemon"));
    QCoreApplication::setApplicationVersion(QString::fromLatin1(minas::version()));

    QCommandLineParser parser;
    parser.setApplicationDescription(QObject::tr("MiNAS Plus 前台服务进程，当前仅运行事件循环。"));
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
    return app.exec();
}
