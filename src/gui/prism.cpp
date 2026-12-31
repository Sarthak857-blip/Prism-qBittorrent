// SPDX-License-Identifier: GPL-2.0-or-later
#include "prism.h"
#include "transferlistmodel.h"
#include <QTimer>
#include <QItemSelectionModel>

#include <algorithm>
#include <array>
#include <deque>
#include <QElapsedTimer>
#include <QMouseEvent>
#include <QButtonGroup>
#include <QVariantAnimation>
#include <QPointer>
#include "prismextras.h"
#include "uithememanager.h"
#include <QActionGroup>
#include <QApplication>
#include <QListWidget>
#include <QMenu>
#include <QHelpEvent>
#include <QToolTip>
#include <QFontInfo>
#include <QStyle>
#include <QPainter>
#include <QPainterPath>
#include <QSplitter>
#include <QStyledItemDelegate>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>

#include "base/bittorrent/session.h"
#include "base/bittorrent/sessionstatus.h"
#include "base/preferences.h"
#include "base/settingsstorage.h"
#include "base/utils/misc.h"

using namespace Qt::Literals::StringLiterals;

namespace
{
    const QString STYLE_KEY = u"Appearance/Prism"_s;
    const QString METER_KEY = u"Appearance/PrismMeters"_s;

    QColor accent()
    {
        return QApplication::palette().color(QPalette::Link);
    }

    QColor alpha(QColor c, const int a)
    {
        c.setAlpha(a);
        return c;
    }

    // Glow is clipped to the controls. No background capture or compositor is needed.
    void glow(QPainter &p, const QRectF &area, const QPointF &origin, const QColor &color, qreal radius)
    {
        QRadialGradient g(origin, radius);
        g.setColorAt(0, color);
        g.setColorAt(1, alpha(color, 0));
        p.fillRect(area, g);
    }

    // Cache the optics at the actual display resolution. No desktop capture or live blur.
    class Sky final : public QWidget
    {
    public:
        explicit Sky(QWidget *parent) : QWidget(parent)
        {
            setAttribute(Qt::WA_TransparentForMouseEvents);
            setAttribute(Qt::WA_OpaquePaintEvent);
            for (auto *panel : parent->findChildren<QWidget *>())
            {
                if (panel->inherits("TransferListFiltersWidget") || panel->inherits("TransferListWidget")
                    || panel->inherits("PropertiesWidget") || panel->objectName() == u"prismActivity"_s)
                {
                    panel->installEventFilter(this);
                    m_panels.append(panel);
                }
            }
            parent->installEventFilter(this);
            setGeometry(parent->rect());
            lower();
            show();
        }

    private:
        bool eventFilter(QObject *obj, QEvent *event) override
        {
            if ((obj == parentWidget()) && (event->type() == QEvent::Resize))
                setGeometry(parentWidget()->rect());
            else if (event->type() == QEvent::Resize || event->type() == QEvent::Move
                || event->type() == QEvent::Show || event->type() == QEvent::Hide)
                update();
            return false;
        }

        void paintEvent(QPaintEvent *) override
        {
            const auto scale = devicePixelRatioF();
            const QSize pixels = size() * scale;
            if ((m_sky.size() != pixels) || !qFuzzyCompare(m_sky.devicePixelRatio(), scale))
            {
                m_sky = QPixmap(pixels);
                m_sky.setDevicePixelRatio(scale);
                QPainter sky(&m_sky);
                sky.setRenderHint(QPainter::Antialiasing);
                const bool day = Prism::light();
                QLinearGradient wash(0, 0, width() * 0.78, height());
                wash.setColorAt(0, day ? QColor(221, 240, 255) : QColor(12, 37, 77));
                wash.setColorAt(0.44, day ? QColor(146, 197, 250) : QColor(19, 65, 149));
                wash.setColorAt(0.81, day ? QColor(75, 144, 235) : QColor(11, 26, 74));
                wash.setColorAt(1, day ? QColor(186, 222, 255) : QColor(5, 15, 36));
                sky.fillRect(rect(), wash);
                glow(sky, rect(), QPointF(width() * 0.75, 0), day ? QColor(255, 255, 255, 220)
                    : QColor(73, 200, 255, 170), width() * 0.50);
                sky.scale(width() / 1440.0, height() / 820.0);
                for (int i = 0; i < 4; ++i)
                {
                    QPainterPath arc;
                    arc.moveTo(-30, 190 + 75 * i);
                    arc.cubicTo(325, 1120 - i * 38, 1130 - 70 * i, 410 + i * 190, 1490, -162 + i * 95);
                    arc.lineTo(1490, 860);
                    arc.lineTo(-30, 860);
                    arc.closeSubpath();
                    QLinearGradient facet(75, 765, 1350, 240);
                    facet.setColorAt(0, QColor(12, 70, 203, 108));
                    facet.setColorAt(0.34, QColor(98, 215, 255, 95));
                    facet.setColorAt(0.58, QColor(220, 250, 255, day ? 135 : 52));
                    facet.setColorAt(0.78, QColor(30, 107, 250, 78));
                    facet.setColorAt(1, QColor(122, 225, 255, 116));
                    sky.fillPath(arc, facet);
                    for (const int w : {28, 10, 2})
                    {
                        sky.setPen(QPen(QColor(217, 248, 255, w == 2 ? 129 : 22), w));
                        sky.drawPath(arc);
                    }
                }
            }
            QPainter p(this);
            p.drawPixmap(0, 0, m_sky);
            p.setRenderHint(QPainter::Antialiasing);
            p.setBrush(Qt::NoBrush);
            for (const auto &panel : m_panels)
            {
                if (!panel || !panel->isVisibleTo(parentWidget()))
                    continue;
                const QRectF area(panel->mapTo(parentWidget(), QPoint(0, 0)), panel->size());
                // A narrow pen at each radius avoids allocating an offscreen blur per widget.
                for (int r = 1; r <= 10; ++r)
                {
                    p.setPen(QPen(QColor(0, 27, 80, (Prism::light() ? 4 : 8) * (11 - r)), 1.25));
                    p.drawRoundedRect(area.adjusted(-r, -r + 3, r, r + 3), 24 + r, 24 + r);
                }
            }
        }

