#include "DataAnalyzerDesktopWindow.h"

#include <QAction>
#include <QDockWidget>
#include <QGroupBox>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QSplitter>
#include <QStatusBar>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QToolBar>

DataAnalyzerDesktopWindow::DataAnalyzerDesktopWindow(
        Simulator* simulator, QString& lastDataAnalyzerPath, QWidget* parent)
    : DataAnalyzerWindow(simulator, lastDataAnalyzerPath, parent)
{
    setWindowTitle(tr("GenESyS — Data Analyser"));
    resize(1280, 800);
    auto* tabs = workspaceTabs();
    auto* navigator = analysisNavigator();

    // The legacy workspace consists of a scope bar and a splitter holding
    // the sidebar and the tabs. Move its existing groups into native docks.
    auto* sidebar = navigator->parentWidget()->parentWidget();
    auto* splitter = qobject_cast<QSplitter*>(sidebar->parentWidget());
    if (splitter && splitter->indexOf(sidebar) >= 0
        && splitter->indexOf(tabs) >= 0) {
        auto makeDock = [this](const QString& title, const QString& name,
                               QWidget* group) {
            auto* dock = new QDockWidget(title, this);
            dock->setObjectName(name);
            dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
            if (auto* box = qobject_cast<QGroupBox*>(group)) box->setTitle(QString());
            dock->setWidget(group);
            addDockWidget(Qt::LeftDockWidgetArea, dock);
            return dock;
        };
        auto* datasetsDock = makeDock(tr("Datasets"), QStringLiteral("dataDatasetsDock"),
                                      datasetsList()->parentWidget());
        auto* analysisDock = makeDock(tr("Analysis workflow"), QStringLiteral("dataAnalysisDock"),
                                      navigator->parentWidget());
        auto* responsesDock = makeDock(tr("Model responses"), QStringLiteral("dataResponsesDock"),
                                       modelResponsesTable()->parentWidget());
        // All three original groups now belong to docks. Retain the empty
        // sidebar under its original owner and exclude it from geometry.
        sidebar->hide();
        // Split before tabifying: splitting an already tabified dock would
        // place the analysis navigator in the same tab group.
        splitDockWidget(datasetsDock, analysisDock, Qt::Vertical);
        tabifyDockWidget(datasetsDock, responsesDock);
        datasetsDock->raise();
        resizeDocks({datasetsDock}, {285}, Qt::Horizontal);
        auto* view = menuBar()->addMenu(tr("&View"));
        view->addAction(datasetsDock->toggleViewAction());
        view->addAction(responsesDock->toggleViewAction());
        view->addAction(analysisDock->toggleViewAction());
        view->addSeparator();
        for (int i = 0; i < tabs->count(); ++i) {
            auto* action = view->addAction(tabs->tabText(i));
            connect(action, &QAction::triggered, tabs, [tabs, i]() {
                tabs->setCurrentIndex(i);
            });
        }
        tabs->tabBar()->hide();
    }

    // Retain original actions and their callbacks, including prototype
    // operations that already report their limitations.
    const auto topMenus = menuBar()->actions();
    if (!topMenus.isEmpty() && topMenus.first()->menu()) {
        auto* fileMenu = topMenus.first()->menu();
        fileMenu->insertAction(saveReportAction(), exportDatasetAction());
    }

    auto* status = new QLabel(this);
    statusBar()->addPermanentWidget(status);
    auto syncPage = [tabs, navigator, status](int row) {
        if (row < 0 || row >= tabs->count()) return;
        navigator->setCurrentRow(row);
        status->setText(tabs->tabText(row));
    };
    connect(tabs, &QTabWidget::currentChanged, this, syncPage);
    syncPage(tabs->currentIndex());

    openDatasetAction()->setIcon(style()->standardIcon(QStyle::SP_DialogOpenButton));
    importResponsesAction()->setIcon(style()->standardIcon(QStyle::SP_ArrowDown));
    exportDatasetAction()->setIcon(style()->standardIcon(QStyle::SP_ArrowUp));
    saveReportAction()->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));
    refreshResponsesAction()->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
    openDatasetAction()->setIconText(tr("Open"));
    importResponsesAction()->setIconText(tr("Import"));
    exportDatasetAction()->setIconText(tr("Export"));
    saveReportAction()->setIconText(tr("Report"));
    refreshResponsesAction()->setIconText(tr("Refresh"));
    for (auto* toolbar : findChildren<QToolBar*>(QString(), Qt::FindDirectChildrenOnly)) {
        toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        toolbar->setMovable(false);
        toolbar->insertAction(saveReportAction(), exportDatasetAction());
    }
}
