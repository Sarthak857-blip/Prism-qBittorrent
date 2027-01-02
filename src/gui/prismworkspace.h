// SPDX-License-Identifier: GPL-2.0-or-later
// Private Qt widgets for the Orbit transfer workspace.
#pragma once

#include <algorithm>
#include <cmath>
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QHeaderView>
#include <QHelpEvent>
#include <QDir>
#include <QMouseEvent>
#include <utility>
#include <QToolTip>
#include <QResizeEvent>
#include "base/preferences.h"
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QPixmapCache>
#include <QRandomGenerator>
#include <QShortcut>
#include <QSortFilterProxyModel>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QTreeView>
#include "base/bittorrent/session.h"
#include "base/bittorrent/sessionstatus.h"
#include "base/torrentfilter.h"
#include "base/utils/misc.h"
#include "properties/proptabbar.h"
#include "transferlistfilters/statusfilterwidget.h"
#include "transferlistwidget.h"

namespace Prism::Studio
{
    using namespace Qt::Literals::StringLiterals;
    using Model = TransferListModel;
    const QColor white(246, 248, 255);
    const QColor soft(169, 184, 218);
    const QColor blue(137, 177, 255);
    const QColor mint(104, 227, 196);

    inline QFont type(int px, QFont::Weight weight = QFont::Normal)
    {
        QFont f = QApplication::font();
        f.setFamilies({u"Inter"_s, u"Segoe UI"_s, u"Arial"_s});
        f.setPixelSize(px);
        f.setWeight(weight);
        return f;
    }

    inline void text(QPainter &p, QRectF area, const QString &s, int px,
            QColor color = white, QFont::Weight weight = QFont::Normal, Qt::Alignment align = Qt::AlignLeft)
    {
        if (area.width() < 2) return;
        p.setFont(type(px, weight));
        p.setPen(color);
        p.drawText(area, align | Qt::AlignVCenter | Qt::TextSingleLine,
                p.fontMetrics().elidedText(s, Qt::ElideRight, int(area.width())));
    }

    inline void panel(QPainter &p, QRectF box, qreal r, QBrush fill, QColor edge = Qt::transparent)
    {
        p.setPen(edge.alpha() ? QPen(edge, 1) : QPen(Qt::NoPen));
        p.setBrush(fill);
        p.drawRoundedRect(box, r, r);
    }

    inline void glow(QPainter &p, QPointF pt, qreal rx, qreal ry, QColor light)
    {
        p.save();
        p.translate(pt);
        p.scale(rx, ry);
        QRadialGradient grad(0, 0, 1);
        grad.setColorAt(0, light);
        light.setAlpha(0);
        grad.setColorAt(1, light);
        p.setPen(Qt::NoPen);
        p.setBrush(grad);
        p.drawEllipse(QPointF(), 1, 1);
        p.restore();
    }

