// SPDX-License-Identifier: GPL-2.0-or-later
#include "prism.h"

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

    class LightSeam final : public QSplitterHandle
    {
    public:
        using QSplitterHandle::QSplitterHandle;

    private:
        void paintEvent(QPaintEvent *) override
        {
            QPainter p(this);
            const QColor light = accent();
            QLinearGradient seam(0, 0, 0, height());
            seam.setColorAt(0, alpha(light, 0));
            seam.setColorAt(0.18, alpha(light, 120));
            seam.setColorAt(0.33, alpha(light, 250));
            seam.setColorAt(0.49, alpha(light, 110));
            seam.setColorAt(0.90, alpha(light, 0));
            p.setOpacity(underMouse() ? 1.0 : 0.90);
            p.fillRect(width()/2 - 1, 0, 2, height(), seam);
            p.setOpacity(0.23);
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
            return {QStyledItemDelegate::sizeHint(option, index).width(), option.fontMetrics.height() + 18};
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
            if (selected || focused)
            {
                const QColor base = opt.palette.highlight().color();
                const qreal phase = m_light.state() == QAbstractAnimation::Running ? m_light.currentValue().toReal() : 1;
                for (int i = 4; i > 0; --i)
                {
                    p->setPen(alpha(ink, (5 - i) * 16));
                    p->drawRoundedRect(frame.adjusted(-i, -i, i, i), 7 + i, 7 + i);
                }
                QLinearGradient fill(frame.topLeft(), frame.bottomRight());
                fill.setColorAt(0, base.lighter(140 + qRound(70 * (1 - phase))));
                fill.setColorAt(1, base.darker(168));
                p->setBrush(fill);
                p->setPen(focused ? QColor(Qt::white) : ink.lighter(108));
                p->drawRoundedRect(frame, 7, 7);
                glow(*p, frame, QPointF(frame.left() + frame.width() * phase, frame.center().y()), alpha(ink, 123), 36);
                glow(*p, frame, QPointF(frame.left(), frame.center().y()), alpha(ink, 108), 38);
                p->fillRect(opt.rect.left(), frame.top() + 4, 2, frame.height() - 7, ink);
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
            index.data(Qt::DecorationRole).value<QIcon>().paint(p, logical(iconRect));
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
                    p->setBrush(alpha(ink, selected ? 60 : 20));
                    p->setPen(Qt::NoPen);
                    p->drawRoundedRect(logical(badge), 6, 6);
                    p->setPen(selected ? QColor(Qt::white) : QColor(173, 184, 211));
                    p->drawText(logical(badge), Qt::AlignCenter, count);
                    text.adjust(0, 0, -width - 5, 0);
                }
                p->setPen(selected ? QColor(Qt::white) : QColor(211, 219, 240));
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
            setFixedHeight(std::max(51, fontMetrics().height() + 25));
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
            const QRect bubble(x, y, 32, 32);
            glow(p, rect(), bubble.center(), alpha(accent(), 85), 30);
            QLinearGradient g(bubble.topLeft(), bubble.bottomRight());
            g.setColorAt(0, accent());
            g.setColorAt(1, palette().highlight().color());
            p.setBrush(g);
            p.setPen(alpha(accent(), 205));
            p.drawRoundedRect(bubble, 11, 11);
            p.setPen(Qt::white);
            auto f = font();
            f.setPixelSize(18);
            f.setWeight(QFont::DemiBold);
            p.setFont(f);
            p.drawText(bubble, Qt::AlignCenter, u"qb"_s);
            if (!small)
            {
                f.setPixelSize(17);
                p.setFont(f);
                p.drawText(rect().adjusted(52, 0, -25, 0), Qt::AlignVCenter | Qt::AlignLeft, u"qBittorrent"_s);
                p.setBrush(Qt::NoBrush);
                p.setPen(underMouse() ? accent() : QColor(152, 166, 198));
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
                glow(p, rect(), origin, alpha(ink, 51), 106);
                p.save();
                p.translate(origin);
                for (const int offset : {-1, 1, 0})
                {
                    p.save();
                    p.translate(offset * 21, offset ? 5 : 0);
                    p.rotate(15 * offset);
                    QLinearGradient face(-22, -24, 22, 24);
                    face.setColorAt(0, alpha(ink, offset ? 95 : 238));
                    face.setColorAt(1, alpha(palette().highlight().color(), offset ? 80 : 247));
                    p.setBrush(face);
                    p.setPen(alpha(ink, offset ? 91 : 254));
                    p.drawRoundedRect(QRectF(-23, -25, 46, 50), 11, 11);
                    p.restore();
                }
                p.setPen(QPen(Qt::white, 2.4, Qt::SolidLine, Qt::RoundCap));
                p.drawLine(0, -12, 0, 5);
                p.drawLine(-7, -2, 0, 5);
                p.drawLine(7, -2, 0, 5);
                p.drawLine(-10, 12, 10, 12);
                p.restore();
            }
            QFont title = font();
            title.setPointSizeF(qMax(11.0, fontInfo().pointSizeF() + 2.0));
            title.setWeight(QFont::DemiBold);
            p.setFont(title);
            p.setPen(QColor(235, 237, 255));
            p.drawText(QRect(4, y - 10, width() - 8, 28), Qt::AlignCenter,
                empty ? tr("No torrents yet") : tr("No matching torrents"));
            p.setFont(font());
            p.setPen(QColor(166, 178, 202));
            if (height() > 85)
                p.drawText(QRect(15, y + 21, width() - 30, 50), Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap,
                    empty ? tr("Drop a .torrent file here or use Ctrl+Shift+O for a magnet link.")
                          : tr("Try another filter or clear your search."));
        }
    };

    class Meters final : public QWidget
    {
    public:
        explicit Meters(QWidget *parent) : QWidget(parent)
        {
            setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            setMouseTracking(true);
            m_clock.start();
            auto *layout = new QVBoxLayout(this);
            layout->setContentsMargins(14, 0, 12, 0);
            layout->setSpacing(0);
            m_header = new QWidget(this);
            m_header->setFixedHeight(std::max(88, fontMetrics().height() * 4 + 18));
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
            connect(group, &QButtonGroup::idClicked, this, [this](int seconds)
            {
                m_range = seconds;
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
            const QRectF panel = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
            QPainterPath clip;
            clip.addRoundedRect(panel, 15, 15);
            p.setClipPath(clip);
            const QColor violet = accent();
            const QColor mint(97, 234, 204);
            QLinearGradient base(0, 0, width(), height());
            base.setColorAt(0, QColor(29, 29, 56));
            base.setColorAt(0.45, QColor(15, 21, 37));
            base.setColorAt(1, QColor(25, 35, 54));
            p.fillPath(clip, base);
            glow(p, panel, {0, m_header->height() * 1.32}, alpha(palette().highlight().color(), 195),
                width() * 0.31);
            glow(p, panel, {width() * 0.86, -30.0}, QColor(150, 194, 239, 56), width() * 0.22);
            QLinearGradient beam(width() * 0.70, -20, width() * 0.9, width() * 0.10);
            beam.setColorAt(0, QColor(199, 225, 255, 0));
            beam.setColorAt(0.56, QColor(199, 225, 255, 30));
            beam.setColorAt(0.71, QColor(199, 225, 255, 7));
            beam.setColorAt(0.89, QColor(199, 225, 255, 20));
            beam.setColorAt(1, QColor(199, 225, 255, 0));
            p.fillPath(clip, beam);
            p.setPen(QColor(187, 205, 248, 82));
            p.drawPath(clip);

            const int n = width() >= 975 ? 4 : width() >= 690 ? 3 : 2;
            const int remaining = width() - 48;
            const int large = n == 4 ? remaining * 31 / 100 : n == 3 ? remaining * 36 / 100 : remaining / 2;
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
                const int margin = w < 160 ? 10 : 20;
                const int available = w - 2 * margin;
                if (index)
                {
                    p.setPen(QColor(175, 202, 249, 44));
                    p.drawLine(x, 19, x, mid * 2 - 19);
                }
                p.setFont(font());
                p.setPen(ink);
                UIThemeManager::instance()->getIcon(id).paint(&p, QRect(x + margin, mid - 27, 16, 16));
                p.drawText(QRect(x + margin + 22, mid - 33, available - 22, 28), Qt::AlignVCenter,
                    p.fontMetrics().elidedText(caption, Qt::ElideRight, available - 22));
                auto valueFont = font();
                valueFont.setPixelSize(std::clamp(w / 8, 15, 23));
                valueFont.setWeight(QFont::DemiBold);
                p.setFont(valueFont);
                p.setPen(QColor(245, 247, 255));
                p.drawText(QRect(x + margin, mid - 5, available, 37), Qt::AlignVCenter,
                    p.fontMetrics().elidedText(value, Qt::ElideRight, available));
                const int pad = std::max(92, p.fontMetrics().horizontalAdvance(value) + 18);
                if (index < 2 && available > pad + 45)
                {
                    qint64 peak = 1;
                    for (auto it = m_points.crbegin(); it != m_points.crend() && it->time >= last.time - 60000; ++it)
                        peak = std::max(peak, index ? it->up : it->down);
                    const QRectF box(x + margin + pad, mid - 18, available - pad, 36);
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
            qint64 peak = 1;
            for (const auto &point : m_points)
                if (point.time >= from)
                    peak = std::max({peak, point.down, point.up});
            p.setFont(font());
            for (int i = 0; i <= 3; ++i)
            {
                const qreal y = box.top() + box.height() * i / 3;
                p.setPen(QColor(182, 207, 250, 38));
                p.drawLine(QPointF(box.left(), y), QPointF(box.right(), y));
            }
            graph(p, box, m_range, peak, false, violet);
            graph(p, box, m_range, peak, true, mint);
            p.setPen(QColor(162, 177, 211));
            p.drawText(QRect(22, height() - 28, width() - 44, 20), Qt::AlignVCenter, tr("%1 min ago").arg(m_range / 60));
            p.drawText(QRect(22, height() - 28, width() - 44, 20), Qt::AlignRight | Qt::AlignVCenter, tr("Now"));
            QString caption = tr("Session speed history");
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
                    p.setPen(QColor(222, 235, 255, 165));
                    p.drawLine(QPointF(x, box.top()), QPointF(x, box.bottom()));
                    caption = tr("%1 s ago     ↓  %2      ↑  %3").arg((last.time - it->time) / 1000)
                        .arg(rate(it->down), rate(it->up));
                }
                else
                    caption = tr("No sample recorded");
            }
            const int room = std::max(10, width() - 230);
            p.setPen(QColor(236, 243, 255));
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
        const auto name = SettingsStorage::instance()->loadValue<QString>(STYLE_KEY, u"Violet"_s);
        if ((name == u"Violet") || (name == u"Azure") || (name == u"Crimson"))
            return name;
        return QString();
    }();
    return active;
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
    splitter->setHandleWidth(7);
    return splitter;
}

void Prism::installMenu(QMenu *view)
{
    if (Preferences::instance()->useCustomUITheme())
        return;

    auto *menu = view->addMenu(QCoreApplication::translate("Prism", "Appearance (next launch)"));
    menu->setObjectName(u"prismAppearance"_s);
    auto *group = new QActionGroup(menu);
    for (const QString &name : {u"Violet"_s, u"Azure"_s, u"Crimson"_s, u"Classic"_s})
    {
        auto *action = menu->addAction(name);
        group->addAction(action);
        QPixmap dot(18, 18);
        dot.fill(Qt::transparent);
        {
            QPainter pen(&dot);
            pen.setRenderHint(QPainter::Antialiasing);
            pen.setPen(QColor(248, 249, 255, 160));
            pen.setBrush(name == u"Violet" ? QColor(157, 103, 255) : name == u"Azure" ? QColor(59, 137, 255)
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
    layout->setSpacing(8);
    auto *meters = new Meters(pane);
    layout->addWidget(meters);
    layout->addWidget(details, 1);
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
        : !opt.state.testFlag(QStyle::State_Enabled) ? QColor(157, 172, 203)
        : (progress >= 100) ? QColor(88, 221, 185) : accent();
    p->setPen(selected ? QColor(Qt::white) : QColor(227, 232, 248));
    p->drawText(box.adjusted(0, 0, 0, -7), Qt::AlignCenter, text);
    const QRectF track(box.x(), box.bottom() - 6, box.width(), 4);
    if (box.width() > 0)
    {
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(142, 160, 201, 54));
        p->drawRoundedRect(track, 2, 2);
        QRectF fill = track;
        fill.setWidth(track.width() * std::clamp(progress, 0.0, 100.0) / 100.0);
        if (opt.direction == Qt::RightToLeft)
            fill.moveRight(track.right());
        QLinearGradient g(fill.topLeft(), fill.topRight());
        g.setColorAt(0, bar.darker(146));
        g.setColorAt(1, bar);
        p->setBrush(g);
        if (progress > 0)
        {
            if (fill.width() < 1.5)
            {
                if (opt.direction == Qt::RightToLeft)
                    fill.setLeft(track.right() - 1.5);
                else
                    fill.setWidth(1.5);
            }
            p->drawRoundedRect(fill, 2, 2);
        }
    }
    p->restore();
}
