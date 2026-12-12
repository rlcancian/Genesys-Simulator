#ifndef OBJECTPROPERTYBROWSER_H
#define OBJECTPROPERTYBROWSER_H

#include <map>
#include <vector>
#include <set>
#include <functional>

#include <QObject>
#include <QBrush>
#include <QPen>
#include <QPointer>
#include <QMap>
#include <QSet>
#include <QStringList>
#include <QContextMenuEvent>
#include <QGraphicsItem>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QVariant>

#include "qtpropertybrowser/qttreepropertybrowser.h"
#include "qtpropertybrowser/qtvariantproperty.h"
#include "qtpropertybrowser/qtpropertymanager.h"
#include "qtpropertybrowser/qteditorfactory.h"

class DataComponentProperty;
class ModelGraphicsScene;
class GuiExtensionManager;
#include "DataComponentEditor.h"
#include "ComboBoxEnum.h"

#include "../../../../kernel/simulator/model/ModelDataDefinition.h"
#include "kernel/simulator/PropertyGenesys.h"
#include "kernel/simulator/GenesysPropertyIntrospection.h"

class ObjectPropertyBrowser : public QtTreePropertyBrowser {
    Q_OBJECT

public:
    explicit ObjectPropertyBrowser(QWidget* parent = nullptr);
    using ModelChangedCallback = std::function<void()>;

    void setActiveObject(
        QObject *obj,
        ModelDataDefinition* mdd = nullptr,
        const QSet<QString>& graphicallyRepresentedModelObjects = {},
        const QSet<QString>& editableModelObjects = {},
        GenesysKernel::PropertyEditorGenesys* peg = nullptr,
        std::map<GenesysKernel::SimulationControl*, DataComponentProperty*>* pl = nullptr,
        std::map<GenesysKernel::SimulationControl*, DataComponentEditor*>* peUI = nullptr,
        std::map<GenesysKernel::SimulationControl*, ComboBoxEnum*>* pb = nullptr
        );
    void setActiveGraphicsItem(QGraphicsItem* item);

    void clearCurrentlyConnectedObject();
    void setModelChangedCallback(ModelChangedCallback callback);
    void setModelScene(ModelGraphicsScene* scene);
    void setGuiExtensionManager(GuiExtensionManager* manager);
    bool isCommitPipelineBusy() const;
    void refreshAfterUndo();

private:
    enum class ActiveMode {
        None,
        KernelObject,
        GraphicsItem
    };

    enum class BindingKind {
        Kernel,
        GraphicsVariant,
        GraphicsEnum
    };

    struct Binding {
        BindingKind kind = BindingKind::Kernel;
        ModelDataDefinition* owner = nullptr;
        GenesysKernel::SimulationControl* control = nullptr;
        GenesysKernel::GenesysPropertyDescriptor descriptor;
        bool isObjectSelector = false;
        bool isModelObjectAction = false;
        bool isObjectListAction = false;
        bool isListItemAction = false;
        bool isMultilineTextAction = false;
        int listElementIndex = -1;
        QGraphicsItem* graphicsItem = nullptr;
        bool graphicsRequiresCommit = false;
        std::function<void(const QVariant&)> graphicsVariantSetter;
        std::function<void(int)> graphicsEnumSetter;
    };

    struct ModelObjectRelation {
        bool exists = false;
        bool internal = false;
        std::string key;
        ModelDataDefinition* dataDefinition = nullptr;
    };

    struct ObjectListAction {
        enum class Kind {
            None,
            CreateNew,
            SetCurrentType,
            MoveUp,
            MoveDown,
            Remove
        };

        Kind kind = Kind::None;
        std::string typeName;
    };

    struct ModelObjectAction {
        enum class Kind {
            None,
            SetReference,
            CreateNew,
            SelectAndEdit,
            RemoveReference
        };

        Kind kind = Kind::None;
        std::string objectValue;
        std::string typeName;
    };

private:
    // Ensure the property browser infrastructure is created exactly once.
    void _ensureBrowserInfrastructure();
    void _notifyModelChangeApplied();
    void _clearAll();
    void _rebuildProperties();
    void _populateKernelProperties(ModelDataDefinition* mdd);
    void _populateGraphicsProperties(QGraphicsItem* item);
    void _appendDescriptorRecursively(
        QtProperty* parent,
        GenesysKernel::SimulationControl* control,
        std::set<const GenesysKernel::SimulationControl*>& recursionPath,
        int depth = 0
        );