    inline void symbol(QPainter &p, const QString &name, QPointF center, int d, QColor c = white)
    {
        p.save();
        p.translate(center);
        if (name == u"more")
        {
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            for (int i : {-1, 0, 1}) p.drawEllipse(QPointF(i * 5, 0), 1.6, 1.6);
        }
        else if (name == u"plus" || name == u"menu" || name == u"table" || name == u"sort" || name == u"reverse")
        {
            p.setPen(QPen(c, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            if (name == u"plus")
            {
                p.drawLine(-6, 0, 6, 0);
                p.drawLine(0, -6, 0, 6);
            }
            else if (name == u"table")
            {
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(QRectF(-8, -7, 16, 14), 3, 3);
                p.drawLine(-7, -2, 7, -2);
                p.drawLine(-2, -2, -2, 6);
            }
            else if (name == u"sort" || name == u"reverse")
            {
                if (name == u"reverse") p.scale(1, -1);
                p.drawLine(-4, -7, -4, 7);
                p.drawLine(-8, 3, -4, 7);
                p.drawLine(-4, 7, 0, 3);
                for (int i = 0; i < 3; ++i) p.drawLine(1, -6 + 4 * i, 9 - 3 * i, -6 + 4 * i);
            }
            else for (int i : {-5, 0, 5}) p.drawLine(-7, i, 7, i);
        }
        else
        {
            const int scale = qCeil(p.device()->devicePixelRatioF());
            const QString key = u"prismOrbit/"_s + name + u"/%1/%2"_s.arg(d * scale).arg(c.rgba());
            QPixmap pix;
            if (!QPixmapCache::find(key, &pix))
            {
                const int n = d * scale;
                pix = QPixmap(n, n);
                pix.fill(Qt::transparent);
                QPainter tint(&pix);
                QIcon(u":/prism/Orbit/icons/"_s + name + u".svg"_s).paint(&tint, pix.rect());
                tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
                tint.fillRect(pix.rect(), c);
                tint.end();
                QPixmapCache::insert(key, pix);
            }
            p.drawPixmap(QRectF(-d * .5, -d * .5, d, d), pix, pix.rect());
        }
        p.restore();
    }

    inline void lens(QPainter &p, QRectF box)
    {
        QRadialGradient sphere(box.center(), box.width() * .74, box.center() - QPointF(4, 5));
        sphere.setColorAt(0, QColor(82, 115, 255));
        sphere.setColorAt(.5, QColor(27, 58, 204));
        sphere.setColorAt(.8, QColor(105, 180, 255));
        sphere.setColorAt(1, white);
        panel(p, box, box.width()/2, sphere, QColor(175, 207, 255, 155));
        p.save();
        QPainterPath cut;
        cut.addEllipse(box);
        p.setClipPath(cut, Qt::IntersectClip);
        glow(p, box.topLeft() + QPointF(box.width()*.29, 1), box.width()*.6, box.height()*.48, QColor(238, 248, 255, 230));
        glow(p, box.bottomRight() - QPointF(box.width()*.32, 1), box.width()*.6, box.height()*.35, QColor(128, 196, 255, 213));
        p.restore();
    }

    class Button final : public QAbstractButton
    {
    public:
        enum Kind { Nav, Round, Pill, Primary, Inline };
        Button(QWidget *parent, Kind style, const QString &glyph, const QString &title, const QString &hint = {})
            : QAbstractButton(parent), kind(style), iconName(glyph)
        {
            setText(title);
            setAccessibleName(hint.isEmpty() ? title : hint);
            setToolTip(accessibleName());
            setCursor(Qt::PointingHandCursor);
            setFocusPolicy(Qt::StrongFocus);
            setAttribute(Qt::WA_Hover);
        }

        Kind kind;
        QString iconName;
        bool active = false;
        bool arrow = false;

    private:
        void paintEvent(QPaintEvent *) override
        {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);
            if (!isEnabled()) p.setOpacity(.42);
            const bool over = underMouse() || isDown();
            const QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
            const qreal y = r.center().y();
            const auto outline = hasFocus() ? blue : QColor(185, 206, 255, over ? 105 : 20);
            if (kind == Nav)
            {
                const int size = std::min(43, height()-7);
                const QPointF mid(width() < 80 ? width()/2.0 : 26., y);
                QRectF box(0, 0, size, size);
                box.moveCenter(mid);
                if (active)
                    lens(p, box);
                else
                    panel(p, box, size/2., over ? QColor(41, 57, 102) : QColor(11, 17, 38, 205), outline);
                if (active && hasFocus()) panel(p, box.adjusted(-2,-2,2,2), size/2.+2, Qt::transparent, blue);
                symbol(p, iconName, mid, 19, active ? white : QColor(221, 229, 249));
                if (width() > 80)
                    Studio::text(p, QRectF(61, 0, width()-62, height()), text(), 14, active || over ? white : QColor(194, 204, 228), active ? QFont::DemiBold : QFont::Medium);
                return;
            }
            if (kind == Primary)
            {
                QLinearGradient fill(r.topLeft(), r.bottomRight());
                fill.setColorAt(0, QColor(30, 61, 151));
                fill.setColorAt(.34, QColor(15, 27, 76));
                fill.setColorAt(1, QColor(7, 14, 37));
                panel(p, r, y, fill, over || hasFocus() ? QColor(166, 204, 255) : QColor(86, 127, 255));
            }
            else if (kind != Inline || over || hasFocus())
                panel(p, r, y, over ? QColor(46, 63, 114) : QColor(10, 16, 38, 221), outline);
            if (text().isEmpty()) symbol(p, iconName, r.center(), 18);
            else
            {
                const int start = iconName.isEmpty() ? 15 : 39;
                if (!iconName.isEmpty()) symbol(p, iconName, QPointF(22, y), 16, kind == Primary ? white : soft);
                Studio::text(p, QRectF(start, 0, width()-start-(arrow ? 28 : 8), height()), text(), 13, white, QFont::Medium);
                if (arrow)
                {
                    p.setPen(QPen(soft, 1.6, Qt::SolidLine, Qt::RoundCap));
                    p.drawLine(width()-21, int(y)-2, width()-17, int(y)+2);
                    p.drawLine(width()-17, int(y)+2, width()-13, int(y)-2);
                }
            }
        }
    };

    inline QString display(const QModelIndex &index, int column)
    {
        return index.siblingAtColumn(column).data().toString();
    }

    inline QVariant value(const QModelIndex &index, int column)
    {
        return index.siblingAtColumn(column).data(Model::UnderlyingDataRole);
    }

    inline qreal fraction(const QModelIndex &index)
    {
        return std::clamp(value(index, Model::TR_PROGRESS).toDouble()/100., 0., 1.);
    }

    inline bool stopped(const QModelIndex &index)
    {
        using S = BitTorrent::TorrentState;
        const auto state = value(index, Model::TR_STATUS).value<S>();
        return state == S::StoppedDownloading || state == S::StoppedUploading;
    }

    inline void document(QPainter &p, QRectF r, const QString &name)
    {
        QLinearGradient g(r.topLeft(), r.bottomRight());
        g.setColorAt(0, QColor(68, 130, 255));
        g.setColorAt(.51, QColor(28, 74, 250));
        g.setColorAt(1, QColor(24, 42, 180));
        panel(p, r, 13, g, QColor(152, 193, 255, 130));
        p.save();
        p.translate(r.center());
        p.scale(r.width()/58., r.width()/58.);
        const QString suffix = name.section(u'.', -1).toUpper();
        QPainterPath doc;
        doc.moveTo(-10, -16);
        doc.lineTo(4, -16);
        doc.lineTo(13, -7);
        doc.lineTo(13, 13);
        doc.quadTo(13, 16, 10, 16);
        doc.lineTo(-10, 16);
        doc.quadTo(-13, 16, -13, 13);
        doc.lineTo(-13, -13);
        doc.quadTo(-13, -16, -10, -16);
        p.fillPath(doc, white);
        QPainterPath fold;
        fold.moveTo(4, -16);
        fold.lineTo(4, -7);
        fold.lineTo(13, -7);
        p.fillPath(fold, QColor(159, 194, 255));
        if (suffix.size() <= 4 && !suffix.isEmpty())
            text(p, QRectF(-13, -3, 26, 15), suffix, 9, QColor(28, 64, 180), QFont::Bold, Qt::AlignCenter);
        else
        {
            p.setPen(QPen(QColor(51, 98, 235), 2));
            p.drawLine(-7, 2, 7, 2);
            p.drawLine(-7, 7, 3, 7);
        }
        p.restore();
    }

    inline void meter(QPainter &p, QRectF box, qreal progress, QColor color, bool large)
    {
        panel(p, box, box.height()/2, QColor(144, 168, 238, 54));
        if (progress <= 0) return;
        auto filled = box;
        filled.setWidth(box.width() * progress);
        p.save();
        QPainterPath clip;
        clip.addRoundedRect(box, box.height()/2, box.height()/2);
        p.setClipPath(clip, Qt::IntersectClip);
        QLinearGradient g(box.topLeft(), box.topRight());
        g.setColorAt(0, color);
        g.setColorAt(1, color.lighter(136));
        p.fillRect(filled, g);
        if (large)
        {
            p.setClipRect(filled, Qt::IntersectClip);
            p.setPen(QPen(QColor(245, 250, 255, 86), 3));
            for (int x = -20; x < filled.width(); x += 8)
                p.drawLine(filled.bottomLeft()+QPointF(x,0), filled.topLeft()+QPointF(x+12,0));
        }
        p.restore();
    }

    class Card final : public QStyledItemDelegate
    {
    public:
        explicit Card(QTreeView *v) : QStyledItemDelegate(v), list(v) {}
        bool featured(const QModelIndex &i) const
        {
            return i.row() == list->currentIndex().row() && list->selectionModel()->isSelected(i);
        }
        QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &i) const override
        {
            const int available = list->viewport()->height();
            if (available < 410 || list->property("dense").toBool())
                return {160, featured(i) ? 146 : 88};
            const int rows = std::max(2, (available-82)/126 - 1);
            const int normal = std::min(148,(available-82)/(rows+1));
            const int selected = std::clamp(available-normal*rows,180,236);
            return {160, featured(i) ? selected : normal};
        }
        void paint(QPainter *qp, const QStyleOptionViewItem &opt, const QModelIndex &i) const override
        {
            QPainter &p = *qp;
            p.save();
            p.translate(opt.rect.topLeft());
            p.setRenderHint(QPainter::Antialiasing);
            const int w = opt.rect.width(), h = opt.rect.height();
            const bool active = featured(i), compact = h < (active ? 160 : 100);
            const bool over = opt.state.testFlag(QStyle::State_MouseOver);
            const int left = w < 480 ? 16 : 24;
            const QRectF r(0,0,w,h);
            p.setClipRect(r,Qt::IntersectClip);
            if (active)
            {
                QLinearGradient bg(r.topLeft(), r.bottomRight());
                bg.setColorAt(0, QColor(16, 33, 102));
                bg.setColorAt(.52, QColor(14, 26, 84));
                bg.setColorAt(1, QColor(16, 27, 73));
                p.fillRect(r, bg);
                glow(p, QPointF(w*.22,h+2), w*.65, 36, QColor(28, 77, 255, 222));
                glow(p, QPointF(w*.12,h+1), w*.28, 12, QColor(140, 186, 255, 213));
                glow(p, QPointF(0,h), 26, 76, QColor(97, 155, 255, 185));
                glow(p, QPointF(w*.8,h+4), w*.34, 19, QColor(40, 88, 255, 145));
            }
            else if (opt.state.testFlag(QStyle::State_Selected)) p.fillRect(r, QColor(54, 92, 187, 109));
            else if (over) p.fillRect(r, QColor(91, 127, 207, 27));
            p.setPen(QColor(196, 211, 255, 26));
            p.drawLine(0,h-1,w,h-1);
            const auto progress = fraction(i);
            const auto state = value(i, Model::TR_STATUS).value<BitTorrent::TorrentState>();
            const bool error = state == BitTorrent::TorrentState::MissingFiles || state == BitTorrent::TorrentState::Error;
            const QColor tone = error ? QColor(255, 141, 151) : (progress >= 1 ? mint : (stopped(i) ? QColor(181, 194, 223) : blue));
            const int top = compact ? 16 : 25;
            p.setPen(Qt::NoPen);
            p.setBrush(tone);
            p.drawEllipse(QPointF(left+4,top), 3.5, 3.5);
            text(p, QRectF(left+16,top-11,w-180,22), display(i,Model::TR_STATUS), 12, tone, QFont::Medium);
            // Action hit targets occupy the same columns as the painted controls.
            for (int k=0; k<3; ++k)
            {
                const QPointF mid(w-33-40*k, top+2);
                if (active || over || !k)
                {
                    panel(p, QRectF(mid.x()-16,mid.y()-16,32,32),16,QColor(7,13,34,145));
                    symbol(p, k==0 ? u"more"_s : k==1 ? u"directory"_s : stopped(i) ? u"torrent-start"_s : u"torrent-stop"_s, mid, 16);
                }
            }
            const auto name = display(i,Model::TR_NAME);
            int x = left;
            if (active)
            {
                const int d = compact ? 46 : (h>194 ? 62 : 56);
                document(p, QRectF(x,top+(h>194?29:20),d,d), name);
                x += d + 15;
            }
            const int titleY = top+(active ? (h>194 ? 33 : 21) : (h>124 ? 17 : 12));
            text(p,QRectF(x,titleY,w-x-left,26),name,active ? 19 : 16,white,QFont::DemiBold);
            const auto total = value(i,Model::TR_SIZE).toLongLong();
            const auto have = std::max<qint64>(0, total - value(i,Model::TR_AMOUNT_LEFT).toLongLong());
            const QString size = Utils::Misc::friendlyUnit(total);
            const QString amount = progress>=1 ? size : tr("%1 of %2").arg(Utils::Misc::friendlyUnit(have),size);
            const int by = h - (active ? (compact ? 27 : 40) : (compact ? 17 : 28));
            if (active)
            {
                QString detail = amount;
                if (w>550 && progress>0 && progress<1)
                    detail += tr("    ·    %1 remaining").arg(Utils::Misc::friendlyUnit(total-have));
                text(p,QRectF(x,titleY+28,w-x-left,21),detail,13,QColor(192,207,247));
                if (h>=211 && w>545)
                {
                    const auto category=display(i,Model::TR_CATEGORY);
                    const QString label=category.isEmpty()?tr("Ratio  %1").arg(display(i,Model::TR_RATIO)):category;
                    symbol(p,category.isEmpty()?u"ratio"_s:u"directory"_s,QPointF(left+9,132),15,soft);
                    text(p,QRectF(left+24,121,w*.5,22),label,13,soft);
                }
                if (w >= 485)
                {
                    symbol(p,u"peers"_s,QPointF(left+9,by),16,soft);
                    text(p,QRectF(left+24,by-11,128,22),tr("%1 peers").arg(value(i,Model::TR_PEERS).toInt()),13,soft);
                }
            }
            else
            {
                if (h>=133)
                {
                    const auto label = display(i,Model::TR_CATEGORY);
                    const auto info = label.isEmpty() ? tr("Added %1").arg(display(i,Model::TR_ADD_DATE)) : label;
                    text(p,QRectF(left,titleY+26,w-left*2,20),info,12,QColor(142,159,197));
                }
                text(p,QRectF(left,by-11,w*.49-left,22),amount,13,soft);
            }
            const int line = active ? 18 : 5;
            const int bw = int(w * (active ? .34 : .216));
            const int end = w-left-63;
            const auto rate = value(i, Model::TR_DLSPEED).toLongLong();
            const auto up = value(i, Model::TR_UPSPEED).toLongLong();
            if ((active || rate || up) && w > 580)
            {
                const int rx = end-bw-119;
                symbol(p,rate || !up ? u"download"_s : u"upload"_s,QPointF(rx,by),15,soft);
                text(p,QRectF(rx+14,by-10,100,20),Utils::Misc::friendlyUnit(rate ? rate : up,true),12,soft);
            }
            meter(p,QRectF(end-bw,by-line*.5,bw,line),progress,progress>=1 ? QColor(76,195,177) : QColor(70,118,255),active);
            text(p,QRectF(end+4,by-11,59,22),display(i,Model::TR_PROGRESS),13,active?white:soft,QFont::DemiBold,Qt::AlignRight);
            p.restore();
        }
    private:
        QTreeView *list;
    };

