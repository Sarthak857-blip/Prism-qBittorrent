#include <QKeyEvent>
#include <QEventLoop>
// This test harness is linked only into the dedicated Linux offscreen test build.
#include <QApplication>
#include "base/bittorrent/session.h"
#include "base/bittorrent/torrent.h"
#include <QTimer>
#include <QToolButton>
#include <QPushButton>
#include <QMainWindow>
#include <QMenu>
#include <QFile>
#include <QDebug>
#include <QAction>
#include <QListWidget>
#include <QSplitter>
#include <QLineEdit>
#include <QTreeView>
#include <QMessageBox>
#include <QCompleter>
#include <QAbstractItemModel>
#include <QCheckBox>
static void testGui()
{
    if (qEnvironmentVariableIsSet("PRISM_FIXTURE_RECHECK") && qEnvironmentVariableIsSet("PRISM_ISOLATED_TEST"))
        QTimer::singleShot(1200, qApp, []
        {
            const auto torrents = BitTorrent::Session::instance()->torrents();
            for (auto *torrent : torrents)
                torrent->forceRecheck();
        });
    QTimer::singleShot(2900, qApp, [] {
        for (auto widget : QApplication::topLevelWidgets())
        {
            if (widget->isVisible()) qInfo() << "Window" << widget->metaObject()->className() << widget->windowTitle();
            if (widget->inherits("AddNewTorrentDialog"))
            {
                widget->grab().save(QStringLiteral("add.png"));
                if (auto *start = widget->findChild<QCheckBox *>(QStringLiteral("startTorrentCheckBox")))
                {
                    start->click();
                    qApp->processEvents();
                    widget->grab().save(QStringLiteral("add-toggle.png"));
                }
            }
            if (!widget->inherits("MainWindow")) continue;
            auto *mw = qobject_cast<QMainWindow *>(widget);
            mw->resize(1440,900);
            mw->show();
            QTimer::singleShot(650,mw,[mw]{
                mw->grab().save(QStringLiteral("desktop.png"));
                for (auto *v : mw->findChildren<QTreeView*>()) if(v->inherits("TransferListWidget"))
                {
                    qInfo()<<"Table rows"<<v->model()->rowCount();
                    for (int i=0;i<v->model()->rowCount();++i)
                        qInfo()<<"cell"<<i<<v->model()->index(i,1).data()<<v->model()->index(i,4).data();
                    if(v->model()->rowCount())
                    {
                        v->setCurrentIndex(v->model()->index(0,1));
                        for(int i=0; i<v->model()->rowCount();++i)
                            if (v->model()->index(i,1).data().toString().contains(QStringLiteral("Atlas")))
                                v->setCurrentIndex(v->model()->index(i,1));
                        for (auto *btn:mw->findChildren<QPushButton*>())
                            if(btn->text()==QStringLiteral("General") && !btn->isDown())btn->click();
                    }
                }
                QTimer::singleShot(500,mw,[mw]{
                    if (auto *dash=mw->findChild<QAction *>(QStringLiteral("prismDashboard")); dash && dash->isChecked())
                    {
                        auto *cards=mw->findChild<QTreeView *>(QStringLiteral("studioTransfers"));
                        auto *filter=mw->findChild<QLineEdit *>(QStringLiteral("studioSearch"));
                        auto *completed=mw->findChild<QAbstractButton *>(QStringLiteral("studioStatus3"));
                        auto *all=mw->findChild<QAbstractButton *>(QStringLiteral("studioStatus0"));
                        auto *toTable=mw->findChild<QAbstractButton *>(QStringLiteral("studioTable"));
                        if (!cards || !filter || !completed || !all || !toTable) qFatal("Missing dashboard controls");
                        qInfo()<<"Dashboard visible"<<cards->isVisible()<<cards->size()<<cards->currentIndex().data()<<cards->selectionModel()->selectedRows().size();
                        cards->scrollTo(cards->currentIndex(),QAbstractItemView::PositionAtCenter);
                        qApp->processEvents();
                        mw->grab().save(QStringLiteral("studio.png"));
                        if (cards->model()->rowCount()==7)
                        {
                            if (auto *density=mw->findChild<QAbstractButton *>(QStringLiteral("studioDensity")))
                            {
                                const int tall=cards->visualRect(cards->currentIndex()).height();
                                density->click();
                                qApp->processEvents();
                                const int dense=cards->visualRect(cards->currentIndex()).height();
                                qInfo()<<"Density test"<<tall<<dense;
                                mw->grab().save(QStringLiteral("dense.png"));
                                density->click();
                                qApp->processEvents();
                            }
                            completed->click();
                            qApp->processEvents();
                            qInfo()<<"Completed filter"<<cards->model()->rowCount();
                            all->click();
                            qApp->processEvents();
                            cards->setFocus();
                            QKeyEvent move(QEvent::KeyPress,Qt::Key_Down,Qt::NoModifier);
                            QApplication::sendEvent(cards,&move);
                            qApp->processEvents();
                            qInfo()<<"Shared selection"<<cards->selectionModel()->selectedRows().size()<<cards->currentIndex().data();
                            auto advance=[](int delay){QEventLoop loop;QTimer::singleShot(delay,&loop,&QEventLoop::quit);loop.exec();};
                            filter->setText(QStringLiteral("Atlas"));
                            emit filter->textEdited(filter->text());
                            advance(500);
                            qInfo()<<"Studio search"<<cards->model()->rowCount();
                            filter->clear();
                            emit filter->textEdited(QString());
                            advance(500);
                            qInfo()<<"Clear search"<<cards->model()->rowCount();
                            cards->setCurrentIndex(cards->model()->index(3,1));
                            mw->resize(1040,680);
                            advance(75);
                            mw->grab().save(QStringLiteral("small.png"));
                            mw->resize(820,610);
                            advance(75);
                            mw->grab().save(QStringLiteral("thin.png"));
                            mw->resize(1440,900);
                            advance(75);
                        }
                        toTable->click();
                        qApp->processEvents();
                        qInfo()<<"Returned to table"<<!cards->isVisible();
                        dash->trigger();
                        qApp->processEvents();
                        qInfo()<<"Reopened dashboard"<<cards->isVisible();
                        dash->trigger();
                        qApp->processEvents();
                    }
                    mw->grab().save(QStringLiteral("selected.png"));
                    if (auto *compact = mw->findChild<QAction *>(QStringLiteral("prismCompactRows")))
                    {
                        qInfo() << "Saved density" << compact->isChecked();
                        compact->setChecked(true);
                        for (auto *v : mw->findChildren<QTreeView *>()) if (v->inherits("TransferListWidget"))
                        {
                            v->selectAll();
                            qInfo() << "Compact height" << v->visualRect(v->model()->index(0, 1)).height();
                        }
                        QEventLoop settle;
                        QTimer::singleShot(120, &settle, &QEventLoop::quit);
                        settle.exec();

                        {
                            auto *summary = mw->findChild<QWidget *>(QStringLiteral("prismSelectionSummary"));
                            if (summary) qInfo() << "Summary" << summary->isVisible() << summary->accessibleName();
                            mw->grab().save(QStringLiteral("collection.png"));
                        }
                    }
                    if (auto *btn = mw->findChild<QPushButton *>(QStringLiteral("prismDetails")); btn && btn->isVisible())
                    {
                        btn->click();
                        qApp->processEvents();
                        mw->grab().save(QStringLiteral("expanded.png"));
                        btn->click();
                    }
                    auto *graph = mw->findChild<QToolButton *>(QStringLiteral("prismGraphToggle"));
                    if (graph)
                    {
                        graph->click();
                        qApp->processEvents();
                        for(auto *btn: mw->findChildren<QToolButton*>()) if(btn->text()==QStringLiteral("5 min"))btn->click();
                        mw->grab().save(QStringLiteral("graph.png"));
                        graph->click();
                    }
                    if(auto *jump=mw->findChild<QAction*>(QStringLiteral("prismJumpAction")))
                    {
                        jump->trigger();
                        qApp->processEvents();
                        if(auto *dialog=mw->findChild<QDialog*>(QStringLiteral("prismJump")))
                        {
                            dialog->grab().save(QStringLiteral("jump.png"));
                            auto *edit=dialog->findChild<QLineEdit*>(QStringLiteral("prismJumpSearch"));
                            for (const auto &label : {QStringLiteral("Complete"), QStringLiteral("Incomplete"),
                                    QStringLiteral("Errors"), QStringLiteral("All")})
                            {
                                for (auto *button : dialog->findChildren<QToolButton *>())
                                {
                                    if (button->text() == label)
                                    {
                                        button->click();
                                        qInfo() << "Scope" << label << dialog->findChild<QListView *>()->model()->rowCount();
                                    }
                                }
                            }
                            edit->setText(QStringLiteral("unlikelyzeromatch"));
                            qInfo() << "Empty search" << dialog->findChild<QListView *>()->model()->rowCount();
                            edit->setText(QStringLiteral("  LIBRARY   oriON stopped "));
                            qApp->processEvents();
                            qInfo()<<"Jump matches"<<dialog->findChild<QListView*>()->model()->rowCount();
                            if (dialog->findChild<QListView*>()->model()->rowCount()) emit edit->returnPressed();
                            else dialog->reject();
                            qApp->processEvents();
                            for (auto *v:mw->findChildren<QTreeView *>()) if(v->inherits("TransferListWidget"))
                                qInfo()<<"Jump selection"<<v->currentIndex().data();

                        }
                    }
                    for(auto *btn:mw->findChildren<QToolButton*>())if(btn->toolTip().contains(QStringLiteral("collapse the filters"))){
                        qInfo()<<"Sidebar"<<btn->size();
                        btn->click();
                    }
                    mw->resize(900,700);
                    QTimer::singleShot(420,mw,[mw]{
                        if (auto *summary = mw->findChild<QWidget *>(QStringLiteral("prismSelectionSummary")))
                            qInfo() << "Summary hidden" << summary->isHidden();
                        mw->grab().save(QStringLiteral("rail.png"));
                        for(auto *btn: mw->findChildren<QToolButton*>())if(btn->toolTip().contains(QStringLiteral("collapse the filters")))btn->click();
                        mw->resize(1440,900);
                        for(auto *a:mw->findChildren<QAction*>()) if(a->objectName()==QStringLiteral("actionOptions"))a->trigger();
                        QTimer::singleShot(450,mw,[mw]{
                            for(auto *w:QApplication::topLevelWidgets()) if(w->inherits("OptionsDialog"))
                            {
                                w->grab().save(QStringLiteral("options.png"));
                                if (auto *find=w->findChild<QLineEdit *>(QStringLiteral("prismFindSetting")))
                                {
                                    auto *completion=find->completer();
                                    completion->setCompletionPrefix(QStringLiteral("proxy"));
                                    qInfo()<<"Setting matches"<<completion->completionCount();
                                    if (completion->completionCount())
                                    {
                                        emit completion->activated(completion->completionModel()->index(0,0));
                                        QTimer::singleShot(120, w, [w]
                                        {
                                            w->grab().save(QStringLiteral("found.png"));
                                            qInfo() << "Settings capture finished";
                                            qApp->quit();
                                        });
                                        return;
                                    }
                                }
                            }
                            qApp->quit();
                        });
                    });
                });
            });
        }
    });
    // The outer runner owns the timeout. Never destroy a window mid-capture.
}
Q_COREAPP_STARTUP_FUNCTION(testGui)
