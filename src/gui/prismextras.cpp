// SPDX-License-Identifier: GPL-2.0-or-later
#include "prismextras.h"

#include <algorithm>
#include <cmath>
#include <QTextDocument>
#include <QApplication>
#include <QBoxLayout>
#include <QCheckBox>
#include <QButtonGroup>
#include <QDialog>
#include <QSortFilterProxyModel>
#include <QStyledItemDelegate>
#include "transferlistmodel.h"
#include <QCompleter>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QStackedWidget>
#include <QStandardItemModel>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QWindow>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <dwmapi.h>
#include <QLibrary>
#endif

#include "base/bittorrent/torrent.h"
#include "base/path.h"
#include "base/settingsstorage.h"
#include "base/utils/misc.h"
#include "base/utils/string.h"
#include "prism.h"
#include "uithememanager.h"

using namespace Qt::Literals::StringLiterals;
namespace
{
    const QString MOTION_KEY = u"Appearance/PrismMotion"_s;
    bool &motionPreference()
    {
        static bool enabled = SettingsStorage::instance()->loadValue<bool>(MOTION_KEY, true);
        return enabled;
    }

    QIcon icon(const QString &id)
    {
        return UIThemeManager::instance()->getIcon(id);
    }

    QString plainCaption(QString name)
    {
        return name.remove(u'&').simplified();
    }

    class IncomingName final : public QLabel
    {
    public:
        using QLabel::QLabel;

        void setName(const QString &text)
        {
            m_fullName = text;
            setToolTip(Qt::convertFromPlainText(text));
            updateCaption();
        }

    private:
        void resizeEvent(QResizeEvent *event) override
        {
            QLabel::resizeEvent(event);
            updateCaption();
        }
        void updateCaption()
        {
            const int room = std::max(0, contentsRect().width() - 2 * margin());
            setText(fontMetrics().elidedText(m_fullName, Qt::ElideMiddle, room));
        }
        QString m_fullName;
    };