    QtProperty* _createLeafProperty(const GenesysKernel::GenesysPropertyDescriptor& desc);
    QtProperty* _createObjectListProperty(
        GenesysKernel::SimulationControl* control,
        const GenesysKernel::GenesysPropertyDescriptor& desc,
        std::set<const GenesysKernel::SimulationControl*>& recursionPath,
        int depth
        );
    QtProperty* _createModelObjectActionProperty(const GenesysKernel::GenesysPropertyDescriptor& desc);
    bool _isObjectListProperty(const GenesysKernel::GenesysPropertyDescriptor& desc) const;
    bool _isKernelEditingEnabled(const GenesysKernel::GenesysPropertyDescriptor& desc) const;
    bool _hasGraphicalRepresentation(const GenesysKernel::GenesysPropertyDescriptor& desc) const;
    bool _isModelObjectActionProperty(const GenesysKernel::GenesysPropertyDescriptor& desc, GenesysKernel::SimulationControl* control) const;
    ModelObjectRelation _relationForDataDefinition(ModelDataDefinition* dataDefinition) const;
    ModelDataDefinition* _referencedModelDataDefinition(const Binding& binding) const;
    QString _modelObjectTypeName(const GenesysKernel::GenesysPropertyDescriptor& desc) const;
    QString _defaultModelObjectName(const GenesysKernel::GenesysPropertyDescriptor& desc, const std::string& concreteTypeName = "") const;
    bool _isRegisteredModelDataDefinition(ModelDataDefinition* dataDefinition) const;
    void _materializeAffectedModelDataDefinitions(ModelDataDefinition* referencedDataDefinition = nullptr) const;
    bool _createNewListElementForProperty(QtProperty* property, const std::string& typeName = "");
    bool _moveListItem(QtProperty* property, int destination);
    bool _removeListItem(QtProperty* property);
    void _applyPositionalListChange();
    bool _setCurrentListElementTypeForProperty(QtProperty* property, const std::string& typeName);
    bool _createModelObjectForProperty(QtProperty* property, const std::string& typeName = "");
    bool _setModelObjectReferenceForProperty(QtProperty* property, const QString& objectName);
    bool _selectModelObjectForProperty(QtProperty* property);
    bool _removeModelObjectReferenceForProperty(QtProperty* property);
    bool _deleteModelObjectForProperty(QtProperty* property);
    bool _applyObjectListSelection(QtProperty* property, int value);
    bool _applyModelObjectReferenceSelection(QtProperty* property, int value);
    void _synchronizeGraphicalModelDataDefinitionsNow() const;
    QtVariantProperty* _createGraphicsVariantProperty(
        const QString& name,
        int variantType,
        const QVariant& value,
        std::function<void(const QVariant&)> setter,
        bool requiresCommit = false,
        bool enabled = true
        );
    QtProperty* _createGraphicsEnumProperty(
        const QString& name,
        const QStringList& choices,
        int value,
        std::function<void(int)> setter,
        bool enabled = true
        );
    void _appendCommonGraphicsProperties(QtProperty* group, QGraphicsItem* item);
    void _appendPenProperties(QtProperty* group, const QPen& pen, std::function<void(const QPen&)> setter);
    void _appendBrushProperties(QtProperty* group, const QBrush& brush, std::function<void(const QBrush&)> setter);
    void _notifyGraphicsChangeApplied(QGraphicsItem* item);
    QVariant _toVariant(const GenesysKernel::GenesysPropertyDescriptor& desc) const;
    std::string _fromVariant(const GenesysKernel::GenesysPropertyDescriptor& desc, const QVariant& value) const;
    int _enumIndexFor(const GenesysKernel::GenesysPropertyDescriptor& desc) const;
    QStringList _toQStringList(const std::vector<std::string>& values) const;
    bool _hasSpecializedEditor(const GenesysKernel::GenesysPropertyDescriptor& desc) const;
    QString _specializedEditorActionText(const GenesysKernel::GenesysPropertyDescriptor& desc) const;