        QList<QPointer<QWidget>> m_panels;
        QPixmap m_sky;
    };

    void glass(QPainter &p, const QRectF &box, const int radius)
    {
        const bool day = Prism::light();
        QLinearGradient surface(box.topLeft(), box.bottomRight());
        surface.setColorAt(0, day ? QColor(255, 255, 255, 226) : QColor(37, 73, 129, 215));
        surface.setColorAt(0.55, day ? QColor(245, 252, 255, 187) : QColor(11, 32, 69, 208));
        surface.setColorAt(1, day ? QColor(226, 243, 255, 172) : QColor(13, 34, 67, 192));
        p.setBrush(surface);
        p.setPen(QPen(day ? QColor(255, 255, 255, 220) : QColor(182, 223, 255, 105), 1.2));
        p.drawRoundedRect(box.adjusted(1, 1, -1, -1), radius, radius);
    }

    class LightSeam final : public QSplitterHandle
    {
    public:
        using QSplitterHandle::QSplitterHandle;

    private:
        void paintEvent(QPaintEvent *) override
        {
            QPainter p(this);
            if (Prism::spatial() && !underMouse())
                return;
            const QColor light = accent();
            QLinearGradient seam(0, 0, 0, height());
            seam.setColorAt(0, alpha(light, 0));
            seam.setColorAt(0.18, alpha(light, 120));
            seam.setColorAt(0.33, alpha(light, 250));
            seam.setColorAt(0.49, alpha(light, 110));
            seam.setColorAt(0.90, alpha(light, 0));
            p.setOpacity(underMouse() ? 1.0 : 0.48);
            p.fillRect(width()/2 - 1, 0, 2, height(), seam);
            p.setOpacity(0.07);
            p.fillRect(rect(), seam);
        }
    };

    class GlassSplitter final : public QSplitter
    {
    public:
        using QSplitter::QSplitter;

    private:
        QSplitterHandle *createHandle() override
        {
            return new LightSeam(orientation(), this);
        }
    };

    class StatusDelegate final : public QStyledItemDelegate
    {
    public:
        explicit StatusDelegate(QAbstractItemView *view) : QStyledItemDelegate(view)
        {
            m_light.setStartValue(0.0);
            m_light.setEndValue(1.0);
            m_light.setDuration(235);
            m_light.setEasingCurve(QEasingCurve::OutCubic);
            connect(&m_light, &QVariantAnimation::valueChanged, this, [view]
            {
                view->update(view->currentIndex());
            });
            connect(view->selectionModel(), &QItemSelectionModel::currentChanged, this, [this, view]
            {
                m_light.stop();
                if (Prism::motion() && view->isVisible())
                    m_light.start();
            });
        }

        QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
        {
            return {QStyledItemDelegate::sizeHint(option, index).width(), option.fontMetrics.height() + 16};
        }

        void paint(QPainter *p, const QStyleOptionViewItem &opt, const QModelIndex &index) const override
        {
            p->save();
            p->setRenderHint(QPainter::Antialiasing);
            p->setClipRect(opt.rect);
            const bool selected = opt.state.testFlag(QStyle::State_Selected);
            const bool focused = opt.state.testFlag(QStyle::State_HasFocus);
            const QRect frame = opt.rect.adjusted(4, 2, -4, -2);
            const QColor ink = accent();
            if (Prism::spatial() && (selected || focused))
            {
                const qreal phase = m_light.state() == QAbstractAnimation::Running ? m_light.currentValue().toReal() : 1;
                QLinearGradient band(frame.topLeft(), frame.bottomRight());
                band.setColorAt(0, QColor(36, 132 + qRound(22 * (1 - phase)), 253));
                band.setColorAt(1, QColor(21, 85, 210));
                p->setBrush(band);
                p->setPen(focused ? QColor(6, 46, 107) : QColor(239, 251, 255, 166));
                p->drawRoundedRect(frame, frame.height() / 2.0, frame.height() / 2.0);
            }
            else if (selected || focused)
            {
                const qreal phase = m_light.state() == QAbstractAnimation::Running ? m_light.currentValue().toReal() : 1;
                QLinearGradient wash(frame.topLeft(), frame.topRight());
                wash.setColorAt(0, alpha(ink, 50 + qRound(22 * (1 - phase))));
                wash.setColorAt(1, alpha(ink, 22));
                p->setBrush(wash);
                p->setPen(focused ? alpha(ink, 180) : QColor(Qt::transparent));
                p->drawRoundedRect(frame, 4, 4);
                const int x = opt.direction == Qt::RightToLeft ? frame.right() - 2 : frame.left();
                p->fillRect(x, frame.top() + 4, 3, frame.height() - 8, ink);
            }
            else if (opt.state.testFlag(QStyle::State_MouseOver))
            {
                p->setBrush(alpha(ink, 26));
                p->setPen(Qt::NoPen);
                p->drawRoundedRect(frame, 7, 7);
            }

            const bool rail = frame.width() < 125;
            const auto logical = [&](const QRect &r) { return QStyle::visualRect(opt.direction, frame, r); };
            const int side = std::min(19, opt.fontMetrics.height() + 1);
            const QRect iconRect(rail ? (frame.center().x() - side / 2) : (frame.left() + 10),
                frame.center().y() - side / 2, side, side);
            const QIcon symbol = index.data(Qt::DecorationRole).value<QIcon>();
            if (Prism::spatial() && (selected || focused))
            {
                auto glyph = symbol.pixmap(iconRect.size(), p->device()->devicePixelRatioF());
                if (!glyph.isNull())
                {
                    QPainter mask(&glyph);
                    mask.setCompositionMode(QPainter::CompositionMode_SourceIn);
                    mask.fillRect(glyph.rect(), Qt::white);
                    mask.end();
                    p->drawPixmap(logical(iconRect), glyph);
                }
            }
            else
                symbol.paint(p, logical(iconRect));
            if (!rail)
            {
                QString label = index.data().toString();
                QRect text = frame.adjusted(side + 20, 0, -9, 0);
                // Preserve the original translated string if the counter has a different form.
                const auto pos = label.lastIndexOf(u" ("_s);
                if ((pos > 0) && label.endsWith(u')'))
                {
                    const QString count = label.sliced(pos + 2).chopped(1);
                    label.truncate(pos);
                    const int width = opt.fontMetrics.horizontalAdvance(count) + 14;
                    QRect badge = text;
                    badge.setLeft(text.right() - width);
                    badge.adjust(0, 5, 0, -5);
                    p->setPen(Prism::spatial() && (selected || focused) ? QColor(Qt::white)
                        : Prism::light() ? QColor(61, 87, 121)
                        : selected ? ink : (count == u"0"_s ? QColor(128, 135, 150) : QColor(194, 199, 211)));
                    p->drawText(logical(badge), Qt::AlignTrailing | Qt::AlignVCenter, count);
                    text.adjust(0, 0, -width - 5, 0);
                }
                p->setPen(selected || focused ? QColor(Qt::white)
                    : Prism::light() ? QColor(25, 50, 87) : QColor(205, 209, 219));
                p->drawText(logical(text), Qt::AlignVCenter | Qt::AlignLeading,
                    opt.fontMetrics.elidedText(label, Qt::ElideRight, text.width()));
            }
            p->restore();
        }