    class WindowDecoration final : public QObject
    {
    public:
        explicit WindowDecoration(QWidget *window) : QObject(window)
        {
            window->installEventFilter(this);
        }
        bool eventFilter(QObject *obj, QEvent *event) override
        {
#ifdef Q_OS_WIN
            if (event->type() == QEvent::Show)
            {
                auto *window = static_cast<QWidget *>(obj);
                if (!window->isWindow() || !window->windowHandle())
                    return false;
                using SetAttribute = HRESULT (WINAPI *)(HWND, DWORD, LPCVOID, DWORD);
                static const auto apply = reinterpret_cast<SetAttribute>(
                    QLibrary::resolve(u"dwmapi"_s, "DwmSetWindowAttribute"));
                if (!apply)
                    return false;
                const auto hwnd = reinterpret_cast<HWND>(window->winId());
                const BOOL dark = Prism::light() ? FALSE : TRUE;
                const DWORD backdrop = DWMSBT_MAINWINDOW;
                const QColor tone = window->palette().color(QPalette::Highlight).darker(155);
                const COLORREF edge = RGB(tone.red(), tone.green(), tone.blue());
                apply(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
                apply(hwnd, DWMWA_BORDER_COLOR, &edge, sizeof(edge));
                if (FAILED(apply(hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &backdrop, sizeof(backdrop))))
                {
                    const COLORREF caption = Prism::light() ? RGB(224, 240, 255) : RGB(12, 15, 26);
                    apply(hwnd, DWMWA_CAPTION_COLOR, &caption, sizeof(caption));
                }
            }
#else
            Q_UNUSED(obj)
            Q_UNUSED(event)
#endif
            return false;
        }
    };
}

bool Prism::motion()
{
    return motionPreference();
}

void Prism::decorateWindow(QWidget *window)
{
#ifdef Q_OS_WIN
    new WindowDecoration(window);
#else
    Q_UNUSED(window)
#endif
}

void Prism::setupTools(QToolBar *tools, QMenu *view, QAction *options, QAction *lock)
{
    decorateWindow(tools->window());
    auto *queue = new QToolButton(tools);
    queue->setIcon(icon(u"prism-queue"_s));
    queue->setToolTip(QObject::tr("Queue priority"));
    queue->setAccessibleName(queue->toolTip());
    queue->setPopupMode(QToolButton::InstantPopup);
    auto *priority = new QMenu(queue);
    const auto actions = tools->actions();
    QAction *anchor = nullptr;
    for (auto *a : actions)
    {
        if (!a->objectName().endsWith(u"QueuePos"_s))
            continue;
        if (!anchor)
            anchor = tools->insertWidget(a, queue);
        priority->addAction(a);
        tools->removeAction(a);
    }
    queue->setMenu(priority);
    const auto updateQueue = [queue, priority, anchor]
    {
        if (!anchor)
            return;
        const auto entries = priority->actions();
        anchor->setVisible(std::any_of(entries.cbegin(), entries.cend(),
            [](const QAction *a) { return a->isVisible(); }));
    };
    for (auto *action : priority->actions())
        QObject::connect(action, &QAction::changed, queue, updateQueue);
    updateQueue();

    auto *motionAction = view->addAction(QObject::tr("Interface animations"));
    motionAction->setCheckable(true);
    motionAction->setChecked(motion());
    QObject::connect(motionAction, &QAction::toggled, tools, [](const bool checked)
    {
        motionPreference() = checked;
        SettingsStorage::instance()->storeValue(MOTION_KEY, checked);
    });

    // Keep the original actions, shortcuts and menu visibility in sync.
    if (auto *appearance = view->findChild<QMenu *>(u"prismAppearance"_s))
    {
        auto *palette = new QToolButton(tools);
        palette->setIcon(icon(u"prism-palette"_s));
        palette->setToolTip(appearance->title());
        palette->setAccessibleName(appearance->title());
        palette->setPopupMode(QToolButton::InstantPopup);
        palette->setMenu(appearance);
        tools->insertWidget(options, palette);
    }
    if (lock->isVisible())
        tools->insertSeparator(lock);
}

Prism::Inspector::Inspector(QWidget *parent)
    : QWidget(parent)
{
    setFixedHeight(std::max(96, fontMetrics().height() * 4 + 26));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    refresh(nullptr);
}

void Prism::Inspector::refresh(const BitTorrent::Torrent *torrent)
{
    m_name = torrent ? torrent->name() : QString();
    m_path = torrent ? torrent->savePath().toString() : QString();
    m_progress = torrent ? std::clamp(torrent->progress(), 0.0, 1.0) : 0.0;
    if (torrent)
    {
        m_size = tr("%1 of %2").arg(Utils::Misc::friendlyUnit(torrent->completedSize()),
            Utils::Misc::friendlyUnit(torrent->wantedSize()));
        m_values = {Utils::Misc::friendlyUnit(torrent->downloadPayloadRate(), true),
            Utils::Misc::friendlyUnit(torrent->uploadPayloadRate(), true),
            QString::number(torrent->connectionsCount()),
            torrent->realRatio() >= BitTorrent::Torrent::MAX_RATIO
                ? u"∞"_s : Utils::String::fromDouble(torrent->realRatio(), 2)};
    }
    setToolTip(m_name.isEmpty() ? QString() : Qt::convertFromPlainText(m_name + u'\n' + m_path));
    setAccessibleName(torrent ? tr("%1, %2, %3% complete, download %4, upload %5, connections %6, ratio %7")
        .arg(m_name, m_size, Utils::String::fromDouble(std::floor(m_progress * 1000) / 10, 1),
            m_values[0], m_values[1], m_values[2], m_values[3]) : tr("Select a torrent"));
    update();
}

void Prism::Inspector::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QColor ink = palette().color(QPalette::Link);
    const QColor quiet = light() ? QColor(60, 83, 116) : QColor(169, 175, 188);
    const QColor bright = light() ? QColor(15, 44, 83) : QColor(234, 236, 241);
    if (!spatial())
    {
        p.fillRect(rect(), QColor(21, 24, 30));
        p.fillRect(0, 0, width(), 1, QColor(50, 54, 64));
    }
    if (m_name.isEmpty())
    {
        p.setPen(quiet);
        p.drawText(rect(), Qt::AlignCenter, tr("Select a torrent to see its details"));
        return;
    }

