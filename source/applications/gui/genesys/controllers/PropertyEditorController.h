#ifndef PROPERTYEDITORCONTROLLER_H
#define PROPERTYEDITORCONTROLLER_H

#include <QObject>
#include <functional>
#include <map>

class ObjectPropertyBrowser;
class ModelGraphicsView;
namespace GenesysKernel { class PropertyEditorGenesys; }
namespace GenesysKernel { class SimulationControl; }
using GenesysKernel::SimulationControl;
class DataComponentProperty;
class DataComponentEditor;
class ComboBoxEnum;
namespace GenesysKernel { class ModelDataDefinition; }
using GenesysKernel::ModelDataDefinition;
class QObject;

// Document the property-editor controller and post-commit synchronization pipeline.
/**
 * @brief Controller that orchestrates property editor state and scene-selection coupling.
 *
 * This Phase-6 extraction isolates property editor wiring from MainWindow while preserving
 * the existing compatibility façade methods. It coordinates selection-driven property binding
 * and the deferred refresh cascade required after property commits.
 *
 * Responsibilities:
 * - synchronize current scene selection into PropertyEditorGenesys/ObjectPropertyBrowser;
 * - execute post-edit refresh callbacks for model trees, image/tabs, and scene projections;
 * - coalesce heavy refresh requests to avoid re-entrant UI update storms.
 *
 * Boundaries:
 * - it does not own property objects/editors lifetime (maps are injected);
 * - it does not alter undo/redo infrastructure or scene command orchestration;
 * - it does not persist models or execute simulation commands.
 */
class PropertyEditorController : public QObject {
public:
    /** @brief Creates the property-editor controller and its synchronization callbacks. */
    PropertyEditorController(ObjectPropertyBrowser* propertyBrowser,
                             ModelGraphicsView* graphicsView,
                             GenesysKernel::PropertyEditorGenesys* propertyGenesys,
                             std::map<GenesysKernel::SimulationControl*, DataComponentProperty*>* propertyList,
                             std::map<GenesysKernel::SimulationControl*, DataComponentEditor*>* propertyEditorUI,
                             std::map<GenesysKernel::SimulationControl*, ComboBoxEnum*>* propertyBox,
                             std::function<void()> markModelChanged,
                             std::function<void(bool)> actualizeModelComponents,
                             std::function<void(bool)> actualizeModelDataDefinitions,
                             std::function<bool()> createModelImage,
                             std::function<void()> actualizeTabPanes,
                             std::function<void()> actualizeActions);

    /** @brief Synchronizes current scene selection into property editor bindings. */
    void sceneSelectionChanged() const;
    /** @brief Executes post-commit synchronization across model representations and panes. */
    void onPropertyEditorModelChanged() const;
    /** @brief Clears property editor selection/bindings during lifecycle resets. */
    void clearPropertyEditorSelection() const;
    /** @brief Binds a DataDefinition selected from the inspector tree to the property editor. */
    void bindDataDefinitionFromInspector(ModelDataDefinition* dataDefinition, QObject* graphicalObject = nullptr) const;
    /** @brief Reports whether the deferred global refresh pipeline is active. */
    bool isPostCommitPipelineActive() const;

private:
    // Keep direct access to the property browser used by this controller.
    ObjectPropertyBrowser* _propertyBrowser;
    // Keep direct access to the graphical view used for selection inspection.
    ModelGraphicsView* _graphicsView;
    // Keep direct access to property-editor dependencies required for activation.
    GenesysKernel::PropertyEditorGenesys* _propertyGenesys;
    std::map<GenesysKernel::SimulationControl*, DataComponentProperty*>* _propertyList;
    std::map<GenesysKernel::SimulationControl*, DataComponentEditor*>* _propertyEditorUI;
    std::map<GenesysKernel::SimulationControl*, ComboBoxEnum*>* _propertyBox;

    // Keep narrow callbacks for MainWindow-owned update methods.
    std::function<void()> _markModelChanged;
    std::function<void(bool)> _actualizeModelComponents;
    std::function<void(bool)> _actualizeModelDataDefinitions;
    std::function<bool()> _createModelImage;
    std::function<void()> _actualizeTabPanes;
    std::function<void()> _actualizeActions;

    // Coalesce and serialize heavy refresh requests after property commits.
    mutable bool _isGlobalRefreshQueued = false;
    mutable bool _isGlobalRefreshRunning = false;
    mutable bool _pendingGlobalRefresh = false;
    // Coalesce deferred selection synchronization while commit/refresh is active.
    mutable bool _isDeferredSelectionSyncScheduled = false;

    void _runGlobalRefresh() const;
};

#endif // PROPERTYEDITORCONTROLLER_H
