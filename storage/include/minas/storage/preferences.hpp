#pragma once

#include <QString>

namespace minas::storage
{

class Preferences final
{
public:
    explicit Preferences(QString file_path);

    [[nodiscard]] auto interface_language() const -> QString;
    auto set_interface_language(const QString& language) -> bool;

    [[nodiscard]] auto scale_factor() const -> double;
    auto set_scale_factor(double scale_factor) -> bool;

private:
    QString file_path_;
};

} // namespace minas::storage