        bool helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &opt,
                       const QModelIndex &index) override;
    private:
        QVariantAnimation m_light;
    };

    // The compact layout shares the actual model and selection. No copied counts
    // or parallel filter logic, even when a torrent changes state.
    class CompactFilters final : public QListView
    {
    public:
        CompactFilters(QListWidget *source, QWidget *scroll, QWidget *sidebar)
            : QListView(sidebar)
            , m_scroll(scroll)
            , m_source(source)
        {
            setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
            setMinimumWidth(0);
            setModel(source->model());
            setSelectionModel(source->selectionModel());
            setItemDelegate(new StatusDelegate(this));
            setUniformItemSizes(true);
            setEditTriggers(QAbstractItemView::NoEditTriggers);
            setFrameShape(QFrame::NoFrame);
            setMouseTracking(true);
            setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
            setCursor(Qt::PointingHandCursor);
            setAccessibleName(tr("Status filters"));
            sidebar->installEventFilter(this);
            setContextMenuPolicy(Qt::CustomContextMenu);
            connect(this, &QWidget::customContextMenuRequested, source, [source](const QPoint &point)
            {
                emit source->customContextMenuRequested(point);
            });
            connect(model(), &QAbstractItemModel::dataChanged, this, [this] { syncRows(); });

            updateMode();
        }

    private:
        void syncRows()
        {
            if (isHidden())
                return;
            for (int i = 0; i < m_source->count(); ++i)
            {
                if (isRowHidden(i) != m_source->isRowHidden(i))
                    setRowHidden(i, m_source->isRowHidden(i));
            }
        }
        void updateMode()
        {
            const bool compact = parentWidget()->width() < 140;
            m_scroll->setVisible(!compact);
            setVisible(compact);
            syncRows();
        }
        bool eventFilter(QObject *obj, QEvent *event) override
        {
            if ((obj == parentWidget()) && (event->type() == QEvent::Resize))
                updateMode();
            return QListView::eventFilter(obj, event);
        }
        QWidget *m_scroll;
        QListWidget *m_source;
    };

    class Brand final : public QToolButton
    {
    public:
        explicit Brand(QWidget *parent)
            : QToolButton(parent)
        {
            setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            setFixedHeight(std::max(54, fontMetrics().height() + 29));
            setToolTip(tr("Expand or collapse the filters sidebar"));
            setAccessibleName(toolTip());
            setCursor(Qt::PointingHandCursor);
            m_slide = new QVariantAnimation(this);
            m_slide->setEasingCurve(QEasingCurve::OutCubic);
            m_slide->setDuration(195);
            connect(m_slide, &QVariantAnimation::valueChanged, this, [this](const QVariant &width)
            {
                if (auto *split = qobject_cast<QSplitter *>(parentWidget()->parentWidget()))
                    split->setSizes({width.toInt(), std::max(0, split->width() - split->handleWidth() - width.toInt())});
            });
            connect(this, &QToolButton::clicked, this, [this]
            {
                auto *split = qobject_cast<QSplitter *>(parentWidget()->parentWidget());
                if (!split || (split->count() != 2))
                    return;
                const int current = split->sizes().first();
                const bool sliding = (m_slide->state() == QAbstractAnimation::Running);
                const bool shrink = sliding ? m_slide->endValue().toInt() > 140 : current >= 140;
                m_slide->stop();
                if (!sliding && shrink)
                    m_saved = current;
                const int desired = shrink ? 70 : m_saved;
                if (!Prism::motion())
                {
                    split->setSizes({desired, std::max(0, split->width() - split->handleWidth() - desired)});
                    return;
                }
                m_slide->setStartValue(current);
                m_slide->setEndValue(desired);
                m_slide->start();
            });
        }

    private:
        void paintEvent(QPaintEvent *) override
        {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);
            const bool small = width() < 174;
            const int x = small ? ((width() - 32) / 2) : 10;
            const int y = (height() - 32) / 2;
            // Three facets share the same vertices so the mark stays sharp at fractional display scales.
            p.save();
            p.translate(x, y);
            const QPointF top(16, 2), left(1, 28), right(31, 28), joint(16, 19);
            p.setPen(Qt::NoPen);
            p.setBrush(accent());
            p.drawPolygon(QPolygonF {top, left, joint});
            p.setBrush(Prism::light() ? QColor(22, 60, 177) : palette().highlight().color());
            p.drawPolygon(QPolygonF {top, joint, right});
            p.setBrush(Prism::spatial() ? QColor(69, 188, 255) : accent().lighter(119));
            p.drawPolygon(QPolygonF {left, joint, right});
            p.setPen(QPen(Prism::light() ? QColor(239, 248, 255) : QColor(24, 25, 31), 1.3));
            p.drawLine(top, joint);
            p.drawLine(left, joint);
            p.drawLine(joint, right);
            p.restore();
            if (!small)
            {
                auto f = font();
                f.setPixelSize(std::max(18, fontMetrics().height() + 1));
                f.setWeight(QFont::DemiBold);
                p.setPen(Prism::light() ? QColor(13, 46, 100) : QColor(238, 240, 246));
                p.setFont(f);
                p.drawText(rect().adjusted(51, 0, -25, 0), Qt::AlignVCenter | Qt::AlignLeft, u"Prism"_s);
                p.setBrush(Qt::NoBrush);
                p.setPen(underMouse() || Prism::light() ? accent() : QColor(152, 166, 198));
                p.drawRoundedRect(width()-24, height()/2-6, 14, 12, 3, 3);
                p.drawLine(width()-19, height()/2-5, width()-19, height()/2+5);
            }
            if (hasFocus())
            {
                p.setBrush(Qt::NoBrush);
                p.setPen(accent());
                p.drawRoundedRect(rect().adjusted(1,1,-1,-1), 8, 8);
            }
        }

        QVariantAnimation *m_slide = nullptr;
        int m_saved = 226;
    };

    class EmptyQueue final : public QWidget
    {
    public:
        explicit EmptyQueue(QAbstractItemView *table)
            : QWidget(table->viewport())
        {
            setAttribute(Qt::WA_TransparentForMouseEvents);
            table->viewport()->installEventFilter(this);
            auto *model = table->model();
            const auto sync = [this, model]
            {
                setGeometry(parentWidget()->rect());
                setVisible(model->rowCount() == 0);
                update();
            };
            connect(model, &QAbstractItemModel::rowsInserted, this, sync);
            connect(model, &QAbstractItemModel::rowsRemoved, this, sync);
            connect(model, &QAbstractItemModel::modelReset, this, sync);
            connect(model, &QAbstractItemModel::layoutChanged, this, sync);
            sync();
        }

    private:
        bool eventFilter(QObject *obj, QEvent *event) override
        {
            if ((obj == parentWidget()) && (event->type() == QEvent::Resize))
                setGeometry(parentWidget()->rect());
            return false;
        }

        void paintEvent(QPaintEvent *) override
        {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);
            const auto ink = accent();
            const bool empty = BitTorrent::Session::instance()->torrentsCount() == 0;
            const int mid = width() / 2;
            const bool tall = (height() > 164);
            const int y = height()/2 + (tall ? 20 : -10);
            if (tall)
            {
                const QPointF origin(mid, y - 53);
                p.save();
                p.translate(origin);
                p.setPen(QPen(ink, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                p.setBrush(Qt::NoBrush);
                p.drawPolyline(QPolygonF {{-19, 2}, {-19, 13}, {19, 13}, {19, 2}});
                p.setPen(QPen(ink, 1.9, Qt::SolidLine, Qt::RoundCap));
                p.drawLine(0, -12, 0, 5);
                p.drawLine(-7, -2, 0, 5);
                p.drawLine(7, -2, 0, 5);
                p.restore();
            }
            QFont title = font();
            title.setPointSizeF(qMax(11.0, fontInfo().pointSizeF() + 2.0));
            title.setWeight(QFont::DemiBold);
            p.setFont(title);
            p.setPen(Prism::light() ? QColor(19, 46, 91) : QColor(235, 237, 255));
            p.drawText(QRect(4, y - 10, width() - 8, 28), Qt::AlignCenter,
                empty ? tr("No torrents yet") : tr("No matching torrents"));
            p.setFont(font());
            p.setPen(Prism::light() ? QColor(57, 83, 113) : QColor(166, 178, 202));
            if (height() > 85)
                p.drawText(QRect(15, y + 21, width() - 30, 50), Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap,
                    empty ? tr("Drop a .torrent file here or use Ctrl+Shift+O for a magnet link.")
                          : tr("Try another filter or clear your search."));
        }
    };

    class SelectionSummary final : public QWidget
    {
    public:
        SelectionSummary(QAbstractItemView *table, QWidget *parent)
            : QWidget(parent)
            , m_selection(table->selectionModel())
        {
            setObjectName(u"prismSelectionSummary"_s);
            setFixedHeight(std::max(39, fontMetrics().height() + 20));
            hide();
            auto *changes = new QTimer(this);
            changes->setSingleShot(true);
            changes->setInterval(40);
            connect(changes, &QTimer::timeout, this, &SelectionSummary::refresh);
            connect(m_selection, &QItemSelectionModel::selectionChanged, this, [changes] { changes->start(); });
            connect(table->model(), &QAbstractItemModel::modelReset, this, [changes] { changes->start(); });
            auto *tick = new QTimer(this);
            tick->setInterval(1000);
            connect(tick, &QTimer::timeout, this, [this]
            {
                if (isVisible())
                    refresh();
            });
            connect(changes, &QTimer::timeout, this, [this, tick]
            {
                if (isHidden())
                    tick->stop();
                else
                    tick->start();
            });
            changes->start();
        }

    private:
        void refresh()
        {
            if (!m_selection)
                return;
            const auto rows = m_selection->selectedRows(TransferListModel::TR_SIZE);
            setVisible(rows.size() > 1);
            if (rows.size() < 2)
                return;
            qint64 total = 0;
            qint64 left = 0;
            qint64 down = 0;
            qint64 up = 0;
            for (const auto &row : rows)
            {
                const auto value = [&](int column)
                {
                    return std::max<qint64>(0, row.siblingAtColumn(column).data(TransferListModel::UnderlyingDataRole).toLongLong());
                };
                const auto size = value(TransferListModel::TR_SIZE);
                total += size;
                left += std::min(size, value(TransferListModel::TR_AMOUNT_LEFT));
                down += value(TransferListModel::TR_DLSPEED);
                up += value(TransferListModel::TR_UPSPEED);
            }
            m_fraction = total ? static_cast<double>(total - left) / total : 0;
            m_count = tr("%1 selected").arg(rows.size());
            m_percent = total ? QString::number(100 * m_fraction, 'f', 1) + u'%' : u"—"_s;
            m_bytes = tr("%1 left of %2").arg(Utils::Misc::friendlyUnit(left), Utils::Misc::friendlyUnit(total));
            m_down = u"↓  "_s + Utils::Misc::friendlyUnit(down, true);
            m_up = u"↑  "_s + Utils::Misc::friendlyUnit(up, true);
            const auto text = QStringList {m_count, m_percent, m_bytes, m_down, m_up}.join(u"   ·   "_s);
            setAccessibleName(text);
            setToolTip(text);
            update();
        }

        void paintEvent(QPaintEvent *) override
        {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);
            const auto key = accent();
            if (Prism::spatial())
                glass(p, rect(), 18);
            else
            {
                p.fillRect(rect(), QColor(27, 30, 37));
                p.fillRect(0, 0, width(), 1, alpha(key, 94));
                p.fillRect(0, 0, 3, height(), key);
            }
            const auto visual = [this](QRect r) { return QStyle::visualRect(layoutDirection(), rect(), r); };
            int x = 16;
            const auto label = [&](const QString &s, const QColor &ink)
            {
                const int available = width() - x - 14;
                if (available <= 0)
                    return;
                const int w = std::min(available, fontMetrics().horizontalAdvance(s) + 4);
                p.setPen(ink);
                p.drawText(visual({x, 0, w, height()}), Qt::AlignVCenter | Qt::AlignLeading,
                    fontMetrics().elidedText(s, Qt::ElideRight, w));
                x += w + 16;
            };
            label(m_count, palette().text().color());
            if (width() > 700)
            {
                const int w = std::min(190, width() / 6);
                const QRect track(x, height() / 2 - 3, w, 6);
                p.setPen(Qt::NoPen);
                p.setBrush(alpha(key, 52));
                p.drawRoundedRect(visual(track), 3, 3);
                p.setBrush(key);
                if (m_fraction > 0)
                    p.drawRoundedRect(visual({x, track.y(), std::max(1, qRound(w * m_fraction)), 6}), 3, 3);
                x += w + 14;
            }
            label(m_percent, palette().text().color());
            label(m_bytes, palette().text().color());
            if (width() - x > fontMetrics().horizontalAdvance(m_down + m_up) + 44)
            {
                label(m_down, key);
                label(m_up, Prism::light() ? QColor(0, 103, 102) : QColor(95, 231, 191));
            }
        }

        QPointer<QItemSelectionModel> m_selection;
        double m_fraction = 0;
        QString m_count;
        QString m_percent;
        QString m_bytes;
        QString m_down;
        QString m_up;
    };

    class Meters final : public QWidget
    {
    public:
        explicit Meters(QWidget *parent) : QWidget(parent)
        {
            setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            setMouseTracking(true);
            setObjectName(u"prismActivity"_s);
            m_clock.start();
            auto *layout = new QVBoxLayout(this);
            layout->setContentsMargins(14, 0, 12, 0);
            layout->setSpacing(0);
            m_header = new QWidget(this);
            m_header->setFixedHeight(std::max(Prism::spatial() ? 88 : 62, fontMetrics().height() * 2 + 28));
            m_header->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            auto *top = new QHBoxLayout(m_header);
            top->setContentsMargins(0, 0, 0, 0);
            top->addStretch();
            auto *open = new QToolButton(m_header);
            open->setObjectName(u"prismGraphToggle"_s);
            open->setIcon(UIThemeManager::instance()->getIcon(u"chart-line"_s));
            open->setToolTip(tr("Show or hide speed history"));
            open->setAccessibleName(open->toolTip());
            open->setCheckable(true);
            open->setCursor(Qt::PointingHandCursor);
            top->addWidget(open);
            layout->addWidget(m_header);
            m_history = new QWidget(this);
            m_history->setMouseTracking(true);
            m_history->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            m_history->setFixedHeight(166);
            auto *buttons = new QHBoxLayout(m_history);
            buttons->setContentsMargins(2, 0, 2, 0);
            buttons->addStretch();
            auto *group = new QButtonGroup(this);
            const auto rangeKey = u"Appearance/PrismGraphSeconds"_s;
            const int saved = SettingsStorage::instance()->loadValue<int>(rangeKey, 60);
            m_range = (saved == 300 || saved == 900) ? saved : 60;
            for (int seconds : {60, 300, 900})
            {
                auto *button = new QToolButton(m_history);
                button->setText(tr("%1 min").arg(seconds / 60));
                button->setCheckable(true);
                button->setCursor(Qt::PointingHandCursor);
                group->addButton(button, seconds);
                button->setChecked(seconds == m_range);
                buttons->addWidget(button, 0, Qt::AlignTop);
            }
            connect(group, &QButtonGroup::idClicked, this, [this, rangeKey](int seconds)
            {
                m_range = seconds;
                SettingsStorage::instance()->storeValue(rangeKey, seconds);
                update();
            });
            layout->addWidget(m_history);
            m_history->hide();
            connect(open, &QToolButton::toggled, this, [this](bool checked)
            {
                m_history->setVisible(checked);
                m_cursor = -1;
                updateGeometry();
                update();
            });
            const auto *session = BitTorrent::Session::instance();
            connect(session, &BitTorrent::Session::statsUpdated, this, &Meters::sample);
            sample();
        }

    private:
        struct Point
        {
            qint64 time;
            qint64 down;
            qint64 up;
        };

        void sample()
        {
            const auto *session = BitTorrent::Session::instance();
            const auto &status = session->status();
            const auto now = m_clock.elapsed();
            // Bound memory even when the session refresh rate is very high.
            if (!m_points.empty() && (now / 250 == m_points.back().time / 250))
                m_points.pop_back();
            m_points.push_back({now, std::max<qint64>(0, status.payloadDownloadRate),
                std::max<qint64>(0, status.payloadUploadRate)});
            while (now - m_points.front().time > 900000)
                m_points.pop_front();
            m_space = session->freeDiskSpace();
            m_peers = status.peersCount;
            setAccessibleName(tr("Download %1, upload %2, free space %3, %4 connected peers")
                .arg(rate(m_points.back().down), rate(m_points.back().up), freeSpace(), QString::number(m_peers)));
            update();
        }

        static QString rate(qint64 n) { return Utils::Misc::friendlyUnit(n, true); }
        QString freeSpace() const { return m_space < 0 ? u"—"_s : Utils::Misc::friendlyUnit(m_space); }
        QRectF plot() const { return {22.0, m_header->height() + 44.0, width() - 44.0, 87.0}; }

        void mouseMoveEvent(QMouseEvent *e) override
        {
            const int x = m_history->isVisible() && plot().contains(e->position()) ? e->pos().x() : -1;
            if (x != m_cursor)
            {
                m_cursor = x;
                setCursor(x == -1 ? Qt::ArrowCursor : Qt::CrossCursor);
                update();
            }
        }

        void leaveEvent(QEvent *) override
        {
            m_cursor = -1;
            update();
        }

        void graph(QPainter &p, QRectF box, int range, qint64 peak, bool upload, const QColor &color) const
        {
            const auto start = m_points.back().time - range * 1000;
            QPainterPath line;
            QPointF first;
            bool initial = true;
            const auto begin = std::lower_bound(m_points.cbegin(), m_points.cend(), start,
                [](const Point &a, qint64 t) { return a.time < t; });
            for (auto it = begin; it != m_points.cend(); ++it)
            {
                const qreal x = box.left() + box.width() * (it->time - start) / (range * 1000);
                const qreal y = box.bottom() - box.height() * (upload ? it->up : it->down) / peak;
                if (initial)
                {
                    first = {x, y};
                    line.moveTo(first);
                    initial = false;
                }
                else
                    line.lineTo(x, y);
            }
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(alpha(color, 37), 5.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(line);
            p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(line);
            p.setPen(Qt::NoPen);
            p.setBrush(color);
            p.drawEllipse(line.currentPosition(), 3, 3);
            line.lineTo(box.bottomRight());
            line.lineTo(first.x(), box.bottom());
            QLinearGradient fill(box.topLeft(), box.bottomLeft());
            fill.setColorAt(0, alpha(color, 96));
            fill.setColorAt(1, alpha(color, 4));
            p.fillPath(line, fill);
            p.setBrush(Qt::NoBrush);
        }

        void paintEvent(QPaintEvent *) override
        {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);
            const QRectF panel(rect());
            const QColor violet = accent();
            const QColor mint = Prism::light() ? QColor(0, 121, 120) : QColor(108, 215, 189);
            if (Prism::spatial())
            {
                glass(p, panel, 25);
                p.save();
                QPainterPath cap;
                cap.addRoundedRect(panel.adjusted(2, 2, -2, -2), 23, 23);
                p.setClipPath(cap);
                p.setBrush(Qt::NoBrush);
                glow(p, panel, QPointF(width() * 0.32, -100), QColor(72, 175, 255, 65), width() * 0.30);
                for (int k = 0; k < 12; ++k)
                {
                    QPainterPath curve;
                    curve.moveTo(width() * 0.4, -40 - k * 4);
                    curve.cubicTo(width() * 0.68, 168 + k * 3, width() * 0.82, -110 + k * 12, width() + 45, 66 + k * 4);
                    p.setPen(QPen(Prism::light() ? QColor(255, 255, 255, 105 - k * 6)
                        : QColor(118, 215, 255, 52 - k * 3), 1));
                    p.drawPath(curve);
                }
                p.restore();
            }
            else
            {
                p.fillRect(panel, QColor(23, 26, 32));
                glow(p, panel, {0, m_header->height() * 0.25}, alpha(palette().highlight().color(), 89),
                    width() * 0.36);
                QLinearGradient rim(0, 0, width(), 0);
                rim.setColorAt(0, alpha(violet, 97));
                rim.setColorAt(0.58, QColor(205, 222, 244, 14));
                rim.setColorAt(1, QColor(205, 222, 244, 37));
                p.fillRect(0, 0, width(), 1, rim);
                p.fillRect(0, height() - 1, width(), 1, QColor(55, 58, 67));
            }

            const int n = width() >= 975 ? 4 : width() >= 690 ? 3 : 2;
            const int remaining = width() - 48;
            const int large = n == 4 ? remaining * (Prism::spatial() ? 27 : 31) / 100 : n == 3 ? remaining * 36 / 100 : remaining / 2;
            const int small = (remaining - large * 2) / std::max(1, n - 2);
            const auto &last = m_points.back();
            const int mid = m_header->height() / 2;
            const auto metric = [&](int index, const QString &id, const QString &caption, const QString &value,
                                    const QColor &ink)
            {
                if (index >= n)
                    return;
                const int x = index < 2 ? large * index : 2 * large + (index - 2) * small;
                const int w = index < 2 ? large : small;
                const int margin = w < 160 ? 10 : (Prism::spatial() ? 22 : 16);
                const bool orb = Prism::spatial() && (w >= 218) && (fontMetrics().horizontalAdvance(value) < w - 118);
                const int indent = orb ? 59 : 0;
                const int origin = x + margin + indent;
                const int available = w - 2 * margin - indent;
                if (index)
                {
                    p.setPen(Prism::light() ? QColor(51, 109, 178, 51) : QColor(175, 202, 249, 44));
                    p.drawLine(x, mid / 2, x, mid * 2 - mid / 2);
                }
                p.setFont(font());
                p.setPen(Prism::light() ? QColor(44, 71, 112) : QColor(184, 190, 203));
                const int line = fontMetrics().height() + (Prism::spatial() ? 8 : 3);
                const QIcon icon = UIThemeManager::instance()->getIcon(id);
                if (orb)
                {
                    p.save();
                    const QPointF center(x + margin + 23, mid);
                    QLinearGradient lens(center - QPointF(20, 24), center + QPointF(21, 26));
                    lens.setColorAt(0, Prism::light() ? QColor(255, 255, 255, 249) : QColor(95, 176, 255, 94));
                    lens.setColorAt(1, Prism::light() ? QColor(176, 213, 255, 176) : QColor(20, 76, 157, 102));
                    p.setPen(Qt::NoPen);
                    p.setBrush(QColor(12, 68, 166, 25));
                    p.drawEllipse(center + QPointF(0, 2), 23, 23);
                    p.setPen(QPen(QColor(225, 248, 255, 177), 1.1));
                    p.setBrush(lens);
                    p.drawEllipse(center, 23, 23);
                    p.setPen(QPen(Prism::light() ? QColor(255, 255, 255, 228) : QColor(89, 196, 253, 164), 1.4));
                    p.drawArc(QRectF(center.x() - 21, center.y() - 21, 42, 42), 25 * 16, 115 * 16);
                    icon.paint(&p, QRect(x + margin + 12, mid - 11, 22, 22));
                    p.restore();
                }
                else
                    icon.paint(&p, QRect(x + margin, mid - line / 2 - 9, 15, 15));
                const int inset = orb ? 0 : 21;
                p.drawText(QRect(origin + inset, mid - line - 1, available - inset, line), Qt::AlignVCenter,
                    p.fontMetrics().elidedText(caption, Qt::ElideRight, available - inset));
                auto valueFont = font();
                valueFont.setPixelSize(std::max(Prism::spatial() ? 22 : 15, fontMetrics().height()));
                valueFont.setWeight(QFont::DemiBold);
                p.setFont(valueFont);
                p.setPen(Prism::light() ? QColor(11, 39, 83) : QColor(236, 238, 243));
                p.drawText(QRect(origin, mid, available, line + 4), Qt::AlignVCenter,
                    p.fontMetrics().elidedText(value, Qt::ElideRight, available));
                const int pad = std::max(102, p.fontMetrics().horizontalAdvance(value) + 18);
                if (index < 2 && available > pad + 45 && !m_points.empty())
                {
                    qint64 peak = 0;
                    for (auto it = m_points.crbegin(); it != m_points.crend() && it->time >= last.time - 60000; ++it)
                        peak = std::max(peak, index ? it->up : it->down);
                    if (peak == 0)
                        return;
                    const QRectF box(origin + pad, mid - 12, available - pad, 24);
                    p.setPen(QPen(alpha(ink, 50), 1, Qt::DotLine));
                    p.drawLine(box.bottomLeft(), box.bottomRight());
                    graph(p, box, 60, peak, index == 1, ink);
                }
            };
            metric(0, u"downloading"_s, tr("Download"), rate(last.down), violet);
            metric(1, u"upload"_s, tr("Upload"), rate(last.up), mint);
            metric(2, u"prism-drive"_s, tr("Free space"), freeSpace(), QColor(200, 219, 254));
            metric(3, u"peers"_s, tr("Peers"), QString::number(m_peers), QColor(198, 218, 252));

            if (!m_history->isVisible())
                return;
            const auto box = plot();
            const auto from = last.time - m_range * 1000;
            qint64 peakDown = 0;
            qint64 peakUp = 0;
            for (auto it = m_points.crbegin(); it != m_points.crend() && it->time >= from; ++it)
            {
                peakDown = std::max(peakDown, it->down);
                peakUp = std::max(peakUp, it->up);
            }
            const qint64 peak = std::max<qint64>({1, peakDown, peakUp});
            p.setFont(font());
            for (int i = 0; i <= 3; ++i)
            {
                const qreal y = box.top() + box.height() * i / 3;
                p.setPen(Prism::light() ? QColor(53, 114, 197, 44) : QColor(182, 207, 250, 38));
                p.drawLine(QPointF(box.left(), y), QPointF(box.right(), y));
            }
            graph(p, box, m_range, peak, false, violet);
            graph(p, box, m_range, peak, true, mint);
            p.setPen(Prism::light() ? QColor(49, 78, 119) : QColor(162, 177, 211));
            p.drawText(QRect(22, height() - 28, width() - 44, 20), Qt::AlignVCenter, tr("%1 min ago").arg(m_range / 60));
            p.drawText(QRect(22, height() - 28, width() - 44, 20), Qt::AlignRight | Qt::AlignVCenter, tr("Now"));
            QString caption = tr("Peaks     ↓  %1      ↑  %2").arg(rate(peakDown), rate(peakUp));
            if (m_cursor >= 0)
            {
                const qint64 chosen = from + qRound64((m_cursor - box.left()) * (m_range * 1000) / box.width());
                auto it = std::lower_bound(m_points.begin(), m_points.end(), chosen,
                    [](const Point &a, qint64 t) { return a.time < t; });
                if (it == m_points.end())
                    it = std::prev(it);
                if (it != m_points.begin() && (it->time - chosen > chosen - std::prev(it)->time))
                    --it;
                if (chosen >= m_points.front().time)
                {
                    const qreal x = box.left() + (it->time - from) * box.width() / (m_range * 1000);
                    p.setPen(Prism::light() ? QColor(13, 88, 188, 170) : QColor(222, 235, 255, 165));
                    p.drawLine(QPointF(x, box.top()), QPointF(x, box.bottom()));
                    caption = tr("%1 s ago     ↓  %2      ↑  %3").arg((last.time - it->time) / 1000)
                        .arg(rate(it->down), rate(it->up));
                }
                else
                    caption = tr("No sample recorded");
            }
            const int room = std::max(10, width() - 230);
            p.setPen(Prism::light() ? QColor(17, 43, 81) : QColor(236, 243, 255));
            p.drawText(QRect(22, mid * 2, room, 30), Qt::AlignVCenter, p.fontMetrics().elidedText(caption, Qt::ElideRight, room));
        }

        QWidget *m_header = nullptr;
        QWidget *m_history = nullptr;
        QElapsedTimer m_clock;
        std::deque<Point> m_points;
        qint64 m_space = -1;
        qint64 m_peers = 0;
        int m_range = 60;
        int m_cursor = -1;
    };

}


