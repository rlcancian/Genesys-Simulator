#ifndef AIASSISTANTDESKTOPWINDOW_H
#define AIASSISTANTDESKTOPWINDOW_H

#include "AIAssistantWindow.h"

class QCloseEvent;
class QDockWidget;
class QListWidget;

// Standalone desktop presentation. Reuses the legacy window's single
// backend, widgets and workflow callbacks without duplicating their state.
class AIAssistantDesktopWindow final : public AIAssistantWindow {
public:
    explicit AIAssistantDesktopWindow(Simulator* simulator, QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void arrangeWorkspace();
    void buildDesktopNavigation();
    void buildDesktopMenus();
    void restoreDesktopLayout();

    QDockWidget* _navigationDock = nullptr;
    QDockWidget* _logDock = nullptr;
    QListWidget* _navigation = nullptr;
};

#endif // AIASSISTANTDESKTOPWINDOW_H