    bool _openSpecializedEditorForCurrentItem();
    bool _openSpecializedEditor(QtProperty* property);
    bool _openTextDialogEditor(const Binding& binding, bool compactEditor);
    bool _openMultilineTextDialogEditor(const Binding& binding);
    bool _openExpressionBuilder(QtProperty* property, const Binding& binding);
    bool _createObjectForProperty(QtProperty* property);

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    // Guard against reentrant callback chains during property rebuild and notification.
    bool _isRebuildingProperties = false;
    // Guard against nested model-change notifications triggered by editor callbacks.
    bool _isNotifyingModelChange = false;
    // Keep track of pending rebuild requests raised during guarded execution.
    bool _pendingRebuild = false;
    // Coalesce queued rebuild dispatches while one deferred rebuild request is already scheduled.
    bool _isDeferredRebuildScheduled = false;
    // Coalesce queued model-change callbacks while one deferred dispatch is already scheduled.
    bool _isDeferredModelChangedScheduled = false;
    // Prevent recursive handling when a multiline text action resets its combo-box selection.
    bool _isHandlingMultilineTextAction = false;

private:
    // Execute property rebuild with reentrancy suppression and deferred retry support.
    void _rebuildPropertiesGuarded();
    // Request a deferred rebuild after current signal/slot stack finishes.
    void _scheduleDeferredRebuild();
    // Request a deferred model-changed callback after current signal/slot stack finishes.
    void _scheduleDeferredModelChangedCallback();
    // Check whether active editor bindings are currently valid before mutating model state.
    bool _hasValidActiveBindingContext(QtProperty* property = nullptr) const;

private:
    // Track the selected graphical object safely in case Qt destroys it during callbacks.
    QPointer<QObject> _graphicalObject = nullptr;
    QPointer<ModelGraphicsScene> _modelScene = nullptr;
    GuiExtensionManager* _guiExtensionManager = nullptr;
    QGraphicsItem* _graphicalItem = nullptr;
    ModelDataDefinition* _modelObject = nullptr;
    ActiveMode _activeMode = ActiveMode::None;
    QSet<QString> _graphicallyRepresentedModelObjects;
    QSet<QString> _editableModelObjects;
    bool _activeKernelObjectReadOnly = false;
    GenesysKernel::PropertyEditorGenesys* _propertyEditor = nullptr;

    std::map<GenesysKernel::SimulationControl*, DataComponentProperty*>* _propertyList = nullptr;
    std::map<GenesysKernel::SimulationControl*, DataComponentEditor*>* _propertyEditorUI = nullptr;
    std::map<GenesysKernel::SimulationControl*, ComboBoxEnum*>* _propertyBox = nullptr;

    QtVariantPropertyManager* _variantManager = nullptr;
    QtGroupPropertyManager* _groupManager = nullptr;
    QtEnumPropertyManager* _enumManager = nullptr;

    QtVariantEditorFactory* _variantFactory = nullptr;
    QtEnumEditorFactory* _enumFactory = nullptr;
    // Track whether factories were already bound to managers in the browser.
    bool _browserInfrastructureBound = false;

    QMap<QtProperty*, Binding> _bindings;
    QMap<QtProperty*, QStringList> _enumNames;
    QMap<QtProperty*, std::vector<ObjectListAction>> _objectListActions;
    GenesysKernel::SimulationControl* _pendingListSelection = nullptr;
    int _pendingListSelectionIndex = -1;
    QMap<QtProperty*, std::vector<ModelObjectAction>> _modelObjectActions;
    ModelChangedCallback _modelChangedCallback;

private:
    bool _requiresCommitConfirmation(const Binding& binding) const;
    bool _applyVariantChange(QtProperty* property, const QVariant& value, bool committed,
                             bool specializedEditorCommit = false);
    bool _applyGraphicsVariantChange(QtProperty* property, const QVariant& value, bool committed);
    bool _applyGraphicsEnumChange(QtProperty* property, int value);

private slots:
    void valueChanged(QtProperty *property, const QVariant &value);
    void enumValueChanged(QtProperty *property, int value);
    void onVariantEditorCommitted(QtProperty* property, const QVariant& committedValue = QVariant());

public slots:
    void objectUpdated();
};

#endif // OBJECTPROPERTYBROWSER_H