bool StatusDelegate::helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &opt, const QModelIndex &index)
{
    if (event->type() == QEvent::ToolTip)
    {
        QToolTip::showText(event->globalPos(), index.data().toString(), view);
        return true;
    }
    return QStyledItemDelegate::helpEvent(event, view, opt, index);
}

QString Prism::scheme()
{
    // Resolve once per process so changing the next launch never mixes palettes.
    static const QString active = []
    {
        if (Preferences::instance()->useCustomUITheme())
            return QString();
        const auto name = SettingsStorage::instance()->loadValue<QString>(STYLE_KEY, u"Glacier"_s);
        if ((name == u"Glacier") || (name == u"Orbit") || (name == u"Violet") || (name == u"Azure") || (name == u"Crimson"))
            return name;
        return QString();
    }();
    return active;
}

bool Prism::light()
{
    return scheme() == u"Glacier";
}

bool Prism::spatial()
{
    return light() || (scheme() == u"Orbit");
}

void Prism::addBackdrop(QWidget *widget)
{
    new Sky(widget);
}

bool Prism::enabled()
{
    return !scheme().isEmpty();
}

QSplitter *Prism::createSplitter(QWidget *parent)
{
    if (!enabled())
        return new QSplitter(Qt::Horizontal, parent);

    auto *splitter = new GlassSplitter(Qt::Horizontal, parent);
    splitter->setHandleWidth(spatial() ? 14 : 7);
    return splitter;
}