    const auto visual = [this](const QRect &r) { return QStyle::visualRect(layoutDirection(), rect(), r); };
    const auto label = [&](const QRect &box, const QString &text, const QColor &color, bool heading = false)
    {
        auto face = font();
        if (heading)
        {
            face.setPixelSize(std::max(15, fontMetrics().height()));
            face.setWeight(QFont::DemiBold);
        }
        p.setFont(face);
        p.setPen(color);
        p.drawText(visual(box), Qt::AlignLeading | Qt::AlignVCenter,
            p.fontMetrics().elidedText(text, Qt::ElideMiddle, box.width()));
    };
    const int line = fontMetrics().height() + 8;
    const int mid = height() / 2;
    const int columns = width() >= 900 ? 2 : width() >= 590 ? 1 : 0;
    const int field = columns ? std::min(width() / (columns + 2), 260) : 0;
    const int split = width() - field * columns;
    const int left = 16;
    label({left, mid - line * 3 / 2, split - 2 * left, line}, m_name, bright, true);
    label({left, mid - line / 2, split - 2 * left, line}, m_size, quiet);
    icon(u"directory"_s).paint(&p, visual({left, mid + line - 8, 16, 16}));
    label({left + 24, mid + line / 2, split - 2 * left - 24, line}, m_path, quiet);
    const std::array<QString, 4> titles {tr("Download"), tr("Upload"), tr("Connections"), tr("Ratio")};
    for (int col = 0; col < columns; ++col)
    {
        const int x = split + field * col;
        p.fillRect(visual({x, mid - line, 1, line * 2}), spatial() ? QColor(123, 163, 210, 95) : QColor(54, 58, 67));
        const int gap = 18;
        const int room = field - 2 * gap;
        const int cap = std::min(room / 2, std::max(fontMetrics().horizontalAdvance(titles[2 * col]),
            fontMetrics().horizontalAdvance(titles[2 * col + 1])) + 10);
        for (int row = 0; row < 2; ++row)
        {
            const int i = col * 2 + row;
            const int y = mid - line + row * line;
            const QColor color = (i == 0) ? ink : ((i == 1) ? (light() ? QColor(0, 108, 103) : QColor(108, 215, 189)) : bright);
            label({x + gap, y, cap - 6, line}, titles[i], quiet);
            label({x + gap + cap, y, room - cap, line}, m_values[i], color);
        }
    }
}

