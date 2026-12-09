#include "WebWorkerDesktopWindow.h"
#include "WebWorkerPanel.h"

#include <QAction>
#include <QCloseEvent>
#include <QDockWidget>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QShowEvent>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>

WebWorkerDesktopWindow::WebWorkerDesktopWindow(QWidget* parent)
    : QMainWindow(parent), _panel(new WebWorkerPanel(this)) {
    setWindowTitle(tr("GenESyS — HTTP Worker"));
    resize(1000, 700);
    setCentralWidget(_panel);

    auto* diagnostics = new QDockWidget(tr("Service diagnostics"), this);
    diagnostics->setObjectName(QStringLiteral("workerDiagnosticsDock"));
    diagnostics->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
    diagnostics->setWidget(_panel->createDesktopDiagnostics(diagnostics));
    // Diagnostics contain observing controls used by the panel's timer. The
    // dock may be hidden, but is never deleted on close.
    diagnostics->setAttribute(Qt::WA_DeleteOnClose, false);
    addDockWidget(Qt::BottomDockWidgetArea, diagnostics);

    auto* file = menuBar()->addMenu(tr("&File"));
    auto* exit = file->addAction(tr("E&xit"));
    exit->setShortcut(QKeySequence::Quit);
    connect(exit, &QAction::triggered, this, &QWidget::close);

    auto* service = menuBar()->addMenu(tr("&Service"));
    auto* start = service->addAction(style()->standardIcon(QStyle::SP_MediaPlay), tr("Start"));
    auto* stop = service->addAction(style()->standardIcon(QStyle::SP_MediaStop), tr("Stop"));
    stop->setEnabled(false);
    connect(start, &QAction::triggered, _panel, &WebWorkerPanel::startService);
    connect(stop, &QAction::triggered, _panel, &WebWorkerPanel::stopService);

    auto* view = menuBar()->addMenu(tr("&View"));
    view->addAction(diagnostics->toggleViewAction());

    auto* help = menuBar()->addMenu(tr("&Help"));
    help->addAction(tr("About HTTP Worker"), this, [this]() {
        QMessageBox::information(this, tr("GenESyS HTTP Worker"),
            tr("Administration and monitoring of the existing embedded HTTP worker. "
               "Port and request-limit settings apply on the next service start. "
               "This interface does not change network access or authentication policies."));
    });

    auto* toolbar = addToolBar(tr("Service"));
    toolbar->setObjectName(QStringLiteral("workerServiceToolbar"));
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toolbar->addAction(start);
    toolbar->addAction(stop);

    auto* status = new QLabel(tr("Ready"), this);
    statusBar()->addPermanentWidget(status, 1);
    connect(_panel, &WebWorkerPanel::serviceStateChanged, this,
            [start, stop, status](const QString& state, bool canStart, bool canStop) {
        start->setEnabled(canStart);
        stop->setEnabled(canStop);
        status->setText(state);
    });
}

void WebWorkerDesktopWindow::showEvent(QShowEvent* event) {
    QMainWindow::showEvent(event);
    // Preserve automatic startup on opening the application, without
    // restarting a deliberately stopped service on window redisplay.
    if (!_startedOnShow) {
        _startedOnShow = true;
        _panel->startService();
    }
}

void WebWorkerDesktopWindow::closeEvent(QCloseEvent* event) {
    _panel->stopService();
    _startedOnShow = false;
    QMainWindow::closeEvent(event);
}