void Prism::installMenu(QMenu *view)
{
    if (Preferences::instance()->useCustomUITheme())
        return;

    auto *menu = view->addMenu(QCoreApplication::translate("Prism", "Appearance (next launch)"));
    menu->setObjectName(u"prismAppearance"_s);
    auto *group = new QActionGroup(menu);
    for (const QString &name : {u"Glacier"_s, u"Orbit"_s, u"Violet"_s, u"Azure"_s, u"Crimson"_s, u"Classic"_s})
    {
        auto *action = menu->addAction(name);
        group->addAction(action);
        QPixmap dot(18, 18);
        dot.fill(Qt::transparent);
        {
            QPainter pen(&dot);
            pen.setRenderHint(QPainter::Antialiasing);
            pen.setPen(QColor(248, 249, 255, 160));
            pen.setBrush(name == u"Glacier" ? QColor(127, 198, 255) : name == u"Orbit" ? QColor(27, 79, 169)
                : name == u"Violet" ? QColor(157, 103, 255) : name == u"Azure" ? QColor(59, 137, 255)
                : name == u"Crimson" ? QColor(243, 76, 100) : QColor(148, 155, 177));
            pen.drawEllipse(2, 2, 14, 14);
        }
        action->setIcon(dot);
        action->setCheckable(true);
        action->setChecked((scheme() == name) || (!enabled() && (name == u"Classic")));
        QObject::connect(action, &QAction::triggered, menu, [name]
        {
            SettingsStorage::instance()->storeValue(STYLE_KEY, name);
        });
    }
}

