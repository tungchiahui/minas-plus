#include <minas/storage/preferences.hpp>

#include <QSettings>

#include <cmath>
#include <utility>

namespace minas::storage
{

Preferences::Preferences(QString file_path) : file_path_(std::move(file_path)) {}

auto Preferences::interface_language() const -> QString
{
    QSettings settings(file_path_, QSettings::IniFormat);
    return settings.value(QStringLiteral("ui/interface_language"), QStringLiteral("zh_CN"))
        .toString();
}

auto Preferences::set_interface_language(const QString& language) -> bool
{
    if (language.isEmpty() || language.contains(QLatin1Char('\n')) ||
        language.contains(QLatin1Char('\r'))) {
        return false;
    }
    QSettings settings(file_path_, QSettings::IniFormat);
    settings.setValue(QStringLiteral("ui/interface_language"), language);
    settings.sync();
    return settings.status() == QSettings::NoError;
}

auto Preferences::scale_factor() const -> double
{
    QSettings settings(file_path_, QSettings::IniFormat);
    return settings.value(QStringLiteral("ui/scale_factor"), 1.0).toDouble();
}

auto Preferences::set_scale_factor(const double scale_factor) -> bool
{
    if (!std::isfinite(scale_factor) || scale_factor < 0.75 || scale_factor > 4.0) {
        return false;
    }
    QSettings settings(file_path_, QSettings::IniFormat);
    settings.setValue(QStringLiteral("ui/scale_factor"), scale_factor);
    settings.sync();
    return settings.status() == QSettings::NoError;
}

} // namespace minas::storage