void Prism::setupSettings(QBoxLayout *layout, QListWidget *pages, QStackedWidget *stack)
{
    auto *window = pages->window();
    decorateWindow(window);
    auto *header = new QWidget(window);
    header->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    header->setObjectName(u"prismHeader"_s);
    header->setAttribute(Qt::WA_StyledBackground);
    auto *row = new QHBoxLayout(header);
    row->setContentsMargins(16, 11, 12, 11);
    auto *title = new QLabel(header);
    title->setObjectName(u"prismTitle"_s);
    auto *finder = new QLineEdit(header);
    finder->setObjectName(u"prismFindSetting"_s);
    finder->setPlaceholderText(QObject::tr("Find a setting    Ctrl+F"));
    finder->addAction(icon(u"edit-find"_s), QLineEdit::LeadingPosition);
    finder->setClearButtonEnabled(true);
    finder->setMinimumWidth(255);
    finder->setAccessibleName(QObject::tr("Find a setting"));
    auto *shortcut = new QShortcut(QKeySequence::Find, header);
    QObject::connect(shortcut, &QShortcut::activated, finder, [finder]
    {
        finder->setFocus();
        finder->selectAll();
    });
    row->addWidget(title);
    row->addStretch();
    row->addWidget(finder);
    layout->insertWidget(0, header);
    auto *model = new QStandardItemModel(finder);
    QList<QPair<int, QPointer<QWidget>>> targets;
    for (int i = 0; i < std::min(stack->count(), pages->count()); ++i)
    {
        const auto *item = pages->item(i);
        if (item->isHidden())
            continue;
        const QString group = plainCaption(item->text());
        const auto add = [&](QWidget *widget, const QString &text)
        {
            auto *entry = new QStandardItem(item->icon(), text);
            entry->setData(targets.size(), Qt::UserRole);
            targets.append({i, widget});
            model->appendRow(entry);
        };
        add(stack->widget(i), group);
        const auto children = stack->widget(i)->findChildren<QWidget *>();
        for (auto *child : children)
        {
            QString text;
            if (const auto *check = qobject_cast<QCheckBox *>(child))
                text = check->text();
            else if (const auto *box = qobject_cast<QGroupBox *>(child))
                text = box->title();
            else if (const auto *label = qobject_cast<QLabel *>(child))
            {
                if (label->text().endsWith(u':'))
                    text = label->text().chopped(1);
            }
            text = plainCaption(text);
            if (!child->isHidden() && text.size() > 2 && text.size() < 95 && !text.contains(u'<'))
                add(child, group + u"   ›   "_s + text);
        }
    }
    auto *search = new QCompleter(model, finder);
    search->setFilterMode(Qt::MatchContains);
    search->setCaseSensitivity(Qt::CaseInsensitive);
    search->setMaxVisibleItems(10);
    search->popup()->setMinimumWidth(420);
    finder->setCompleter(search);
    QObject::connect(search, qOverload<const QModelIndex &>(&QCompleter::activated), finder,
        [targets, pages, finder](const QModelIndex &result)
    {
        const auto [page, target] = targets.value(result.data(Qt::UserRole).toInt());
        if (!target)
            return;
        pages->setCurrentRow(page);
        QTimer::singleShot(0, finder, [finder, target]
        {
            finder->clear();
            if (!target)
                return;
            for (auto *parent = target->parentWidget(); parent; parent = parent->parentWidget())
            {
                if (auto *area = qobject_cast<QScrollArea *>(parent))
                    area->ensureWidgetVisible(target, 16, 32);
            }
            if (target->focusPolicy() != Qt::NoFocus)
                target->setFocus();
            target->setProperty("prismMatch", true);
            target->style()->unpolish(target);
            target->style()->polish(target);
            target->update();
            QTimer::singleShot(1900, target, [target]
            {
                target->setProperty("prismMatch", false);
                target->style()->unpolish(target);
                target->style()->polish(target);
                target->update();
            });
        });
    });
    const auto setTitle = [title, pages](const int index)
    {
        if (auto *item = pages->item(index))
            title->setText(QObject::tr("Settings   /   %1").arg(plainCaption(item->text())));
    };
    QObject::connect(pages, &QListWidget::currentRowChanged, title, setTitle);
    setTitle(pages->currentRow());
}