    class Transfers final : public QTreeView
    {
    public:
        Transfers(TransferListWidget *source, QWidget *parent) : QTreeView(parent), table(source)
        {
            setObjectName(u"studioTransfers"_s);
            setAccessibleName(tr("Transfer cards"));
            setModel(table->model());
            setHeaderHidden(true);
            setRootIsDecorated(false);
            setItemsExpandable(false);
            setIndentation(0);
            setAllColumnsShowFocus(true);
            setUniformRowHeights(false);
            setSelectionMode(ExtendedSelection);
            setSelectionBehavior(SelectRows);
            setEditTriggers(NoEditTriggers);
            setSelectionModel(table->selectionModel());
            setMouseTracking(true);
            setVerticalScrollMode(ScrollPerPixel);
            setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            setFrameShape(QFrame::NoFrame);
            setStyleSheet(u"QTreeView#studioTransfers QScrollBar:vertical{width:5px;margin:14px 0;background:transparent} QTreeView#studioTransfers QScrollBar::handle:vertical{background:rgba(141,165,225,92);border-radius:2px} QTreeView#studioTransfers { background: transparent; outline: none; border:none; padding:0; } QTreeView#studioTransfers::item{background:transparent; padding:0;}"_s);
            viewport()->setAutoFillBackground(false);
            for (int c=0; c<model()->columnCount(); ++c) setColumnHidden(c,c!=Model::TR_NAME);
            header()->setStretchLastSection(true);
            setItemDelegate(new Card(this));
            auto refresh = [this]
            {
                if (pending) return;
                pending = true;
                QTimer::singleShot(0,this,[this]
                {
                    pending = false;
                    doItemsLayout();
                    if (currentIndex().isValid()) scrollTo(currentIndex().siblingAtColumn(Model::TR_NAME));
                });
            };
            connect(selectionModel(), &QItemSelectionModel::currentChanged, this, refresh);
            connect(selectionModel(), &QItemSelectionModel::selectionChanged, this, refresh);
        }
        void choose(int row)
        {
            const auto i = model()->index(row, Model::TR_NAME);
            if (i.isValid())
                selectionModel()->setCurrentIndex(i,QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        }
    protected:
        void resizeEvent(QResizeEvent *e) override
        {
            QTreeView::resizeEvent(e);
            if (e->size().height()!=e->oldSize().height()) scheduleDelayedItemsLayout();
            QPainterPath path;
            path.addRoundedRect(QRectF(rect()), 19, 19);
            setMask(QRegion(path.toFillPolygon().toPolygon()));
        }
        void contextMenuEvent(QContextMenuEvent *e) override
        {
            const auto i = indexAt(e->pos());
            if (e->reason() == QContextMenuEvent::Mouse && !i.isValid()) return;
            if (i.isValid() && !selectionModel()->isSelected(i)) choose(i.row());
            QMetaObject::invokeMethod(table,"displayListMenu");
        }
        void mouseMoveEvent(QMouseEvent *e) override
        {
            const auto i = indexAt(e->pos());
            const int action = hit(i,e->pos());
            viewport()->setCursor(action<0 ? Qt::ArrowCursor : Qt::PointingHandCursor);
            QTreeView::mouseMoveEvent(e);
        }
        bool viewportEvent(QEvent *event) override
        {
            if (event->type() == QEvent::ToolTip)
            {
                auto *e = static_cast<QHelpEvent *>(event);
                const auto i = indexAt(e->pos());
                if (!i.isValid()) return false;
                const int action = hit(i,e->pos());
                QToolTip::showText(e->globalPos(),action==0 ? tr("Transfer actions") : action==1 ? tr("Open destination folder")
                    : action==2 ? (stopped(i) ? tr("Start") : tr("Stop")) : display(i,Model::TR_NAME),viewport());
                return true;
            }
            return QTreeView::viewportEvent(event);
        }
        void mousePressEvent(QMouseEvent *e) override
        {
            const auto i = indexAt(e->pos());
            if (e->button() == Qt::LeftButton && hit(i,e->pos()) >= 0)
            {
                pressed = i;
                actionAtPress = hit(i,e->pos());
                return;
            }
            QTreeView::mousePressEvent(e);
        }
        void mouseReleaseEvent(QMouseEvent *e) override
        {
            if (actionAtPress >= 0)
            {
                const int k = std::exchange(actionAtPress, -1);
                const auto i = indexAt(e->pos());
                if (e->button()!=Qt::LeftButton || !i.isValid() || i!=pressed || hit(i,e->pos())!=k) return;
                choose(i.row());
                if (k==0) QMetaObject::invokeMethod(table,"displayListMenu");
                else if (k==1) table->openSelectedTorrentsFolder();
                else if (stopped(i)) table->startSelectedTorrents();
                else table->stopSelectedTorrents();
                return;
            }
            QTreeView::mouseReleaseEvent(e);
        }
        void keyPressEvent(QKeyEvent *e) override
        {
            if (e->key()==Qt::Key_Delete && !e->modifiers()) table->softDeleteSelectedTorrents();
            else if (e->key()==Qt::Key_Return && currentIndex().isValid()) emit doubleClicked(currentIndex());
            else QTreeView::keyPressEvent(e);
        }
    private:
        int hit(const QModelIndex &i, QPoint pt) const
        {
            if (!i.isValid()) return -1;
            const QRect row = visualRect(i);
            const int y = row.top() + ((viewport()->height()<410 || property("dense").toBool()) ? 18 : 27);
            for (int k=0; k<3; ++k)
                if (std::abs(pt.x()-(row.width()-33-k*40))<=16 && std::abs(pt.y()-y)<=16) return k;
            return -1;
        }
        TransferListWidget *table;
        bool pending = false;
        int actionAtPress = -1;
        QPersistentModelIndex pressed;
    };

