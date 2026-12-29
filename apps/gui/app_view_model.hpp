#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class AppViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString version READ version CONSTANT FINAL)
    Q_PROPERTY(QString qtVersion READ qt_version CONSTANT FINAL)

public:
    using QObject::QObject;

    [[nodiscard]] auto version() const -> QString;
    [[nodiscard]] auto qt_version() const -> QString;
};