void Prism::setupAddDialog(QBoxLayout *layout, QCheckBox *start, QPushButton *accept)
{
    auto *window = start->window();
    decorateWindow(window);
    auto *header = new QWidget(window);
    header->setAttribute(Qt::WA_StyledBackground);
    header->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    header->setObjectName(u"prismHeader"_s);
    auto *row = new QHBoxLayout(header);
    row->setContentsMargins(16, 12, 12, 12);
    auto *badge = new QLabel(header);
    badge->setPixmap(icon(u"prism-inbox"_s).pixmap(24, 24));
    row->addWidget(badge);
    auto *title = new QLabel(QObject::tr("Add torrent"), header);
    title->setObjectName(u"prismTitle"_s);
    row->addWidget(title);
    auto *name = new IncomingName(header);
    name->setTextFormat(Qt::PlainText);
    name->setObjectName(u"prismIncoming"_s);
    name->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    name->setMargin(6);
    name->setAlignment(Qt::AlignLeading | Qt::AlignVCenter);
    name->setName(window->windowTitle());
    QObject::connect(window, &QWidget::windowTitleChanged, name, &IncomingName::setName);
    row->addWidget(name, 1);
    auto *mode = new QLabel(header);
    mode->setObjectName(u"prismMode"_s);
    mode->setAlignment(Qt::AlignCenter);
    mode->setMinimumWidth(32 + std::max(mode->fontMetrics().horizontalAdvance(QObject::tr("Auto-start")),
        mode->fontMetrics().horizontalAdvance(QObject::tr("Add stopped"))));
    row->addWidget(mode);
    const auto sync = [mode, accept](bool active) { updateAddMode(mode, accept, active); };
    QObject::connect(start, &QCheckBox::toggled, header, sync);
    layout->insertWidget(0, header);
}

void Prism::updateAddMode(QLabel *mode, QPushButton *accept, bool active)
{
    mode->setText(active ? QObject::tr("Auto-start") : QObject::tr("Add stopped"));
    if (accept)
        accept->setText(active ? QObject::tr("Add torrent") : QObject::tr("Add stopped"));
}

// Search the visible transfer model. Selecting a row never mutates the filters
// or triggers a transfer command, even if the list changes under the dialog.
namespace
{
    class TransferSearch final : public QSortFilterProxyModel
    {
    public:
        using QSortFilterProxyModel::QSortFilterProxyModel;

        enum Scope { All, Incomplete, Complete, Problems };

        void setScope(Scope scope)
        {
            m_scope = scope;
            invalidateRowsFilter();
        }

        void setQuery(const QString &text)
        {
            const QStringList words = text.simplified().split(u' ', Qt::SkipEmptyParts);
            if (words == m_words)
                return;
            m_words = words;
            invalidateRowsFilter();
        }

    protected:
        bool filterAcceptsRow(const int row, const QModelIndex &parent) const override
        {
            if (m_scope == Problems)
            {
                using BitTorrent::TorrentState;
                const auto state = sourceModel()->index(row, TransferListModel::TR_STATUS, parent)
                    .data(TransferListModel::UnderlyingDataRole).value<TorrentState>();
                if (state != TorrentState::Error && state != TorrentState::MissingFiles)
                    return false;
            }
            else if (m_scope != All)
            {
                const auto progress = sourceModel()->index(row, TransferListModel::TR_PROGRESS, parent)
                    .data(TransferListModel::UnderlyingDataRole).toDouble();
                if ((progress >= 100) != (m_scope == Complete))
                    return false;
            }
            if (m_words.isEmpty())
                return true;
            const auto field = [&](int column)
            {
                return sourceModel()->index(row, column, parent).data().toString();
            };
            const QString name = field(TransferListModel::TR_NAME);
            QString metadata;
            for (const QString &word : m_words)
            {
                if (name.contains(word, Qt::CaseInsensitive))
                    continue;
                if (metadata.isNull())
                {
                    metadata = field(TransferListModel::TR_STATUS) + u' '
                        + field(TransferListModel::TR_CATEGORY) + u' ' + field(TransferListModel::TR_TAGS);
                }
                if (!metadata.contains(word, Qt::CaseInsensitive))
                    return false;
            }
            return true;
        }

    private:
        Scope m_scope = All;
        QStringList m_words;
    };

    class JumpItem final : public QStyledItemDelegate
    {
    public:
        using QStyledItemDelegate::QStyledItemDelegate;