    // Cache the sky and silhouettes once per size and device pixel ratio.
    inline void landscape(QPainter &p, const QRect &r)
    {
        const int w = r.width(), h = r.height();
        QLinearGradient sky(0,0,0,h);
        sky.setColorAt(0,QColor(17,29,63));
        sky.setColorAt(.56,QColor(45,75,144));
        sky.setColorAt(.86,QColor(108,140,192));
        sky.setColorAt(1,QColor(235,166,123));
        p.fillRect(r,sky);
        glow(p,QPointF(w*.91,h*.63),w*.32,h*.58,QColor(64,114,244,147));
        glow(p,QPointF(w*.11,h*.98),w*.67,h*.22,QColor(255,216,160,202));
        QRandomGenerator seed(457U);
        p.setPen(Qt::NoPen);
        for (int i=0; i<2300; ++i)
        {
            const double d = seed.generateDouble();
            const double radius = .2+std::pow(d, 8.)*1.2;
            const QPointF s(seed.generateDouble()*w,seed.generateDouble()*h*.88);
            p.setBrush(QColor(201,224,255,seed.bounded(30,178)));
            p.drawEllipse(s,radius,radius);
        }
        for (int layer=0; layer<3; ++layer)
        {
            QPainterPath ridge;
            ridge.moveTo(0,h);
            qreal jitter = 0;
            for (int x=0; x<=w+2; x+=2)
            {
                jitter = jitter*.86 + seed.generateDouble()*2.6-1.3;
                const qreal y = h*(.961 + .018*layer + .018*std::sin(11.*x/w+layer*6.9) + .006*std::cos(x*.024 + layer*1.8)) + jitter;
                ridge.lineTo(x,y);
            }
            ridge.lineTo(w,h);
            p.fillPath(ridge, QColor(32-9*layer,40-12*layer,70-17*layer));
        }
    }

    inline void folder(QPainter &p, QPointF center, qreal scale)
    {
        p.save();
        p.translate(center);
        p.scale(scale,scale);
        glow(p,QPointF(0,-4),139,79,QColor(42,91,252,99));
        glow(p,QPointF(0,42),97,20,QColor(4,8,27,220));
        QPainterPath back;
        back.moveTo(-68,30);
        back.lineTo(-68,-33);
        back.quadTo(-68,-45,-56,-45);
        back.lineTo(-26,-45);
        back.cubicTo(-15,-45,-18,-34,-6,-34);
        back.lineTo(53,-34);
        back.quadTo(65,-34,65,-23);
        back.lineTo(65,30);
        back.closeSubpath();
        p.setPen(QPen(QColor(153,195,255,200),1));
        p.setBrush(QColor(43,84,206));
        p.drawPath(back);
        p.save();
        p.rotate(-8);
        panel(p,QRectF(-49,-29,99,57),7,QColor(128,170,255),QColor(218,237,255));
        p.restore();
        p.save();
        p.rotate(6);
        panel(p,QRectF(-46,-26,98,57),6,QColor(214,231,255),white);
        p.restore();
        QLinearGradient pane(0,-14,0,44);
        pane.setColorAt(0,QColor(117,169,255,214));
        pane.setColorAt(.32,QColor(56,112,252,235));
        pane.setColorAt(1,QColor(21,46,168));
        QPainterPath front;
        front.moveTo(-70,-3);
        front.quadTo(-72,-15,-59,-15);
        front.lineTo(59,-15);
        front.quadTo(72,-15,70,-3);
        front.lineTo(64,32);
        front.quadTo(62,43,50,43);
        front.lineTo(-50,43);
        front.quadTo(-62,43,-64,32);
        front.closeSubpath();
        p.setBrush(pane);
        p.setPen(QPen(QColor(195,222,255,190),1.2));
        p.drawPath(front);
        glow(p,QPointF(-28,-15),55,4,QColor(224,245,255,215));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(194,221,255,235));
        p.drawRoundedRect(QRectF(-13,9,26,4),2,2);
        p.restore();
    }

