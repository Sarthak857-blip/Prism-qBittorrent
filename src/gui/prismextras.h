// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QWidget>
#include <array>

class QBoxLayout;
class QAbstractItemView;
class QCheckBox;
class QLabel;
class QListWidget;
class QStackedWidget;
class QToolBar;
class QMenu;
class QPushButton;
namespace BitTorrent { class Torrent; }

namespace Prism
{
    bool motion();
    void jumpToTransfer(QAbstractItemView *table);
    void decorateWindow(QWidget *window);
    void setupTools(QToolBar *tools, QMenu *view, QAction *options, QAction *lock);
    void setupSettings(QBoxLayout *layout, QListWidget *pages, QStackedWidget *stack);
    void updateAddMode(QLabel *mode, QPushButton *accept, bool active);
    void setupAddDialog(QBoxLayout *layout, QCheckBox *start, QPushButton *accept);

    class Inspector final : public QWidget
    {
    public:
        explicit Inspector(QWidget *parent);
        void refresh(const BitTorrent::Torrent *torrent);
    private:
        void paintEvent(QPaintEvent *) override;
        QString m_name;
        QString m_size;
        QString m_path;
        std::array<QString, 4> m_values;
        qreal m_progress = 0;
    };
}