        QSize sizeHint(const QStyleOptionViewItem &opt, const QModelIndex &) const override
        {
            return {160, std::max(56, 2 * opt.fontMetrics.height() + 20)};
        }
        void paint(QPainter *p, const QStyleOptionViewItem &opt, const QModelIndex &index) const override
        {
            p->save();
            p->setRenderHint(QPainter::Antialiasing);
            p->setClipRect(opt.rect);
            const bool selected = opt.state.testFlag(QStyle::State_Selected);
            auto highlight = opt.palette.highlight().color();
            highlight.setAlpha(Prism::light() ? (selected ? 38 : 19) : (selected ? 84 : 33));
            if (selected || opt.state.testFlag(QStyle::State_MouseOver))
            {
                p->setPen(Qt::NoPen);
                p->setBrush(highlight);
                if (Prism::spatial())
                    p->drawRoundedRect(opt.rect.adjusted(3, 1, -3, -1), 14, 14);
                else
                    p->drawRect(opt.rect);
            }
            const int mid = opt.rect.center().y();
            const int start = opt.rect.left();
            const auto logical = [&](const QRect &rect) { return QStyle::visualRect(opt.direction, opt.rect, rect); };
            const int w = std::max(0, opt.rect.width() - 158);
            index.data(Qt::DecorationRole).value<QIcon>().paint(p, logical({start + 18, mid - 10, 20, 20}));
            QFont title = opt.font;
            title.setWeight(QFont::DemiBold);
            p->setFont(title);
            p->setPen((Prism::light() ? QColor(16, 43, 85) : QColor(245, 247, 255)));
            const int h = opt.fontMetrics.height() + 4;
            p->drawText(logical({start + 52, mid - h, w, h}), Qt::AlignLeading | Qt::AlignVCenter,
                p->fontMetrics().elidedText(index.data().toString(), Qt::ElideMiddle, w));
            const auto field = [&](int column) { return index.siblingAtColumn(column).data().toString(); };
            p->setFont(opt.font);
            p->setPen((Prism::light() ? QColor(67, 89, 122) : QColor(180, 194, 218)));
            QStringList details {field(TransferListModel::TR_STATUS), field(TransferListModel::TR_SIZE),
                field(TransferListModel::TR_CATEGORY), field(TransferListModel::TR_TAGS)};
            details.removeAll(QString());
            p->drawText(logical({start + 52, mid, w, h}), Qt::AlignLeading | Qt::AlignVCenter,
                opt.fontMetrics.elidedText(details.join(u"   ·   "_s), Qt::ElideRight, w));
            p->setPen(opt.palette.link().color());
            const int right = opt.rect.right() - 90;
            p->drawText(logical({right, mid - h, 72, h}), Qt::AlignTrailing | Qt::AlignVCenter,
                field(TransferListModel::TR_PROGRESS));
            const double done = std::clamp(index.siblingAtColumn(TransferListModel::TR_PROGRESS)
                .data(TransferListModel::UnderlyingDataRole).toDouble(), 0.0, 100.0);
            p->setPen(Qt::NoPen);
            p->setBrush(QColor(153, 173, 209, 60));
            p->drawRoundedRect(logical({right, mid + 7, 72, 4}), 2, 2);
            if (done > 0)
            {
                p->setBrush(done >= 100 ? (Prism::light() ? QColor(0, 121, 125) : QColor(95, 231, 191)) : opt.palette.link().color());
                p->drawRoundedRect(logical({right, mid + 7, std::max(1, qRound(done * 0.72)), 4}), 2, 2);
            }
            p->restore();
        }
    };
}