    class Workspace final : public QWidget
    {
    public:
        Workspace(QWidget *parent, TransferListWidget *table, QLineEdit *filter, QComboBox *column,
                QAction *mode, QAction *addFile, QAction *addUrl, QAction *options, QMenu *menu,
                PropTabBar *properties)
            : QWidget(parent), m_table(table), m_mode(mode)
        {
            setObjectName(u"prismWorkspace"_s);
            setAccessibleName(tr("Prism dashboard"));
            setAttribute(Qt::WA_OpaquePaintEvent);
            setMouseTracking(true);
            m_list = new Transfers(table,this);
            connect(m_list,&QTreeView::doubleClicked,this,[this,properties](const QModelIndex &)
            {
                m_mode->setChecked(false);
                if (properties->currentIndex()!=PropTabBar::MainTab) properties->setCurrentIndex(PropTabBar::MainTab);
            });
            auto make = [this](Button::Kind kind,QString icon,QString label,QString hint=QString())
            {
                return new Button(this,kind,icon,label,hint);
            };
            using F = TorrentFilter;
            const QList<int> states {F::All,F::Downloading,F::Seeding,F::Completed,F::Stopped,F::Errored};
            const QStringList icons {u"filter-all"_s,u"download"_s,u"upload"_s,u"checked-completed"_s,u"stopped"_s,u"error"_s};
            const QStringList names {tr("All transfers"),tr("Downloading"),tr("Seeding"),tr("Completed"),tr("Stopped"),tr("Errors")};
            for (int i=0; i<states.size(); ++i)
            {
                auto *b = make(Button::Nav,icons[i],names[i]);
                b->setObjectName(u"studioStatus%1"_s.arg(states[i]));
                m_nav.append(b);
                connect(b,&Button::clicked,this,[this,b,state=states[i]]
                {
                    if (auto *list = window()->findChild<StatusFilterWidget *>())
                        list->setCurrentRow(state);
                    m_table->applyStatusFilter(state);
                    highlight(b);
                    if (m_list->model()->rowCount()>0 && !m_list->currentIndex().isValid()) m_list->choose(0);
                });
            }
            const auto sync = [this,states](int row)
            {
                const int n = states.indexOf(row);
                highlight(n<0 ? nullptr : m_nav[n]);
            };
            if (auto *list = parent->window()->findChild<StatusFilterWidget *>())
            {
                connect(list,&QListWidget::currentRowChanged,this,sync);
                sync(list->currentRow());
            }
            else sync(Preferences::instance()->getTransSelFilter());
            m_tableButton = make(Button::Nav,u"table"_s,tr("Table view"),tr("Table view (F6)"));
            m_tableButton->setObjectName(u"studioTable"_s);
            connect(m_tableButton,&Button::clicked,mode,&QAction::trigger);
            m_settings = make(Button::Nav,u"configure"_s,tr("Settings"));
            connect(m_settings,&Button::clicked,options,&QAction::trigger);
            m_menu = make(Button::Round,u"menu"_s,{},tr("Main menu"));
            connect(m_menu,&Button::clicked,this,[this,menu]{popup(menu,m_menu);});
            m_magnet = make(Button::Round,u"insert-link"_s,{},tr("Add a magnet link or URL"));
            connect(m_magnet,&Button::clicked,addUrl,&QAction::trigger);
            m_add = make(Button::Primary,u"plus"_s,tr("Add torrent"));
            connect(m_add,&Button::clicked,addFile,&QAction::trigger);
            m_search = new QLineEdit(this);
            m_search->setObjectName(u"studioSearch"_s);
            m_search->setAccessibleName(tr("Filter transfers"));
            m_search->setClearButtonEnabled(true);
            m_search->setStyleSheet(u"QLineEdit { background:rgba(10,17,39,215); color:#eff4ff; padding:0 9px 0 13px; border:1px solid #26355a; border-radius:19px; font-size:13px; } QLineEdit:focus { border-color:#668ef8; }"_s);
            m_search->addAction(QIcon(u":/prism/Orbit/icons/edit-find.svg"_s),QLineEdit::LeadingPosition);
            auto placeholder = [this,column]{m_search->setPlaceholderText(tr("Filter by %1").arg(column->currentText().toLower()));};
            connect(column,&QComboBox::currentTextChanged,this,placeholder);
            placeholder();
            m_search->setText(filter->text());
            connect(m_search,&QLineEdit::textChanged,filter,&QLineEdit::setText);
            auto *clear = new QShortcut(Qt::Key_Escape,m_search);
            clear->setContext(Qt::WidgetShortcut);
            connect(clear,&QShortcut::activated,m_search,&QLineEdit::clear);
            connect(filter,&QLineEdit::textChanged,m_search,&QLineEdit::setText);
            auto *find = new QShortcut(QKeySequence::Find,this);
            find->setContext(Qt::WidgetWithChildrenShortcut);
            connect(find,&QShortcut::activated,this,[this]{m_search->setFocus();m_search->selectAll();});
            m_density = make(Button::Pill,u"prism-queue"_s,tr("Compact"),tr("Toggle compact transfer cards"));
            m_density->setObjectName(u"studioDensity"_s);
            const auto densityKey = u"Appearance/PrismDenseCards"_s;
            auto density = [this](bool dense)
            {
                m_density->setText(dense ? tr("Spacious") : tr("Compact"));
                m_list->setProperty("dense",dense);
                m_list->doItemsLayout();
                if (m_list->currentIndex().isValid()) m_list->scrollTo(m_list->currentIndex().siblingAtColumn(Model::TR_NAME));
            };
            density(SettingsStorage::instance()->loadValue<bool>(densityKey,false));
            connect(m_density,&Button::clicked,this,[this,density,densityKey]
            {
                const bool dense=!m_list->property("dense").toBool();
                SettingsStorage::instance()->storeValue(densityKey,dense);
                density(dense);
            });
            m_sort = make(Button::Pill,{},tr("Sort by"));
            m_sort->arrow = true;
            m_reverse = make(Button::Round,u"sort"_s,{},tr("Reverse sort order"));
            auto *head = table->header();
            const auto sortName = [this,head]
            {
                const int col = head->sortIndicatorSection();
                const auto title = m_table->model()->headerData(col,Qt::Horizontal).toString();
                m_sort->setText(col==Model::TR_QUEUE_POSITION ? tr("Queue order") : title.isEmpty()? tr("Sort by") : title);
                m_reverse->iconName = head->sortIndicatorOrder()==Qt::DescendingOrder ? u"sort"_s : u"reverse"_s;
                m_reverse->update();
                update();
            };
            connect(head,&QHeaderView::sortIndicatorChanged,this,sortName);
            sortName();
            auto *sortMenu = new QMenu(this);
            for (int col : {Model::TR_NAME,Model::TR_PROGRESS,Model::TR_SIZE,Model::TR_ADD_DATE,Model::TR_DLSPEED,Model::TR_QUEUE_POSITION})
            {
                const QString label = col==Model::TR_QUEUE_POSITION ? tr("Queue order") : table->model()->headerData(col,Qt::Horizontal).toString();
                sortMenu->addAction(label,this,[table,col]{table->sortByColumn(col,col==Model::TR_NAME ? Qt::AscendingOrder : Qt::DescendingOrder);});
            }
            connect(m_sort,&Button::clicked,this,[this,sortMenu]{popup(sortMenu,m_sort);});
            connect(m_reverse,&Button::clicked,this,[head,table]
            {
                table->sortByColumn(head->sortIndicatorSection(),head->sortIndicatorOrder()==Qt::DescendingOrder ? Qt::AscendingOrder : Qt::DescendingOrder);
            });
            m_open = make(Button::Pill,u"directory"_s,tr("Open folder"));
            connect(m_open,&Button::clicked,this,[this]{if (auto *t=current()) m_table->openDestinationFolder(t);});
            m_files = make(Button::Round,u"more"_s,{},tr("See all files in the Content tab"));
            connect(m_files,&Button::clicked,this,[this,properties]
            {
                m_mode->setChecked(false);
                if (properties->currentIndex()!=PropTabBar::FilesTab) properties->setCurrentIndex(PropTabBar::FilesTab);
            });
            m_speed = make(Button::Round,u"chart-line"_s,{},tr("Inspect speed history"));
            connect(m_speed,&Button::clicked,this,[this,properties]
            {
                m_mode->setChecked(false);
                if (properties->currentIndex()!=PropTabBar::SpeedTab) properties->setCurrentIndex(PropTabBar::SpeedTab);
            });
            const auto changed = [this]
            {
                const bool present = m_list->currentIndex().isValid() && m_list->selectionModel()->isSelected(m_list->currentIndex());
                m_open->setEnabled(present);
                m_files->setEnabled(present);
                update();
            };
            connect(m_list->selectionModel(),&QItemSelectionModel::currentChanged,this,changed);
            connect(m_list->selectionModel(),&QItemSelectionModel::selectionChanged,this,changed);
            connect(m_list->model(),&QAbstractItemModel::rowsInserted,this,changed);
            connect(m_list->model(),&QAbstractItemModel::rowsRemoved,this,changed);
            connect(m_list->model(),&QAbstractItemModel::modelReset,this,changed);
            connect(BitTorrent::Session::instance(),&BitTorrent::Session::statsUpdated,this,[this]{if (isVisible()) update();});
            changed();
        }

