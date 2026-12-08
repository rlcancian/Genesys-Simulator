#include "AIAssistantDesktopWindow.h"

#include <QAction>
#include <QCloseEvent>
#include <QDockWidget>
#include <QGroupBox>
#include <QKeySequence>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSplitter>
#include <QStatusBar>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QToolBar>
#include <QVBoxLayout>

AIAssistantDesktopWindow::AIAssistantDesktopWindow(Simulator* simulator, QWidget* parent)
    : AIAssistantWindow(simulator, parent)
{
    setWindowTitle(tr("GenESyS — AI Assistant"));
    setMinimumSize(820, 540);
    resize(1160, 760);

    arrangeWorkspace();
    buildDesktopNavigation();
    buildDesktopMenus();
    restoreDesktopLayout();

    // Keep the legacy page indices unchanged. Its workflow methods still
    // select the matching page and the navigation follows those changes.
    pages()->setCurrentIndex(1);
}

void AIAssistantDesktopWindow::arrangeWorkspace() {
    QTabWidget* tabs = pages();
    // The tab widget continues to own all four pages and remains the central
    // widget. Only its navigation is replaced with native desktop controls.
    tabs->tabBar()->hide();

    // Reuse both existing groups and their editors: no prompt or plan is copied.
    // The original prompt page contains input group, action row, result group.
    auto* promptLayout = qobject_cast<QVBoxLayout*>(tabs->widget(1)->layout());
    if (promptLayout && promptLayout->count() >= 3) {
        QWidget* input = promptLayout->itemAt(0)->widget();
        QWidget* result = promptLayout->itemAt(2)->widget();
        if (input && result) {
            promptLayout->removeWidget(input);
            promptLayout->removeWidget(result);
            auto* splitter = new QSplitter(Qt::Horizontal, tabs->widget(1));
            splitter->setObjectName(QStringLiteral("aiPromptSplitter"));
            splitter->setChildrenCollapsible(false);
            splitter->addWidget(input);
            splitter->addWidget(result);
            splitter->setStretchFactor(0, 3);
            splitter->setStretchFactor(1, 4);
            promptLayout->addWidget(splitter, 1);
        }
    }

    // Make the existing execution log available while editing a prompt or
    // reviewing a plan. Its QTextBrowser is not recreated.
    auto* executionLayout = qobject_cast<QVBoxLayout*>(tabs->widget(2)->layout());
    if (executionLayout && executionLayout->count() >= 3) {
        QWidget* logPanel = executionLayout->itemAt(2)->widget();
        if (logPanel) {
            executionLayout->removeWidget(logPanel);
            if (auto* group = qobject_cast<QGroupBox*>(logPanel)) {
                group->setTitle(QString()); // The dock itself provides the title.
            }
            _logDock = new QDockWidget(tr("Execution Log"), this);
            _logDock->setObjectName(QStringLiteral("aiExecutionLogDock"));
            _logDock->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
            _logDock->setWidget(logPanel);
            addDockWidget(Qt::BottomDockWidgetArea, _logDock);
        }
    }
}

void AIAssistantDesktopWindow::buildDesktopNavigation() {
    _navigationDock = new QDockWidget(tr("Workspace"), this);
    _navigationDock->setObjectName(QStringLiteral("aiWorkspaceNavigationDock"));
    _navigationDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    _navigation = new QListWidget(_navigationDock);
    _navigation->setObjectName(QStringLiteral("aiWorkspaceNavigation"));
    _navigation->setMinimumWidth(165);
    _navigation->setAlternatingRowColors(true);
    _navigation->addItem(tr("AI Configuration"));
    _navigation->addItem(tr("Prompt & Model Plan"));
    _navigation->addItem(tr("Execution & Results"));
    _navigation->addItem(tr("Audit & Diagnostics"));
    _navigationDock->setWidget(_navigation);
    addDockWidget(Qt::LeftDockWidgetArea, _navigationDock);

    connect(_navigation, &QListWidget::currentRowChanged,
            pages(), &QTabWidget::setCurrentIndex);
    connect(pages(), &QTabWidget::currentChanged,
            _navigation, qOverload<int>(&QListWidget::setCurrentRow));
    _navigation->setCurrentRow(1);
}

