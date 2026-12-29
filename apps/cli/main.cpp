#include <minas/version.hpp>

#include <QCommandLineParser>
#include <QCoreApplication>

auto main(int argc, char* argv[]) -> int
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("minas-cli"));
    QCoreApplication::setApplicationVersion(QString::fromLatin1(minas::version()));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QObject::tr("MiNAS Plus 命令行客户端，目前仅提供帮助和版本信息。"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(app);
    parser.showHelp(parser.positionalArguments().isEmpty() ? 0 : 1);
}
