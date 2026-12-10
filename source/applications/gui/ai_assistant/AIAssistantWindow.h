#ifndef AIASSISTANTWINDOW_H
#define AIASSISTANTWINDOW_H

#include "../../../tools/AIAssistant/AIAssistantDefaultImpl.h"
#include "../../../tools/AIAssistant/AISecretStore.h"
#include "../../../kernel/simulator/SimulatorFacade.h"

#include <QMainWindow>
#include <string>

class QAction;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTabWidget;
class QTableWidget;
class QTextBrowser;
namespace GenesysKernel { class Simulator; }
using GenesysKernel::Simulator;

class AIAssistantWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit AIAssistantWindow(Simulator* simulator, QWidget* parent = nullptr);
    ~AIAssistantWindow() override;
    std::string getVersionName() const { return _versionName; }
    unsigned int getVersionNumber() const { return _versionNumber; }

    // Presentation-only access to existing controls. The legacy window owns
    // all widgets/actions and retains responsibility for their behavior.
    QTabWidget* pages() const noexcept { return _tabs; }
    QPushButton* analyzePromptButton() const noexcept { return _analyzeBtn; }
    QPushButton* createPlanButton() const noexcept { return _planBtn; }
    QPushButton* buildModelButton() const noexcept { return _buildModelBtn; }
    QPushButton* configureSimulationButton() const noexcept { return _configureSimBtn; }
    QPushButton* runSimulationButton() const noexcept { return _runSimBtn; }
    QPushButton* collectResultsButton() const noexcept { return _collectResultsBtn; }
    QPushButton* fullPipelineButton() const noexcept { return _fullPipelineBtn; }
    QPushButton* exportAuditButton() const noexcept { return _exportAuditBtn; }
    QAction* applyConfigurationAction() const noexcept { return _applyConfigAction; }
    QAction* clearExecutionLogAction() const noexcept { return _clearLogAction; }
    QAction* refreshAuditAction() const noexcept { return _refreshAuditAction; }

private:
    void buildMenus();
    void buildWorkspace();
    void connectActions();

    QWidget* buildConfigTab();
    QWidget* buildPromptTab();
    QWidget* buildExecutionTab();
    QWidget* buildAuditTab();

    void applyConfigurationToBackend();
    void runAnalyzePrompt();
    void runCreateModelPlan();
    void runBuildModel();
    void runConfigureSimulation();
    void runSimulation();
    void runCollectResults();
    void runFullPipeline();
    void saveApiKeyToKeyring();
    void loadApiKeyFromKeyring();
    void refreshAuditTable();
    void exportAuditLog();
    void appendLog(const QString& text);
    void setStatus(const QString& text);
    void setRunning(bool running);
    AIAssistantRequest buildRequest() const;
    QString providerKeyringAccount() const;

private:
    const std::string _versionName = "inaiera";
    const unsigned int _versionNumber = 261115;
    Simulator*          _simulator = nullptr;
    SimulatorFacade     _facade;
    AIAssistantDefaultImpl _assistant;

    // Configuration tab
    QComboBox*        _providerCombo       = nullptr;
    QLineEdit*        _modelNameEdit       = nullptr;
    QLineEdit*        _apiKeyEdit          = nullptr;
    QPushButton*      _apiKeyToggleBtn     = nullptr;
    QPushButton*      _saveKeyringBtn      = nullptr;
    QPushButton*      _loadKeyringBtn      = nullptr;
    QLineEdit*        _apiKeyEnvVarEdit    = nullptr;
    QLineEdit*        _baseUrlEdit         = nullptr;
    QSpinBox*         _timeoutSpin         = nullptr;
    QDoubleSpinBox*   _temperatureSpin     = nullptr;
    QCheckBox*        _allowNetworkChk     = nullptr;
    QCheckBox*        _allowMutationChk    = nullptr;
    QCheckBox*        _allowExecutionChk   = nullptr;
    QCheckBox*        _allowFilesystemChk  = nullptr;
    QCheckBox*        _sandboxChk          = nullptr;
    QCheckBox*        _dryRunChk           = nullptr;

    // Prompt & Plan tab
    QPlainTextEdit*   _modelDescEdit       = nullptr;
    QPlainTextEdit*   _experimentDescEdit  = nullptr;
    QPlainTextEdit*   _userPromptEdit      = nullptr;
    QPushButton*      _analyzeBtn          = nullptr;
    QPushButton*      _planBtn             = nullptr;
    QTextBrowser*     _planOutput          = nullptr;

    // Execution tab
    QPushButton*      _buildModelBtn       = nullptr;
    QPushButton*      _configureSimBtn     = nullptr;
    QPushButton*      _runSimBtn           = nullptr;
    QPushButton*      _collectResultsBtn   = nullptr;
    QPushButton*      _fullPipelineBtn     = nullptr;
    QTextBrowser*     _executionLog        = nullptr;
    QLabel*           _statusLabel         = nullptr;

    // Audit log tab
    QTableWidget*     _auditTable          = nullptr;
    QPushButton*      _refreshAuditBtn     = nullptr;
    QPushButton*      _exportAuditBtn      = nullptr;
    QLabel*           _auditLogPathLabel   = nullptr;

    QTabWidget*       _tabs                = nullptr;

    // Actions
    QAction*          _applyConfigAction   = nullptr;
    QAction*          _clearLogAction      = nullptr;
    QAction*          _refreshAuditAction  = nullptr;
};

#endif // AIASSISTANTWINDOW_H
