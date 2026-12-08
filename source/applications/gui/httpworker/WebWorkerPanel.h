#pragma once

#include <QWidget>
#include <memory>

class QPlainTextEdit;
class QSpinBox;
class QLabel;
class WebWorkerRuntime;

// Single owner of the worker runtime and the existing monitoring controls.
// Both desktop and legacy dialog hosts delegate to this same panel.
class WebWorkerPanel : public QWidget {
    Q_OBJECT
public:
    explicit WebWorkerPanel(QWidget* parent = nullptr);
    ~WebWorkerPanel() override;

    void startService();
    void stopService();
    QWidget* createDesktopDiagnostics(QWidget* parent);

signals:
    void serviceStateChanged(const QString& state, bool canStart, bool canStop);

private:
    void _refresh();

    std::unique_ptr<WebWorkerRuntime> _runtime;
    QSpinBox* _portSpin = nullptr;
    QSpinBox* _maxRequestsSpin = nullptr;
    QLabel* _statusValue = nullptr;
    QLabel* _phaseValue = nullptr;
    QLabel* _urlValue = nullptr;
    QLabel* _servedValue = nullptr;
    QLabel* _activeValue = nullptr;
    QLabel* _stateValue = nullptr;
    QPlainTextEdit* _historyText = nullptr;
    QPlainTextEdit* _errorText = nullptr;
};
