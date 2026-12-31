/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2025  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2006  Christophe Dumez <chris@qbittorrent.org>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If you
 * modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#include "transferlistdelegate.h"
#include "prism.h"

#include <QModelIndex>
#include <QAbstractItemView>
#include <QApplication>
#include <QPainter>
#include <QStyle>
#include <QTimer>
#include <QElapsedTimer>
#include <QHash>
#include "prismextras.h"

#include "base/preferences.h"
#include "transferlistmodel.h"

namespace
{
    // One short transition per changed visible cell, with no idle repaint loop.
    class ProgressMotion final : public QObject
    {
    public:
        explicit ProgressMotion(QAbstractItemView *view) : QObject(view), m_view(view)
        {
            m_clock.start();
            m_tick.setInterval(24);
            connect(&m_tick, &QTimer::timeout, this, [this]
            {
                const auto now = m_clock.elapsed();
                bool running = false;
                for (auto it = m_cells.begin(); it != m_cells.end();)
                {
                    if (!it.key().isValid() || (now - it->seen > 3000))
                    {
                        it = m_cells.erase(it);
                        continue;
                    }
                    if (it->from != it->to)
                    {
                        if (now - it->start >= 280 || !Prism::motion())
                            it->from = it->to;
                        else
                            running = true;
                        m_view->update(it.key());
                    }
                    ++it;
                }
                if (!running)
                    m_tick.stop();
            });
        }
        qreal value(const QModelIndex &index, qreal next)
        {
            const auto now = m_clock.elapsed();
            if (m_cells.size() > 512)
                m_cells.clear();
            auto &cell = m_cells[QPersistentModelIndex(index)];
            if (!Prism::motion() || cell.seen < 0 || now - cell.seen > 3000 || next < cell.to)
                cell = {next, next, now, now};
            cell.seen = now;
            if (cell.to != next)
            {
                cell = {cell.current(now), next, now, now};
                if (!m_tick.isActive())
                    m_tick.start();
            }
            return cell.current(now);
        }
    private:
        struct Cell
        {
            qreal from = 0;
            qreal to = 0;
            qint64 start = 0;
            qint64 seen = -1;
            qreal current(qint64 now) const
            {
                const qreal r = std::clamp((now - start) / 280.0, 0.0, 1.0);
                return to - (to - from) * (1 - r) * (1 - r);
            }
        };
        QHash<QPersistentModelIndex, Cell> m_cells;
        QElapsedTimer m_clock;
        QTimer m_tick;
        QAbstractItemView *m_view;
    };
}

TransferListDelegate::TransferListDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
    if (auto *view = qobject_cast<QAbstractItemView *>(parent); Prism::enabled() && view)
    {
        auto *motion = new ProgressMotion(view);
        m_progress = [motion](const QModelIndex &cell, qreal value) { return motion->value(cell, value); };
    }
}

QSize TransferListDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    // Reimplementing sizeHint() because the 'name' column contains text+icon.
    // When that WHOLE column goes out of view(eg user scrolls horizontally)
    // the rows shrink if the text's height is smaller than the icon's height.
    // This happens because icon from the 'name' column is no longer drawn.

    if (m_nameColHeight == -1)
    {
        const QModelIndex nameColumn = index.sibling(index.row(), TransferListModel::TR_NAME);
        m_nameColHeight = QStyledItemDelegate::sizeHint(option, nameColumn).height();
    }

    QSize size = QStyledItemDelegate::sizeHint(option, index);
    size.setHeight(std::max(m_nameColHeight, size.height()));
    if (Prism::enabled())
    {
        const bool compact = parent() && parent()->property("prismCompact").toBool();
        size.setHeight(std::max(size.height(), option.fontMetrics.height() + (compact ? 12 : (Prism::spatial() ? 25 : 20))));
    }
    return size;
}

void TransferListDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    if (Prism::enabled() && (index.column() == TransferListModel::TR_STATUS))
    {
        using BitTorrent::TorrentState;
        const auto state = index.data(TransferListModel::UnderlyingDataRole).value<TorrentState>();
        QColor ink = option.palette.color(QPalette::Link);
        switch (state)
        {
        case TorrentState::StoppedUploading:
        case TorrentState::Uploading:
        case TorrentState::ForcedUploading:
        case TorrentState::StalledUploading:
            ink = Prism::light() ? QColor(0, 111, 105) : QColor(95, 231, 191);
            break;
        case TorrentState::Error:
        case TorrentState::MissingFiles:
            ink = Prism::light() ? QColor(181, 27, 66) : QColor(255, 134, 148);
            break;
        case TorrentState::StoppedDownloading:
        case TorrentState::Unknown:
            ink = Prism::light() ? QColor(55, 77, 105) : QColor(195, 202, 225);
            break;
        case TorrentState::CheckingDownloading:
        case TorrentState::CheckingUploading:
        case TorrentState::CheckingResumeData:
        case TorrentState::StalledDownloading:
        case TorrentState::QueuedDownloading:
        case TorrentState::QueuedUploading:
            ink = Prism::light() ? QColor(146, 74, 0) : QColor(243, 190, 114);
            break;
        default:
            break;
        }
        painter->save();
        painter->setClipRect(option.rect);
        const auto *style = option.widget ? option.widget->style() : QApplication::style();
        style->drawPrimitive(QStyle::PE_PanelItemViewItem, &option, painter, option.widget);
        painter->setRenderHint(QPainter::Antialiasing);
        const int h = option.fontMetrics.height() + 8;
        const auto text = option.fontMetrics.elidedText(index.data().toString(), Qt::ElideRight,
            std::max(0, option.rect.width() - 28));
        const int width = std::max(0, option.rect.width() - 6);
        const QRect area(option.rect.left() + 5, option.rect.center().y() - h / 2, width, h);
        const auto logical = [&](const QRect &r) { return QStyle::visualRect(option.direction, option.rect, r); };
        painter->setPen(Qt::NoPen);
        painter->setBrush(ink);
        painter->drawEllipse(logical(QRect(area.left() + 3, area.center().y() - 2, 6, 6)));
        painter->setPen(ink);
        painter->drawText(logical(area.adjusted(15, 0, -4, 0)), Qt::AlignLeading | Qt::AlignVCenter, text);
        painter->restore();
        return;
    }
    switch (index.column())
    {
    case TransferListModel::TR_PROGRESS:
        {
            using namespace BitTorrent;

            const auto isEnableState = [](const TorrentState state) -> bool
            {
                switch (state)
                {
                case TorrentState::Error:
                case TorrentState::StoppedDownloading:
                case TorrentState::Unknown:
                    return false;
                default:
                    return true;
                }
            };

            const int progress = static_cast<int>(index.data(TransferListModel::UnderlyingDataRole).toReal());

            const QModelIndex statusIndex = index.siblingAtColumn(TransferListModel::TR_STATUS);
            const auto torrentState = statusIndex.data(TransferListModel::UnderlyingDataRole).value<TorrentState>();

            QStyleOptionViewItem customOption {option};
            customOption.state.setFlag(QStyle::State_Enabled, isEnableState(torrentState));

            const QColor color = Preferences::instance()->getProgressBarFollowsTextColor() ? index.data(Qt::ForegroundRole).value<QColor>() : QColor();

            if (Prism::enabled())
            {
                const qreal exact = index.data(TransferListModel::UnderlyingDataRole).toReal();
                Prism::drawProgress(painter, customOption, index.data().toString(),
                    m_progress ? m_progress(index, exact) : exact, color);
                break;
            }
            m_progressBarPainter.paint(painter, customOption, index.data().toString(), progress, color);
        }
        break;
    default:
        QStyledItemDelegate::paint(painter, option, index);
        break;
    }
}