void Prism::jumpToTransfer(QAbstractItemView *table)
{
    auto *popup = new QDialog(table->window());
    popup->setObjectName(u"prismJump"_s);
    popup->setAttribute(Qt::WA_DeleteOnClose);
    popup->setWindowTitle(QObject::tr("Jump to transfer"));
    decorateWindow(popup);
    auto *layout = new QVBoxLayout(popup);
    layout->setContentsMargins(14, 14, 14, 12);
    layout->setSpacing(10);
    auto *query = new QLineEdit(popup);
    query->setPlaceholderText(QObject::tr("Search by name, status, category or tag…"));
    query->setAccessibleName(QObject::tr("Transfer name"));
    query->setObjectName(u"prismJumpSearch"_s);
    query->setClearButtonEnabled(true);
    query->addAction(icon(u"edit-find"_s), QLineEdit::LeadingPosition);
    layout->addWidget(query);
    auto *scopes = new QButtonGroup(popup);
    auto *bar = new QHBoxLayout;
    bar->setSpacing(6);
    const QStringList labels {QObject::tr("All"), QObject::tr("Incomplete"), QObject::tr("Complete"), QObject::tr("Errors")};
    for (int i = 0; i < labels.size(); ++i)
    {
        auto *button = new QToolButton(popup);
        button->setText(labels.at(i));
        button->setCursor(Qt::PointingHandCursor);
        button->setCheckable(true);
        button->setChecked(i == 0);
        button->setMinimumWidth(68);
        scopes->addButton(button, i);
        bar->addWidget(button);
    }
    bar->addStretch();
    layout->addLayout(bar);
    auto *list = new QListView(popup);
    list->setMouseTracking(true);
    list->setEditTriggers(QListView::NoEditTriggers);
    list->setCursor(Qt::PointingHandCursor);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setUniformItemSizes(true);
    list->setVerticalScrollMode(QListView::ScrollPerPixel);
    list->setItemDelegate(new JumpItem(list));
    auto *model = new TransferSearch(popup);
    model->setSourceModel(table->model());
    list->setModel(model);
    list->setModelColumn(TransferListModel::TR_NAME);
    layout->addWidget(list);
    auto *hint = new QLabel(popup);
    hint->setObjectName(u"prismHint"_s);
    layout->addWidget(hint);
    const auto count = [model, hint]
    {
        const int rows = model->rowCount();
        if (rows == 0)
            hint->setText(QObject::tr("No matches. Try All, fewer words or a different transfer filter."));
        else
        {
            const QString label = rows == 1 ? QObject::tr("1 result") : QObject::tr("%1 results").arg(rows);
            hint->setText(label + QObject::tr("       ↑ ↓  Navigate       Enter  Select       Esc  Close"));
        }
    };
    QObject::connect(model, &QAbstractItemModel::rowsInserted, hint, count);
    QObject::connect(model, &QAbstractItemModel::rowsRemoved, hint, count);
    QObject::connect(model, &QAbstractItemModel::modelReset, hint, count);
    const auto filter = [model, list, count](const QString &key)
    {
        model->setQuery(key);
        list->setCurrentIndex(model->index(0, TransferListModel::TR_NAME));
        count();
    };
    QObject::connect(query, &QLineEdit::textChanged, popup, filter);
    QObject::connect(scopes, &QButtonGroup::idClicked, popup, [model, list, query, count](int id)
    {
        model->setScope(static_cast<TransferSearch::Scope>(id));
        list->setCurrentIndex(model->index(0, TransferListModel::TR_NAME));
        count();
        query->setFocus();
    });
    filter({});
    for (int delta : {-1, 1})
    {
        auto *step = new QShortcut(QKeySequence(delta < 0 ? Qt::Key_Up : Qt::Key_Down), popup);
        QObject::connect(step, &QShortcut::activated, popup, [list, model, delta]
        {
            if (model->rowCount() > 0)
            {
                const int row = std::clamp(list->currentIndex().row() + delta, 0, model->rowCount() - 1);
                list->setCurrentIndex(model->index(row, TransferListModel::TR_NAME));
            }
        });
    }
    const auto select = [popup, model, table](const QModelIndex &index)
    {
        const QModelIndex source = model->mapToSource(index);
        if (!source.isValid())
            return;
        table->selectionModel()->setCurrentIndex(source, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        table->scrollTo(source, QAbstractItemView::PositionAtCenter);
        popup->accept();
        table->setFocus();
    };
    QObject::connect(query, &QLineEdit::returnPressed, popup, [list, select] { select(list->currentIndex()); });
    QObject::connect(list, &QListView::clicked, popup, select);
    QObject::connect(list, &QListView::activated, popup, select);
    popup->resize(600, 486);
    popup->open();
    query->setFocus();
}