        void focusTransfers()
        {
            if (!m_list->currentIndex().isValid() && m_list->model()->rowCount()) m_list->choose(0);
            m_list->setFocus();
        }

    private:
        static void popup(QMenu *menu, QWidget *button)
        {
            menu->popup(button->mapToGlobal(QPoint(0,button->height()+3)));
        }
        void highlight(Button *selected)
        {
            m_filter = selected ? selected->text() : tr("Filtered transfers");
            for (auto *b : m_nav)
            {
                b->active = selected == b;
                b->update();
            }
            update();
        }
        BitTorrent::Torrent *current() const
        {
            const auto idx = m_list->currentIndex();
            if (!idx.isValid() || !m_list->selectionModel()->isSelected(idx)) return nullptr;
            const auto *proxy = qobject_cast<const QSortFilterProxyModel *>(idx.model());
            return proxy ? m_table->getSourceModel()->torrentHandle(proxy->mapToSource(idx)) : nullptr;
        }
        void resizeEvent(QResizeEvent *) override
        {
            const bool narrow = width()<1110;
            const bool small = height()<735;
            const int margin = (narrow || small) ? 9 : std::clamp(width()/48,20,38);
            m_shell = rect().adjusted(margin,margin,-margin,-margin);
            m_sidebar = narrow ? 76 : std::clamp(width()/6,192,235);
            const int gap = narrow ? 15 : 28;
            m_left = m_shell.left()+m_sidebar+gap;
            const int end = m_shell.right()-gap;
            const int top = m_shell.top();
            const int bottom = m_shell.bottom()-gap;
            m_header = top+(small ? 37 : 58);
            m_banner = m_header+(small ? 40 : 65);
            const int bar = m_banner+(small ? 123 : 166);
            const bool full = width()>=930 && height()>=610;
            const int side = full ? std::clamp(width()/4,280,410) : 0;
            const int cardEnd = end-side-(full ? 15 : 0);
            m_session = QRect(end-side,m_banner,side,bar-m_banner);
            m_cards = QRect(m_left,bar+14,cardEnd-m_left,bottom-bar-14);
            const int chartH = std::clamp(int(m_cards.height()*.365),115,217);
            m_chart = QRect(end-side,bottom-chartH,side,chartH);
            m_folder = QRect(end-side,m_cards.top(),side,m_cards.height()-chartH-14);
            const int step = std::clamp((bottom-m_banner-115)/6,39,65);
            const int pad = narrow ? 11 : 26;
            const int h = std::min(53,step);
            for (int i=0; i<m_nav.size(); ++i)
                m_nav[i]->setGeometry(m_shell.left()+pad,m_banner-2+i*step,m_sidebar-pad-6,h);
            m_settings->setGeometry(m_shell.left()+pad,bottom-2*h-6,m_sidebar-pad-6,h);
            m_tableButton->setGeometry(m_shell.left()+pad,bottom-h,m_sidebar-pad-6,h);
            m_settings->setVisible(m_settings->y()>=m_nav.back()->geometry().bottom());
            m_tableButton->setVisible(m_tableButton->y()>=m_nav.back()->geometry().bottom());
            m_menu->setGeometry(end-40,m_header-20,40,40);
            m_magnet->setGeometry(end-90,m_header-20,40,40);
            const int searchWidth = std::clamp(end-m_left-376,148,252);
            m_search->setGeometry(end-102-searchWidth,m_header-20,searchWidth,40);
            m_sort->setGeometry(m_left,bar-41,139,40);
            m_reverse->setGeometry(m_left+148,bar-41,40,40);
            m_density->setGeometry(m_left+197,bar-41,116,40);
            m_density->setVisible(m_cards.width()>=465);
            m_add->setGeometry(cardEnd-134,bar-42,134,42);
            m_reverse->setVisible(m_cards.width()>=345);
            m_sort->setVisible(m_cards.width()>=290);
            m_list->setGeometry(m_cards.adjusted(1,1,-1,-1));
            m_open->setVisible(full && m_folder.height()>167);
            m_open->setGeometry(m_folder.center().x()-71,m_folder.bottom()-54,143,36);
            m_files->setVisible(full);
            m_files->setGeometry(end-53,m_folder.top()+16,34,34);
            m_speed->setVisible(full);
            m_speed->setGeometry(end-53,m_session.top()+16,34,34);
        }

