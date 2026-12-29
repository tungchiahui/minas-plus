#include <minas/version.hpp>

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTimer>

#include <cstdlib>

auto main(int argc, char* argv[]) -> int
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("minas"));
    QCoreApplication::setApplicationVersion(QString::fromLatin1(minas::version()));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption smoke_test(QStringLiteral("smoke-test"),
                                        QObject::tr("绘制首帧后退出。"));
    parser.addOption(smoke_test);
    parser.process(app);

    QQmlApplicationEngine engine;
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/MiNAS/Main.qml")));
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().value(0));
    if (!window) {
        return EXIT_FAILURE;
    }
    if (parser.isSet(smoke_test)) {
        QObject::connect(window, &QQuickWindow::frameSwapped, &app, &QCoreApplication::quit,
                         Qt::QueuedConnection);
        QTimer::singleShot(10000, &app, [] { QCoreApplication::exit(EXIT_FAILURE); });
    }
    return app.exec();
}
