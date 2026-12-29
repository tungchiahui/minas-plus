#include "app_view_model.hpp"

#include <minas/version.hpp>

auto AppViewModel::version() const -> QString
{
    return QString::fromLatin1(minas::version());
}

auto AppViewModel::qt_version() const -> QString
{
    return QString::fromLatin1(qVersion());
}