        void drawPanel(QPainter &p, QRect box, bool selected = false) const
        {
            const auto r = QRectF(box);
            QLinearGradient g(r.topLeft(),r.bottomRight());
            g.setColorAt(0,QColor(24,32,60,250));
            g.setColorAt(1,QColor(15,21,44,231));
            panel(p,r.translated(0,4),21,QColor(6,12,29,26));
            panel(p,r,21,g,selected ? QColor(139,169,242,126) : QColor(167,189,249,65));
        }

        void paintSession(QPainter &p)
        {
            const auto *session = BitTorrent::Session::instance();
            const auto &status = session->status();
            const auto r = QRectF(m_session);
            drawPanel(p,m_session,true);
            p.save();
            QPainterPath clip;
            clip.addRoundedRect(r,21,21);
            p.setClipPath(clip,Qt::IntersectClip);
            p.translate(r.topLeft());
            const qreal w=r.width(), h=r.height();
            QLinearGradient light(0,0,0,h*.56);
            light.setColorAt(0,QColor(198,220,255,236));
            light.setColorAt(.23,QColor(101,146,255,182));
            light.setColorAt(.58,QColor(44,78,197,75));
            light.setColorAt(1,Qt::transparent);
            p.fillRect(QRectF(0,0,w,h*.6),light);
            glow(p,QPointF(w*.68,-1),w*.53,h*.6,QColor(66,114,255,200));
            glow(p,QPointF(w*.54,-4),w*.62,24,QColor(236,244,255,243));
            glow(p,QPointF(0,5),w*.38,44,QColor(206,228,255,200));
            const bool compact = h < 145;
            const int base = compact? 50 : 67;
            text(p,QRectF(21,compact?14:21,w-84,26),session->isPaused() ? tr("Session paused") : tr("Session"),17,white,QFont::DemiBold);
            for (int i=0; i<2; ++i)
            {
                const auto rate = i ? status.payloadUploadRate : status.payloadDownloadRate;
                const qreal x=21+w*i*.49;
                const auto tone = i ? mint : blue;
                symbol(p,i ? u"upload"_s : u"download"_s,QPointF(x+7,base+6),14,tone);
                text(p,QRectF(x+19,base-4,w*.5-36,20),i?tr("Upload"):tr("Download"),12,soft);
                text(p,QRectF(x,base+15,w*.5-23,28),Utils::Misc::friendlyUnit(rate,true),w<325 ? 16 : 19,white,QFont::DemiBold);
            }
            text(p,QRectF(21,h-29,w-40,18),tr("%1 peers connected").arg(status.peersCount),12,soft);
            p.restore();
        }

        void paintFiles(QPainter &p)
        {
            drawPanel(p,m_folder);
            p.save();
            p.translate(m_folder.topLeft());
            const int w=m_folder.width(), h=m_folder.height();
            const auto *torrent = current();
            const int files = torrent ? torrent->filesCount() : 0;
            text(p,QRectF(21,20,w-82,25),tr("Files"),17,white,QFont::DemiBold);
            if (files)
                text(p,QRectF(21,46,w-86,19),files==1?tr("1 file"):tr("%1 files").arg(files),12,soft);
            const int baseline = m_open->isVisible() ? h-109 : h-55;
            if (h>228)
                folder(p,QPointF(w*.5,(baseline+52)*.5),std::clamp((baseline-77)/103.,.47,1.13));
            if (h>130)
            {
                text(p,QRectF(18,baseline,w-36,23),torrent ? torrent->name() : tr("No transfer selected"),14,white,QFont::DemiBold,Qt::AlignCenter);
                if (torrent)
                {
                    const auto path = QDir::toNativeSeparators(torrent->savePath().toString());
                    const auto shortPath = QFontMetrics(type(12)).elidedText(path,Qt::ElideMiddle,w-44);
                    text(p,QRectF(16,baseline+22,w-32,18),shortPath,12,soft,QFont::Normal,Qt::AlignCenter);
                }
            }
            p.restore();
        }