void Prism::styleAddButton(QToolBar *toolbar, QAction *action)
{
    if (auto *add = qobject_cast<QToolButton *>(toolbar->widgetForAction(action)))
    {
        add->setObjectName(u"prismAdd"_s);
        add->setCursor(Qt::PointingHandCursor);
        add->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        add->setText(QCoreApplication::translate("Prism", "Add torrent"));
        add->style()->unpolish(add);
        add->style()->polish(add);
    }
}

QWidget *Prism::transferPane(QSplitter *details, QMenu *view)
{
    if (auto *table = qobject_cast<QAbstractItemView *>(details->widget(0)))
        new EmptyQueue(table);

    auto *pane = new QWidget;
    auto *layout = new QVBoxLayout(pane);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(spatial() ? 13 : 0);
    auto *meters = new Meters(pane);
    layout->addWidget(meters);
    layout->addWidget(details, 1);
    if (auto *table = qobject_cast<QAbstractItemView *>(details->widget(0)))
        layout->addWidget(new SelectionSummary(table, pane));
    auto *toggle = view->addAction(QCoreApplication::translate("Prism", "Transfer overview"));
    toggle->setCheckable(true);
    toggle->setChecked(SettingsStorage::instance()->loadValue<bool>(METER_KEY, true));
    meters->setVisible(toggle->isChecked());
    QObject::connect(toggle, &QAction::toggled, meters, [meters](const bool checked)
    {
        meters->setVisible(checked);
        SettingsStorage::instance()->storeValue(METER_KEY, checked);
    });
    return pane;
}

