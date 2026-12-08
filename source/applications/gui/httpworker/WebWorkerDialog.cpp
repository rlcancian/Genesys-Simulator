#include "WebWorkerDialog.h"
#include "WebWorkerPanel.h"

#include <QCloseEvent>
#include <QShowEvent>
#include <QVBoxLayout>

WebWorkerDialog::WebWorkerDialog(QWidget* parent, bool allowClose)
    : QDialog(parent), _allowClose(allowClose), _panel(new WebWorkerPanel(this)) {
    setWindowTitle(tr("Web Worker"));
    setMinimumWidth(620);
    setAttribute(Qt::WA_DeleteOnClose, _allowClose);
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->addWidget(_panel);
}

WebWorkerDialog::~WebWorkerDialog() = default;

void WebWorkerDialog::closeEvent(QCloseEvent* event) {
    _panel->stopService();
    if (_allowClose) {
        event->accept();
        return;
    }
    hide();
    event->ignore();
}

void WebWorkerDialog::showEvent(QShowEvent* event) {
    QDialog::showEvent(event);
    _panel->startService();
}
