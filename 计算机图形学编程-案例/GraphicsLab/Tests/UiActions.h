#pragma once

#include "Core/LabView.h"
#include <QQuickWindow>
#include <QtTest>

// Repeater 的委托不一定在 QObject 子树里。按实际显示的图元树找按钮。
static QQuickItem *findItem(QQuickItem *parent, const QString &name)
{
    if (parent->objectName() == name)
        return parent;
    for (auto *child : parent->childItems()) {
        if (auto *found = findItem(child, name))
            return found;
    }
    return nullptr;
}

class UiActions
{
protected:
    QQuickWindow *window = nullptr;

    QQuickItem *item(const QString &name)
    {
        return findItem(window->contentItem(), name);
    }

    bool click(const QString &name)
    {
        auto *button = item(name);
        if (!button || !button->isVisible())
            return false;
        const auto point = button->mapToScene(button->boundingRect().center());
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, point.toPoint());
        QTest::qWait(55);
        return true;
    }

    QImage capture(const QString &name)
    {
        const auto image = window->grabWindow();
        if (qEnvironmentVariableIsSet("LAB_CAPTURE"))
            image.save(name + ".png");
        return image;
    }

    static bool hasContent(LabView *view, const QImage &image)
    {
        // 在画布内查找非背景像素，防止只有控件正常、实际着色器没有输出。
        const auto area = view->mapRectToScene(view->boundingRect()).adjusted(2, 2, -2, -2);
        int hits = 0;
        for (int y = area.top(); y < area.bottom(); y += 3) {
            for (int x = area.left(); x < area.right(); x += 3) {
                const auto pixel = image.pixelColor(QPointF(x, y).toPoint() * image.devicePixelRatio());
                if (pixel != QColor("#101c30"))
                    ++hits;
            }
        }
        return hits > 12;
    }
};
