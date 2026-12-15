#pragma once

#include <QObject>
#include <QStringList>

// 笔记和示例源码均来自只读 Qt 资源。移动程序后无需寻找仓库或联网。
class Reader : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;
    Q_INVOKABLE QString notes(int chapter) const;
    Q_INVOKABLE QStringList sources(int chapter) const;
    Q_INVOKABLE QString source(const QString &path) const;
};
