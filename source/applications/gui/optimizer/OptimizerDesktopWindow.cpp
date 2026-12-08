#include "OptimizerDesktopWindow.h"

#include <QAction>
#include <QDockWidget>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QToolBar>
#include <QVBoxLayout>

OptimizerDesktopWindow::OptimizerDesktopWindow(Simulator* simulator, QWidget* parent)
    : OptimizerWindow(simulator, parent)
{
    setWindowTitle(tr("GenESyS — Optimizer"));
    resize(1280, 800);

    auto* tabs = workspaceTabs();
    auto* dock = new QDockWidget(tr("Optimization study"), this);
    dock->setObjectName(QStringLiteral("optimizerStudyDock"));
    dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    auto* navigator = new QListWidget(dock);
    navigator->setAlternatingRowColors(true);
    navigator->setMinimumWidth(180);
    auto* view = menuBar()->addMenu(tr("&View"));
    view->addAction(dock->toggleViewAction());
    view->addSeparator();
    for (int i = 0; i < tabs->count(); ++i) {
        navigator->addItem(tabs->tabText(i));
        auto* action = view->addAction(tabs->tabText(i));
        connect(action, &QAction::triggered, tabs, [tabs, i]() {
            tabs->setCurrentIndex(i);
        });
    }
    dock->setWidget(navigator);
    addDockWidget(Qt::LeftDockWidgetArea, dock);
    connect(navigator, &QListWidget::currentRowChanged, tabs, [tabs](int row) {
        if (row >= 0 && row < tabs->count()) tabs->setCurrentIndex(row);
    });
    connect(tabs, &QTabWidget::currentChanged, navigator, [navigator](int row) {
        navigator->setCurrentRow(row);
    });
    navigator->setCurrentRow(tabs->currentIndex());
    tabs->tabBar()->hide();

    // The legacy run monitor displays synthetic preview values, not a
    // measured convergence curve. Make that limitation explicit.
    auto* runStatus = runStatusLabel();
    if (auto* runLayout = qobject_cast<QVBoxLayout*>(runStatus->parentWidget()->layout())) {
        auto* notice = new QLabel(tr("Experimental optimizer: the progress curve is a "
                                     "demonstration preview, not measured objective values."),
                                  runStatus->parentWidget());
        notice->setWordWrap(true);
        runLayout->insertWidget(0, notice);
        runLayout->removeWidget(runStatus);
        statusBar()->addPermanentWidget(runStatus, 1);
    }

    // Use the same QActions as the legacy menus, so command semantics and
    // availability remain tied to the original implementation.
    auto setIcon = [this](QAction* action, QStyle::StandardPixmap icon,
                          const QString& shortText) {
        action->setIcon(style()->standardIcon(icon));
        action->setIconText(shortText);
    };
    setIcon(refreshModelAction(), QStyle::SP_BrowserReload, tr("Model"));
    setIcon(configureTechniqueAction(), QStyle::SP_FileDialogDetailedView, tr("Technique"));
    setIcon(checkAction(), QStyle::SP_DialogApplyButton, tr("Check"));
    setIcon(startAction(), QStyle::SP_MediaPlay, tr("Start"));
    setIcon(stepAction(), QStyle::SP_MediaSkipForward, tr("Step"));
    setIcon(pauseAction(), QStyle::SP_MediaPause, tr("Pause"));
    setIcon(resumeAction(), QStyle::SP_ArrowForward, tr("Resume"));
    setIcon(stopAction(), QStyle::SP_MediaStop, tr("Stop"));
    for (auto* toolbar : findChildren<QToolBar*>(QString(), Qt::FindDirectChildrenOnly)) {
        toolbar->setMovable(false);
        toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    }
}
