#pragma once

#include <QByteArray>
#include <QString>

namespace minas::storage
{

class CredentialStore
{
public:
    virtual ~CredentialStore() = default;

    [[nodiscard]] virtual auto is_available() const noexcept -> bool = 0;
    virtual auto store(const QString& reference, const QByteArray& secret,
                       QString* error) -> bool = 0;
    virtual auto load(const QString& reference, QByteArray* secret,
                      QString* error) const -> bool = 0;
    virtual auto remove(const QString& reference, QString* error) -> bool = 0;
};

class SystemCredentialStore final : public CredentialStore
{
public:
    [[nodiscard]] auto is_available() const noexcept -> bool override;
    auto store(const QString& reference, const QByteArray& secret, QString* error) -> bool override;
    auto load(const QString& reference, QByteArray* secret, QString* error) const -> bool override;
    auto remove(const QString& reference, QString* error) -> bool override;
};

} // namespace minas::storage
