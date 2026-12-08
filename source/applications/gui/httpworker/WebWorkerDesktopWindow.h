#pragma once

#include <QMainWindow>

class QCloseEvent;
class QShowEvent;
class WebWorkerPanel;

class WebWorkerDesktopWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit WebWorkerDesktopWindow(QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    WebWorkerPanel* _panel = nullptr;
    bool _startedOnShow = false;
};
