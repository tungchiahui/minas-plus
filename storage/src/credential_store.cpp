#include <minas/storage/credential_store.hpp>

#include <QObject>
#include <QProcess>
#include <QStandardPaths>

#ifdef Q_OS_WIN
// wincred.h uses declarations from windows.h and must follow it.
// clang-format off
#include <windows.h>
#include <wincred.h>
// clang-format on
#endif

namespace minas::storage
{
namespace
{

auto set_error(QString* error, const QString& message) -> void
{
    if (error != nullptr) {
        *error = message;
    }
}

auto valid_reference(const QString& reference) -> bool
{
    return !reference.isEmpty() && !reference.contains(QLatin1Char('\n')) &&
           !reference.contains(QLatin1Char('\r'));
}

#ifndef Q_OS_WIN
auto run_secret_tool(const QStringList& arguments, const QByteArray& input, QByteArray* output,
                     QString* error) -> bool
{
    QProcess process;
    process.setProgram(QStringLiteral("secret-tool"));
    process.setArguments(arguments);
    process.start();
    if (!process.waitForStarted(5000)) {
        set_error(error, QObject::tr("系统安全存储不可用：无法启动 secret-tool。"));
        return false;
    }
    if (!input.isEmpty()) {
        process.write(input);
    }
    process.closeWriteChannel();
    if (!process.waitForFinished(5000)) {
        process.kill();
        process.waitForFinished(1000);
        set_error(error, QObject::tr("系统安全存储操作超时。"));
        return false;
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        set_error(error, QString::fromUtf8(process.readAllStandardError()).trimmed());
        if (error != nullptr && error->isEmpty()) {
            *error = QObject::tr("系统安全存储操作失败。");
        }
        return false;
    }
    if (output != nullptr) {
        *output = process.readAllStandardOutput();
    }
    return true;
}
#endif

} // namespace

auto SystemCredentialStore::is_available() const noexcept -> bool
{
#ifdef Q_OS_WIN
    return true;
#elif defined(Q_OS_LINUX)
    return !QStandardPaths::findExecutable(QStringLiteral("secret-tool")).isEmpty();
#else
    return false;
#endif
}

auto SystemCredentialStore::store(const QString& reference, const QByteArray& secret,
                                  QString* error) -> bool
{
    if (!valid_reference(reference) || secret.isEmpty()) {
        set_error(error, QObject::tr("凭据引用或凭据内容无效。"));
        return false;
    }
    if (!is_available()) {
        set_error(error, QObject::tr("系统安全存储不可用，不会回退到明文文件。"));
        return false;
    }

#ifdef Q_OS_WIN
    const auto target_name = QStringLiteral("MiNAS Plus/%1").arg(reference).toStdWString();
    CREDENTIALW credential{};
    credential.Type = CRED_TYPE_GENERIC;
    credential.TargetName = const_cast<wchar_t*>(target_name.c_str());
    credential.CredentialBlobSize = static_cast<DWORD>(secret.size());
    credential.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<char*>(secret.constData()));
    credential.Persist = CRED_PERSIST_LOCAL_MACHINE;
    if (CredWriteW(&credential, 0) == FALSE) {
        set_error(error, QObject::tr("无法写入 Windows 凭据管理器。"));
        return false;
    }
    return true;
#else
    return run_secret_tool({QStringLiteral("store"),
                            QStringLiteral("--label=MiNAS Plus credential"),
                            QStringLiteral("application"), QStringLiteral("minas-plus"),
                            QStringLiteral("reference"), reference},
                           secret, nullptr, error);
#endif
}

auto SystemCredentialStore::load(const QString& reference, QByteArray* secret,
                                 QString* error) const -> bool
{
    if (secret == nullptr || !valid_reference(reference)) {
        set_error(error, QObject::tr("凭据引用无效。"));
        return false;
    }
    if (!is_available()) {
        set_error(error, QObject::tr("系统安全存储不可用，不会读取明文文件。"));
        return false;
    }

#ifdef Q_OS_WIN
    const auto target_name = QStringLiteral("MiNAS Plus/%1").arg(reference).toStdWString();
    PCREDENTIALW credential = nullptr;
    if (CredReadW(target_name.c_str(), CRED_TYPE_GENERIC, 0, &credential) == FALSE) {
        set_error(error, QObject::tr("未找到对应的系统凭据。"));
        return false;
    }
    *secret = QByteArray(reinterpret_cast<const char*>(credential->CredentialBlob),
                         static_cast<qsizetype>(credential->CredentialBlobSize));
    CredFree(credential);
    return true;
#else
    QByteArray output;
    if (!run_secret_tool({QStringLiteral("lookup"), QStringLiteral("application"),
                          QStringLiteral("minas-plus"), QStringLiteral("reference"), reference},
                         {}, &output, error)) {
        return false;
    }
    if (output.endsWith('\n')) {
        output.chop(1);
    }
    *secret = output;
    return true;
#endif
}

auto SystemCredentialStore::remove(const QString& reference, QString* error) -> bool
{
    if (!valid_reference(reference)) {
        set_error(error, QObject::tr("凭据引用无效。"));
        return false;
    }
    if (!is_available()) {
        set_error(error, QObject::tr("系统安全存储不可用，不会删除明文文件。"));
        return false;
    }

#ifdef Q_OS_WIN
    const auto target_name = QStringLiteral("MiNAS Plus/%1").arg(reference).toStdWString();
    if (CredDeleteW(target_name.c_str(), CRED_TYPE_GENERIC, 0) == FALSE) {
        set_error(error, QObject::tr("无法删除 Windows 凭据。"));
        return false;
    }
    return true;
#else
    return run_secret_tool({QStringLiteral("clear"), QStringLiteral("application"),
                            QStringLiteral("minas-plus"), QStringLiteral("reference"), reference},
                           {}, nullptr, error);
#endif
}

} // namespace minas::storage
