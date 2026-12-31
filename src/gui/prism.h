// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QString>

class QAction;
class QColor;
class QListWidget;
class QMenu;
class QPainter;
class QSplitter;
class QStyleOptionViewItem;
class QToolBar;
class QWidget;

namespace Prism
{
    QString scheme();
    bool enabled();
    bool spatial();
    bool light();
    void addBackdrop(QWidget *widget);
    QSplitter *createSplitter(QWidget *parent);
    void installMenu(QMenu *view);
    void styleAddButton(QToolBar *toolbar, QAction *action);
    QWidget *transferPane(QSplitter *details, QMenu *view);
    QWidget *compactFilters(QListWidget *list, QWidget *scroll, QWidget *sidebar);
    QWidget *sidebarHeader(QWidget *sidebar);
    void styleStatusList(QListWidget *list);
    void drawProgress(QPainter *painter, const QStyleOptionViewItem &option,
        const QString &label, qreal progress, const QColor &color);
}