void AIAssistantDesktopWindow::buildDesktopMenus() {
    // Preserve the original QActions and their signal connections. Only hide
    // the legacy menu and toolbar in the standalone presentation.
    for (QAction* menuAction : menuBar()->actions()) {
        menuAction->setVisible(false);
    }
    for (QToolBar* oldToolbar : findChildren<QToolBar*>(QString(),
                                                      Qt::FindDirectChildrenOnly)) {
        if (oldToolbar->objectName().isEmpty()) {
            oldToolbar->setObjectName(QStringLiteral("aiLegacyActionsToolbar"));
        }
        oldToolbar->hide();
    }

    auto* fileMenu = menuBar()->addMenu(tr("&File"));
    QAction* exitAction = fileMenu->addAction(tr("E&xit"));
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    auto* editMenu = menuBar()->addMenu(tr("&Edit"));
    QAction* clearAction = editMenu->addAction(tr("Clear Execution Log"));
    connect(clearAction, &QAction::triggered, this, [this]() {
        clearExecutionLogAction()->trigger();
    });

    auto* viewMenu = menuBar()->addMenu(tr("&View"));
    auto addPageAction = [this, viewMenu](const QString& label, int pageIndex) {
        QAction* action = viewMenu->addAction(label);
        connect(action, &QAction::triggered, this, [this, pageIndex]() {
            pages()->setCurrentIndex(pageIndex);
        });
    };
    addPageAction(tr("Prompt & Model Plan"), 1);
    addPageAction(tr("Execution & Results"), 2);
    addPageAction(tr("AI Configuration"), 0);
    addPageAction(tr("Audit & Diagnostics"), 3);
    viewMenu->addSeparator();
    viewMenu->addAction(_navigationDock->toggleViewAction());
    if (_logDock) {
        viewMenu->addAction(_logDock->toggleViewAction());
    }

    auto* workflowMenu = menuBar()->addMenu(tr("&AI Workflow"));
    auto bindExistingButton = [this, workflowMenu](const QString& name, QPushButton* button) {
        QAction* action = workflowMenu->addAction(name);
        connect(action, &QAction::triggered, this, [button]() {
            // A disabled legacy button must never initiate a second operation.
            if (button && button->isEnabled()) button->click();
        });
        return action;
    };
    QAction* analyzeAction = bindExistingButton(tr("Analyze Prompt"), analyzePromptButton());
    QAction* planAction = bindExistingButton(tr("Create Model Plan"), createPlanButton());
    workflowMenu->addSeparator();
    QAction* buildAction = bindExistingButton(tr("Build Model"), buildModelButton());
    QAction* configSimAction = bindExistingButton(tr("Configure Simulation"),
                                                  configureSimulationButton());
    QAction* runAction = bindExistingButton(tr("Run Simulation"), runSimulationButton());
    QAction* collectAction = bindExistingButton(tr("Collect Results"), collectResultsButton());
    workflowMenu->addSeparator();
    QAction* pipelineAction = bindExistingButton(tr("Run Full AI Pipeline"),
                                                 fullPipelineButton());

    auto* toolsMenu = menuBar()->addMenu(tr("&Tools"));
    QAction* openConfig = toolsMenu->addAction(tr("Provider & Permissions..."));
    connect(openConfig, &QAction::triggered, this, [this]() {
        pages()->setCurrentIndex(0);
    });
    QAction* applyAction = toolsMenu->addAction(tr("Apply AI Configuration"));
    connect(applyAction, &QAction::triggered, this, [this]() {
        applyConfigurationAction()->trigger();
    });
    toolsMenu->addSeparator();
    QAction* refreshAction = toolsMenu->addAction(tr("Refresh Audit Log"));
    connect(refreshAction, &QAction::triggered, this, [this]() {
        refreshAuditAction()->trigger();
    });
    QAction* exportAction = toolsMenu->addAction(tr("Export Audit CSV..."));
    connect(exportAction, &QAction::triggered, this, [this]() {
        if (exportAuditButton()->isEnabled()) exportAuditButton()->click();
    });

    auto* helpMenu = menuBar()->addMenu(tr("&Help"));
    QAction* aboutAction = helpMenu->addAction(tr("About GenESyS AI Assistant"));
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, tr("About GenESyS AI Assistant"),
                           tr("GenESyS AI Assistant — independent desktop application "
                              "for AI-assisted modeling and simulation.\n\n"
                              "Operations use the existing GenESyS AI Assistant backend. "
                              "Provider access and model mutation require explicit permissions."));
    });

    auto* toolbar = addToolBar(tr("Modeling Workflow"));
    toolbar->setObjectName(QStringLiteral("aiDesktopWorkflowToolbar"));
    toolbar->setMovable(false);
    // Native style icons keep the toolbar compact and theme-aware.
    analyzeAction->setIcon(style()->standardIcon(QStyle::SP_FileDialogContentsView));
    planAction->setIcon(style()->standardIcon(QStyle::SP_FileIcon));
    buildAction->setIcon(style()->standardIcon(QStyle::SP_FileDialogNewFolder));
    configSimAction->setIcon(style()->standardIcon(QStyle::SP_FileDialogDetailedView));
    runAction->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
    collectAction->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));
    pipelineAction->setIcon(style()->standardIcon(QStyle::SP_MediaSkipForward));
    openConfig->setIcon(style()->standardIcon(QStyle::SP_ComputerIcon));
    analyzeAction->setIconText(tr("Analyze"));
    planAction->setIconText(tr("Plan"));
    buildAction->setIconText(tr("Build"));
    configSimAction->setIconText(tr("Configure"));
    runAction->setIconText(tr("Run"));
    collectAction->setIconText(tr("Results"));
    pipelineAction->setIconText(tr("Full Pipeline"));
    openConfig->setIconText(tr("AI Settings"));
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toolbar->addAction(analyzeAction);
    toolbar->addAction(planAction);
    toolbar->addSeparator();
    toolbar->addAction(buildAction);
    toolbar->addAction(configSimAction);
    toolbar->addAction(runAction);
    toolbar->addAction(collectAction);
    toolbar->addSeparator();
    toolbar->addAction(pipelineAction);
    toolbar->addSeparator();
    toolbar->addAction(openConfig);
}

void AIAssistantDesktopWindow::restoreDesktopLayout() {
    // Only window geometry and dock layout are persisted, never provider data
    // or the password field. The existing AISecretStore contract is unchanged.
    QSettings settings;
    const QByteArray geometry = settings.value(
        QStringLiteral("aiAssistantDesktop/geometry")).toByteArray();
    const QByteArray state = settings.value(
        QStringLiteral("aiAssistantDesktop/dockState")).toByteArray();
    if (!geometry.isEmpty()) restoreGeometry(geometry);
    if (!state.isEmpty()) restoreState(state);
}

void AIAssistantDesktopWindow::closeEvent(QCloseEvent* event) {
    QSettings settings;
    settings.setValue(QStringLiteral("aiAssistantDesktop/geometry"), saveGeometry());
    settings.setValue(QStringLiteral("aiAssistantDesktop/dockState"), saveState());
    QMainWindow::closeEvent(event);
}
