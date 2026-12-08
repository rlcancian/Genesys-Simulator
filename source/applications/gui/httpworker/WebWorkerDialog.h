#pragma once

#include <QDialog>
#include <string>

class QCloseEvent;
class QShowEvent;
class WebWorkerPanel;

/**
 * @brief Lightweight control window for the embedded GenESyS web worker.
 */
class WebWorkerDialog : public QDialog {
    Q_OBJECT

public:
    explicit WebWorkerDialog(QWidget* parent = nullptr, bool allowClose = false);
    ~WebWorkerDialog() override;
    std::string getVersionName() const { return _versionName; }
    unsigned int getVersionNumber() const { return _versionNumber; }

protected:
    void closeEvent(QCloseEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    const std::string _versionName = "inaiera";
    const unsigned int _versionNumber = 261115;
    bool _allowClose = false;
    WebWorkerPanel* _panel = nullptr;
};