        int chartIndex(QPoint pos) const
        {
            if (!m_chart.adjusted(21,65,-21,-13).contains(pos)) return -1;
            const int n = m_list->model()->rowCount();
            if (!n) return -1;
            const int count = std::min(n,12);
            const int start = std::clamp(m_list->currentIndex().row()-count/2,0,n-count);
            return start+(pos.x()-m_chart.left()-21)*count/(m_chart.width()-42);
        }
        void mousePressEvent(QMouseEvent *event) override
        {
            const int index=chartIndex(event->pos());
            if (index>=0 && event->button()==Qt::LeftButton)
            {
                m_list->choose(index);
                m_list->setFocus();
                return;
            }
            QWidget::mousePressEvent(event);
        }
        void mouseMoveEvent(QMouseEvent *event) override
        {
            setCursor(chartIndex(event->pos())>=0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        }
        bool event(QEvent *e) override
        {
            if (e->type()==QEvent::ToolTip)
            {
                auto *help=static_cast<QHelpEvent *>(e);
                const int row=chartIndex(help->pos());
                if (row>=0)
                {
                    const auto idx=m_list->model()->index(row,Model::TR_NAME);
                    QToolTip::showText(help->globalPos(),idx.data().toString()+u"   ·   "_s+display(idx,Model::TR_PROGRESS),this);
                    return true;
                }
            }
            return QWidget::event(e);
        }

        void paintChart(QPainter &p)
        {
            drawPanel(p,m_chart);
            p.save();
            p.translate(m_chart.topLeft());
            const int w=m_chart.width(), h=m_chart.height();
            const int n=m_list->model()->rowCount();
            const int row=m_list->currentIndex().row();
            const int count=std::min(12,n);
            const int start=std::clamp(row-count/2,0,n-count);
            text(p,QRectF(21,16,w-120,25),tr("Progress"),17,white,QFont::DemiBold);
            text(p,QRectF(21,42,w-34,20),n>count? tr("Transfers %1–%2 of %3").arg(start+1).arg(start+count).arg(n)
                : n==1 ? tr("1 transfer") : tr("%1 transfers").arg(n),12,soft);
            if (n==0)
                text(p,QRectF(21,65,w-42,h-75),tr("Waiting for transfers"),13,soft);
            const bool hasSelection = current()!=nullptr;
            if (hasSelection)
            {
                const QRectF tag(w-94,15,73,29);
                panel(p,tag,14,QColor(36,74,182),QColor(118,157,249,126));
                text(p,tag,display(m_list->currentIndex(),Model::TR_PROGRESS),12,white,QFont::DemiBold,Qt::AlignCenter);
            }
            const qreal cell=(w-42.)/std::max(count,1);
            const qreal bw=std::min(30.,cell*.66);
            for (int k=0;k<count;++k)
            {
                const auto index=m_list->model()->index(start+k,Model::TR_NAME);
                const bool lit=index.row()==row && hasSelection;
                const qreal amount=fraction(index);
                const qreal x=21+cell*(k+.5)-bw*.5;
                const qreal high=std::max(3.,amount*(h-92.));
                const QRectF bar(x,h-19-high,bw,high);
                panel(p,bar,std::min(5.,high/2.),lit ? QColor(58,100,244) : QColor(66,83,136,72));
                if (lit) glow(p,bar.center(),bw*1.45,high,QColor(58,95,252,70));
                p.save();
                QPainterPath shape;
                shape.addRoundedRect(bar,4,4);
                p.setClipPath(shape,Qt::IntersectClip);
                p.setPen(QPen(lit ? QColor(221,235,255,235) : QColor(153,177,233,104),2.5));
                for (int i=0;i<high+bw;i+=9)
                    p.drawLine(QPointF(x,h-19-i+bw),QPointF(x+bw,h-19-i));
                p.restore();
            }
            p.restore();
        }

        void paintEvent(QPaintEvent *) override
        {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);
            const qreal ratio = devicePixelRatioF();
            if (m_sky.size()!=size()*ratio || m_sky.devicePixelRatioF()!=ratio)
            {
                m_sky = QPixmap(size()*ratio);
                m_sky.setDevicePixelRatio(ratio);
                QPainter bg(&m_sky);
                bg.setRenderHint(QPainter::Antialiasing);
                landscape(bg,rect());
            }
            p.drawPixmap(0,0,m_sky);
            const auto box=QRectF(m_shell);
            panel(p,box.translated(0,7),32,QColor(4,9,32,69));
            QLinearGradient frost(box.topLeft(),box.bottomRight());
            frost.setColorAt(0,QColor(25,33,59,251));
            frost.setColorAt(.58,QColor(29,43,79,246));
            frost.setColorAt(1,QColor(29,45,81,237));
            panel(p,box,32,frost,QColor(176,205,255,63));
            QPainterPath glass;
            glass.addRoundedRect(box,32,32);
            p.setClipPath(glass);
            glow(p,QPointF(box.right(),box.center().y()),width()*.48,height()*.72,QColor(57,104,191,99));
            glow(p,QPointF(box.left()+200,box.bottom()),width()*.58,height()*.23,QColor(233,158,88,75));
            p.fillRect(QRectF(box.left(),box.top(),m_sidebar,box.height()),QColor(8,13,31,92));
            const int x=m_shell.left()+(m_sidebar<100?38:52);
            p.save();
            p.translate(x,m_header);
            QLinearGradient crystal(-15,-15,13,16);
            crystal.setColorAt(0,QColor(159,220,255));
            crystal.setColorAt(.5,QColor(82,130,255));
            crystal.setColorAt(1,QColor(45,69,252));
            p.setPen(Qt::NoPen);
            p.setBrush(crystal);
            p.drawPolygon(QPolygonF{{0,-19},{-18,13},{-1,5}});
            p.setBrush(QColor(60,91,255));
            p.drawPolygon(QPolygonF{{1,-18},{18,13},{1,5}});
            p.setBrush(QColor(93,193,255));
            p.drawPolygon(QPolygonF{{0,7},{16,15},{-16,15}});
            p.restore();
            if (m_sidebar>100)
                text(p,QRectF(x+29,m_header-20,120,40),u"Prism"_s,23,white,QFont::Bold);
            if (m_search->x()-m_left>245)
            {
                symbol(p,u"filter-all"_s,QPointF(m_left+9,m_header),16,soft);
                text(p,QRectF(m_left+27,m_header-13,98,26),tr("Transfers"),14,soft);
                text(p,QRectF(m_left+112,m_header-13,20,26),u"/"_s,15,QColor(109,130,180));
                text(p,QRectF(m_left+137,m_header-13,m_search->x()-m_left-147,26),m_filter,14,white,QFont::Medium);
            }
            const int count=m_list->model()->rowCount();
            const int space=m_cards.width();
            const int heading=std::clamp(space/16,24,41);
            const int start=m_banner+(m_session.height()>126 ? 3 : -6);
            p.setFont(type(heading,QFont::Medium));
            QLinearGradient title(m_left,0,m_left+space*.55,0);
            title.setColorAt(0,QColor(75,131,255));
            title.setColorAt(.48,QColor(164,193,255));
            title.setColorAt(1,white);
            p.setPen(QPen(title,1));
            const QString titleText=space<380 ? tr("Transfers") : tr("Transfer overview");
            p.drawText(QRectF(m_left,start,space,heading+14),Qt::AlignVCenter|Qt::AlignLeft,titleText);
            const auto free=BitTorrent::Session::instance()->freeDiskSpace();
            const auto selection=m_list->selectionModel()->selectedRows().size();
            QString info = selection>1 ? tr("%1 selected").arg(selection) : count==1 ? tr("1 transfer") : tr("%1 transfers").arg(count);
            if (free>=0) info+=u"    ·    "_s+tr("%1 free on disk").arg(Utils::Misc::friendlyUnit(free));
            text(p,QRectF(m_left+1,start+heading+15,space,23),info,14,soft);
            glow(p,m_add->geometry().center(),99,37,QColor(48,91,255,162));
            glow(p,m_add->geometry().topLeft()+QPointF(10,20),40,30,QColor(66,99,255,161));
            drawPanel(p,m_cards,true);
            if (!count)
            {
                const auto mid=m_cards.center();
                if (m_cards.height()>245)
                {
                    glow(p,mid-QPoint(0,37),117,79,QColor(47,94,255,86));
                    lens(p,QRectF(mid.x()-34,mid.y()-71,68,68));
                    symbol(p,u"prism-inbox"_s,mid-QPoint(0,37),32);
                }
                const int y=mid.y()+(m_cards.height()>245 ? 40 : -18);
                text(p,QRectF(m_left+10,y,space-20,28),m_table->getSourceModel()->rowCount()?tr("No matching transfers"):tr("No transfers yet"),19,white,QFont::DemiBold,Qt::AlignCenter);
                text(p,QRectF(m_left+10,y+31,space-20,22),m_table->getSourceModel()->rowCount()?tr("Check the filters or switch to Table view."):tr("Add a torrent file or paste a magnet link."),13,soft,QFont::Normal,Qt::AlignCenter);
            }
            if (m_session.width())
            {
                paintSession(p);
                paintFiles(p);
                paintChart(p);
            }
        }
        TransferListWidget *m_table;
        QAction *m_mode;
        Transfers *m_list;
        QLineEdit *m_search;
        QList<Button *> m_nav;
        Button *m_density, *m_settings, *m_tableButton, *m_magnet, *m_menu, *m_sort, *m_reverse, *m_add, *m_open, *m_files, *m_speed;
        QString m_filter;
        QPixmap m_sky;
        QRect m_shell, m_cards, m_session, m_folder, m_chart;
        int m_left=0, m_sidebar=0, m_header=0, m_banner=0;
    };
}
