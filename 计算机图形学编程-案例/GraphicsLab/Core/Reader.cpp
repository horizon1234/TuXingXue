#include "Reader.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>

static QString readText(const QString &resource)
{
    QFile file(resource);
    if (!file.open(QIODevice::ReadOnly))
        return QStringLiteral("无法读取资源 %1").arg(resource);
    return QString::fromUtf8(file.readAll());
}

QString Reader::notes(int chapter) const
{
    QString markdown = readText(QStringLiteral(":/Notes/Chapter%1.md").arg(chapter, 2, 10, QChar('0')));
    // 原文里的相对链接也能在代码仓库里打开。应用内则跳转到打包好的源码。
    markdown.replace(QRegularExpression(R"(\]\([^\n()]*GraphicsLab/)"), "](source:");
    // 矢量插图由 QML 的 Image 单独等比缩放，避免挤出窄窗口。
    markdown.remove(QRegularExpression(R"(!\[[^\]]*\]\(assets/[^)]*\.svg\))"));
    return markdown;
}

QStringList Reader::sources(int chapter) const
{
    QStringList files;
    const QString folder = QStringLiteral("Chapter%1").arg(chapter, 2, 10, QChar('0'));
    for (const auto &name : {folder, QStringLiteral("Core"), QStringLiteral("Ui")}) {
        QDir dir(":/" + name);
        for (const auto &file : dir.entryList(QDir::Files, QDir::Name)) {
            const auto path = name + "/" + file;
            if (name == folder && file.endsWith("Scene.cpp"))
                files.prepend(path);
            else if (!file.endsWith(".png") && !file.endsWith(".svg"))
                files.append(path);
        }
    }
    files.append("Main.cpp");
    return files;
}

QString Reader::source(const QString &path) const
{
    // 固定使用 :/ 前缀，任何链接都不能打开用户磁盘上的其他文件。
    return readText(":/" + path);
}