QWidget *Prism::compactFilters(QListWidget *list, QWidget *scroll, QWidget *sidebar)
{
    return new CompactFilters(list, scroll, sidebar);
}

QWidget *Prism::sidebarHeader(QWidget *sidebar)
{
    return new Brand(sidebar);
}

void Prism::styleStatusList(QListWidget *list)
{
    list->setMouseTracking(true);
    list->setItemDelegate(new StatusDelegate(list));
    list->setCursor(Qt::PointingHandCursor);
}

void Prism::drawProgress(QPainter *p, const QStyleOptionViewItem &opt, const QString &text,
                         qreal progress, const QColor &overrideColor)
{
    p->save();
    p->setClipRect(opt.rect);
    p->setRenderHint(QPainter::Antialiasing);
    const auto *style = opt.widget ? opt.widget->style() : QApplication::style();
    style->drawPrimitive(QStyle::PE_PanelItemViewItem, &opt, p, opt.widget);
    const QRect box = opt.rect.adjusted(7, 2, -7, -2);
    const bool selected = opt.state.testFlag(QStyle::State_Selected);
    const QColor bar = overrideColor.isValid() ? overrideColor
        : light() ? (progress >= 100 ? QColor(0, 144, 130) : accent())
        : !opt.state.testFlag(QStyle::State_Enabled) ? QColor(157, 172, 203)
        : (progress >= 100) ? QColor(88, 221, 185) : accent();
    p->setPen(light() ? QColor(19, 46, 89) : selected ? QColor(Qt::white) : QColor(227, 232, 248));
    const int labelWidth = std::max(p->fontMetrics().horizontalAdvance(u"100.0%"_s),
        p->fontMetrics().horizontalAdvance(text)) + 3;
    const auto visual = [&](const QRect &r) { return QStyle::visualRect(opt.direction, box, r); };
    const bool hasTrack = box.width() >= labelWidth + 34;
    const QRect label = hasTrack ? QRect(box.right() - labelWidth + 1, box.top(), labelWidth, box.height()) : box;
    p->drawText(visual(label), Qt::AlignVCenter | Qt::AlignTrailing,
        p->fontMetrics().elidedText(text, Qt::ElideRight, label.width()));
    if (hasTrack)
    {
        const QRect track(box.x(), box.center().y() - 2, box.width() - labelWidth - 8, 5);
        p->setPen(Qt::NoPen);
        p->setBrush(light() ? QColor(63, 118, 178, 48) : QColor(151, 164, 190, 55));
        p->drawRoundedRect(visual(track), 1.5, 1.5);
        if (progress > 0)
        {
            QRect fill(track);
            fill.setWidth(std::max(1, qRound(track.width() * std::clamp(progress, 0.0, 100.0) / 100)));
            if (spatial())
            {
                QLinearGradient tone(visual(track).topLeft(), visual(track).topRight());
                tone.setColorAt(0, bar);
                tone.setColorAt(1, bar.lighter(145));
                p->setBrush(tone);
            }
            else
                p->setBrush(bar);
            p->drawRoundedRect(visual(fill), 2.5, 2.5);
        }
    }
    p->restore();
}
