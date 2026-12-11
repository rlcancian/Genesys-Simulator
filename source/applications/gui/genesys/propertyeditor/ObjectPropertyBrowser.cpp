#include "ObjectPropertyBrowser.h"
#include "../GuiScopeTrace.h"
#include "../animations/AnimationCounter.h"
#include "../animations/AnimationPlaceholder.h"
#include "../animations/AnimationTimer.h"
#include "../animations/AnimationVariable.h"
#include "../actions/DeleteUndoCommand.h"
#include "../codeeditor/CodeEditor.h"
#include "../tools/expressionbuilder/ExpressionBuilder.h"
#include "../graphicals/GraphicalModelDataDefinition.h"
#include "../graphicals/GraphicalModelComponent.h"
#include "../graphicals/ModelGraphicsScene.h"
#include "../services/GraphicalModelBuilder.h"
#include "../extensions/GuiExtensionManager.h"

#include <map>
#include <set>
#include <sstream>
#include <exception>
#include <utility>
#include <algorithm>
#include <memory>

#include <QSignalBlocker>
#include <QBrush>
#include <QColor>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFont>
#include <QFontDatabase>
#include <QGraphicsEllipseItem>
#include <QGraphicsItemGroup>
#include <QGraphicsLineItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QMenu>
#include <QComboBox>
#include <QStandardItemModel>
#include <QDebug>
#include <QEvent>
#include <QMetaObject>
#include <QLineEdit>
#include <QMessageBox>
#include <QAbstractSpinBox>
#include <QDoubleSpinBox>
#include <QLocale>
#include <QTimer>
#include <QKeyEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QHash>
#include <QUndoStack>
#include <QVBoxLayout>

using namespace GenesysKernel;

#include "../../../../kernel/simulator/model/Model.h"
#include "../../../../kernel/simulator/model/ModelComponent.h"
#include "../../../../kernel/simulator/model/ModelDataManager.h"
#include "../extensions/GuiExtensionPluginCatalog.h"
#include "../../../../kernel/simulator/model/ModelManager.h"
#include "kernel/simulator/Simulator.h"

namespace {
// Code editors own their editing workflow; the expression builder is optional.
bool requiresDedicatedEditor(const GenesysPropertyDescriptor& desc) {
    return desc.technicalTypeName == Util::TypeOf<GenesysKernel::SourceCodeString>()
        || desc.editorHint == SimulationControlEditorHint::CodeEditor;
}

class ListAwareEnumEditorFactory final : public QtEnumEditorFactory {
public:
    explicit ListAwareEnumEditorFactory(QObject* parent) : QtEnumEditorFactory(parent) {}
    std::function<void(QtProperty*, QComboBox*)> configureEditor;
protected:
    QWidget* createEditor(QtEnumPropertyManager* manager, QtProperty* property, QWidget* parent) override {
        QWidget* editor = QtEnumEditorFactory::createEditor(manager, property, parent);
        if (configureEditor) configureEditor(property, qobject_cast<QComboBox*>(editor));
        return editor;
    }
};

class ListMoveUndoCommand final : public QUndoCommand {
public:
    ListMoveUndoCommand(int from, int to, std::function<void(int, int)> apply)
        : _from(from), _to(to), _apply(std::move(apply)) { setText(QStringLiteral("Mover item da lista")); }
    void undo() override { _apply(_to, _from); }
    void redo() override { _apply(_from, _to); }
private:
    int _from;
    int _to;
    std::function<void(int, int)> _apply;
};

constexpr int kSourceCodePreviewContentLines = 4;
constexpr int kSourceCodeCompactEditorLines = 5;

QString normalizeMultilineText(const QString& text) {
    QString normalized = text;
    normalized.replace("\r\n", "\n");
    normalized.replace('\r', '\n');
    return normalized;
}

QString sourceCodePreviewText(const std::string& sourceCode) {
    const QString normalized = normalizeMultilineText(QString::fromStdString(sourceCode));
    if (normalized.isEmpty()) {
        return normalized;
    }

    const QStringList lines = normalized.split('\n');
    if (lines.size() <= kSourceCodePreviewContentLines) {
        return normalized;
    }

    QStringList previewLines = lines.mid(0, kSourceCodePreviewContentLines);
    // Keep the tree cell short so the property browser shows a compact preview instead of the whole file.
    previewLines << QString("... (%1 more lines)").arg(lines.size() - kSourceCodePreviewContentLines);
    return previewLines.join('\n');
}

void configureSourceCodeEditor(CodeEditor* editor, bool compactEditor) {
    if (editor == nullptr) {
        return;
    }

    // Use a fixed-pitch editor so Gro source stays line-oriented and easy to scan.
    editor->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    editor->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    editor->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    editor->setTabStopDistance(editor->fontMetrics().horizontalAdvance(QLatin1Char(' ')) * 4);

    if (compactEditor) {
        // Keep the quick SourceCode editor compact and let the scrollbar expose the rest.
        const int lineHeight = editor->fontMetrics().lineSpacing();
        const int frameHeight = editor->frameWidth() * 2;
        const int marginHeight = static_cast<int>(editor->document()->documentMargin() * 2.0);
        const int compactHeight = (lineHeight * kSourceCodeCompactEditorLines) + frameHeight + marginHeight + 8;
        editor->setFixedHeight(compactHeight);
        editor->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }
}

void configureMultilineTextEditor(QPlainTextEdit* editor) {
    if (editor == nullptr) {
        return;
    }

    // Keep the multiline text editor lightweight: plain text only, no line numbers, no code chrome.
    editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    editor->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    editor->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    editor->setTabStopDistance(editor->fontMetrics().horizontalAdvance(QLatin1Char(' ')) * 4);
}

class CommitAwareVariantEditorFactory final : public QtVariantEditorFactory {
public:
    using CommitCallback = std::function<void(QtProperty*, const QVariant&)>;
    using EditorCreationFilter = std::function<bool(QtProperty*)>;
    // Returns true for numeric editors that must commit spin-button changes immediately.
    using NumericEditorConfigurator = std::function<bool(QtProperty*, QAbstractSpinBox*)>;

    struct EditorState {
        QtVariantPropertyManager* manager = nullptr;
        QtProperty* property = nullptr;
        QWidget* editor = nullptr;
        QVariant originalValue;
        QVariant lastCommittedValue;
        bool suppressCommit = false;
    };

    explicit CommitAwareVariantEditorFactory(QObject* parent = nullptr)
        : QtVariantEditorFactory(parent) {}

    void setCommitCallback(CommitCallback callback) {
        _commitCallback = std::move(callback);
    }

    void setEditorCreationFilter(EditorCreationFilter filter) {
        _editorCreationFilter = std::move(filter);
    }

    void setNumericEditorConfigurator(NumericEditorConfigurator configure) {
        _numericEditorConfigurator = std::move(configure);
    }

protected:
    QWidget* createEditor(QtVariantPropertyManager* manager, QtProperty* property, QWidget* parent) override {
        if (_editorCreationFilter != nullptr && !_editorCreationFilter(property)) {
            return nullptr;
        }
        QWidget* editor = QtVariantEditorFactory::createEditor(manager, property, parent);
        if (editor == nullptr || _commitCallback == nullptr) {
            return editor;
        }

        // Numeric Qt property editors are spin boxes containing an internal QLineEdit.
        // Detect the semantic editor first so localized display text never crosses the
        // commit boundary as a QString (for example "0,18" under pt_BR).
        QAbstractSpinBox* spinBox = qobject_cast<QAbstractSpinBox*>(editor);
        if (spinBox == nullptr) {
            spinBox = editor->findChild<QAbstractSpinBox*>();
        }
        if (spinBox != nullptr) {
            const bool liveCommit = _numericEditorConfigurator
                && _numericEditorConfigurator(property, spinBox);
            _registerEditor(spinBox, manager, property, editor);
            if (liveCommit) {
                if (auto* doubleEditor = qobject_cast<QDoubleSpinBox*>(spinBox)) {
                    // Keyboard tracking is disabled by QtDoubleEdit, so typed values commit
                    // once on interpretation while spin-button clicks commit immediately.
                    QObject::connect(doubleEditor, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                        this, [this, callback = _commitCallback, property, spinBox](double value) {
                            auto state = _editorStates.find(spinBox);
                            if (state == _editorStates.end() || state.value().suppressCommit) return;
                            const QVariant numericValue(value);
                            if (state.value().lastCommittedValue == numericValue) return;
                            state.value().lastCommittedValue = numericValue;
                            callback(property, numericValue);
                        });
                }
            }
            if (QLineEdit* spinLineEdit = spinBox->findChild<QLineEdit*>()) {
                spinLineEdit->installEventFilter(this);
            }
            QObject::connect(spinBox, &QAbstractSpinBox::editingFinished, this, [this, callback = _commitCallback, property, spinBox]() {
                const auto stateIt = _editorStates.find(spinBox);
                if (stateIt != _editorStates.end() && stateIt.value().suppressCommit) {
                    stateIt.value().suppressCommit = false;
                    return;
                }
                spinBox->interpretText();
                const QVariant value = spinBox->property("value");
                auto state = _editorStates.find(spinBox);
                if (state != _editorStates.end()) {
                    if (state.value().lastCommittedValue == value) return;
                    state.value().lastCommittedValue = value;
                }
                callback(property, value);
            });
            return editor;
        }

        QLineEdit* lineEdit = qobject_cast<QLineEdit*>(editor);
        if (lineEdit == nullptr) {
            lineEdit = editor->findChild<QLineEdit*>();
        }
        if (lineEdit != nullptr) {
            _registerEditor(lineEdit, manager, property, editor);
            QObject::connect(lineEdit, &QLineEdit::editingFinished, editor, [this, callback = _commitCallback, property, lineEdit]() {
                const auto stateIt = _editorStates.find(lineEdit);
                if (stateIt != _editorStates.end() && stateIt.value().suppressCommit) {
                    stateIt.value().suppressCommit = false;
                    return;
                }
                callback(property, QVariant(lineEdit->text()));
            });
        }

        return editor;
    }

    bool eventFilter(QObject* watched, QEvent* event) override {
        QObject* stateOwner = watched;
        auto stateIt = _editorStates.find(stateOwner);
        if (stateIt == _editorStates.end()) {
            // Key events for a spin box are commonly delivered to its internal line edit.
            // Resolve that child back to the registered numeric editor so Escape keeps the
            // existing cancel semantics without registering a second commit source.
            if (auto* lineEdit = qobject_cast<QLineEdit*>(watched)) {
                if (auto* parentSpinBox = qobject_cast<QAbstractSpinBox*>(lineEdit->parentWidget())) {
                    stateOwner = parentSpinBox;
                    stateIt = _editorStates.find(stateOwner);
                }
            }
        }
        if (stateIt == _editorStates.end()) {
            return QtVariantEditorFactory::eventFilter(watched, event);
        }

        if (event->type() == QEvent::KeyPress) {
            auto* keyEvent = static_cast<QKeyEvent*>(event);
            if (keyEvent->key() == Qt::Key_Escape) {
                stateIt.value().suppressCommit = true;
                _restoreEditorValue(stateOwner, stateIt.value());
                if (stateIt.value().editor != nullptr) {
                    stateIt.value().editor->clearFocus();
                    if (QWidget* parentWidget = stateIt.value().editor->parentWidget()) {
                        parentWidget->setFocus();
                    }
                }
                return true;
            }
        }

        return QtVariantEditorFactory::eventFilter(watched, event);
    }

private:
    void _registerEditor(QWidget* watched, QtVariantPropertyManager* manager, QtProperty* property, QWidget* editor) {
        if (watched == nullptr) {
            return;
        }

        const QVariant original = manager != nullptr && property != nullptr
            ? manager->value(property) : QVariant();
        _editorStates.insert(watched, EditorState{manager, property, editor, original, original, false});
        watched->installEventFilter(this);
        QObject::connect(watched, &QObject::destroyed, this, [this, watched]() {
            _editorStates.remove(watched);
        });
    }

    void _restoreEditorValue(QObject* watched, const EditorState& state) {
        if (watched == nullptr || state.manager == nullptr || state.property == nullptr) {
            return;
        }

        const QVariant restoredValue = state.originalValue.isValid() ? state.originalValue : state.manager->value(state.property);
        if (QLineEdit* lineEdit = qobject_cast<QLineEdit*>(watched)) {
            QSignalBlocker managerBlocker(state.manager);
            QSignalBlocker blocker(lineEdit);
            state.manager->setValue(state.property, restoredValue);
            lineEdit->setText(restoredValue.toString());
            return;
        }

        if (QAbstractSpinBox* spinBox = qobject_cast<QAbstractSpinBox*>(watched)) {
            QSignalBlocker managerBlocker(state.manager);
            QSignalBlocker blocker(spinBox);
            state.manager->setValue(state.property, restoredValue);
            spinBox->setProperty("value", restoredValue);
        }
    }

    CommitCallback _commitCallback;
    EditorCreationFilter _editorCreationFilter;
    NumericEditorConfigurator _numericEditorConfigurator;
    QHash<QObject*, EditorState> _editorStates;
};

QString graphicsItemTypeName(QGraphicsItem* item) {
    if (dynamic_cast<QGraphicsLineItem*>(item) != nullptr) {
        return "Line";
    }
    if (dynamic_cast<QGraphicsRectItem*>(item) != nullptr) {
        return "Rectangle";
    }
    if (dynamic_cast<QGraphicsEllipseItem*>(item) != nullptr) {
        return "Ellipse";
    }
    if (dynamic_cast<QGraphicsPolygonItem*>(item) != nullptr) {
        return "Polygon";
    }
    if (dynamic_cast<QGraphicsTextItem*>(item) != nullptr) {
        return "Text";
    }
    if (dynamic_cast<QGraphicsItemGroup*>(item) != nullptr) {
        return "Group";
    }
    return "Graphics item";
}

QStringList penStyleNames() {
    return {"No Pen", "Solid", "Dash", "Dot", "Dash Dot", "Dash Dot Dot"};
}

Qt::PenStyle penStyleFromIndex(int index) {
    switch (index) {
    case 0:
        return Qt::NoPen;
    case 2:
        return Qt::DashLine;
    case 3:
        return Qt::DotLine;
    case 4:
        return Qt::DashDotLine;
    case 5:
        return Qt::DashDotDotLine;
    case 1:
    default:
        return Qt::SolidLine;
    }
}

int indexFromPenStyle(Qt::PenStyle style) {
    switch (style) {
    case Qt::NoPen:
        return 0;
    case Qt::DashLine:
        return 2;
    case Qt::DotLine:
        return 3;
    case Qt::DashDotLine:
        return 4;
    case Qt::DashDotDotLine:
        return 5;
    case Qt::SolidLine:
    default:
        return 1;
    }
}

QString polygonToString(const QPolygonF& polygon) {
    QStringList points;
    for (const QPointF& point : polygon) {
        points << QString("%1,%2").arg(point.x(), 0, 'f', 4).arg(point.y(), 0, 'f', 4);
    }
    return points.join("; ");
}

QPolygonF polygonFromString(const QString& text, bool* ok) {
    QPolygonF polygon;
    bool parsed = true;
    const QStringList pointTokens = text.split(";", Qt::SkipEmptyParts);
    for (const QString& pointToken : pointTokens) {
        const QStringList coordinates = pointToken.trimmed().split(",");
        if (coordinates.size() != 2) {
            parsed = false;
            continue;
        }
        bool xOk = false;
        bool yOk = false;
        const qreal x = coordinates.at(0).trimmed().toDouble(&xOk);
        const qreal y = coordinates.at(1).trimmed().toDouble(&yOk);
        if (!xOk || !yOk) {
            parsed = false;
            continue;
        }
        polygon << QPointF(x, y);
    }

    if (ok != nullptr) {
        *ok = parsed && !polygon.isEmpty();
    }
    return polygon;
}
} // namespace

ObjectPropertyBrowser::ObjectPropertyBrowser(QWidget* parent)
    : QtTreePropertyBrowser(parent) {
    // Initialize browser managers/factories once before the first clear/rebuild.
    _ensureBrowserInfrastructure();

    _clearAll();

    setResizeMode(QtTreePropertyBrowser::Interactive);
    setAccessibleDescription("Editor for model elements");
    setHeaderVisible(true);
    setIndentation(10);
    setRootIsDecorated(true);
    setAlternatingRowColors(true);
}

void ObjectPropertyBrowser::_ensureBrowserInfrastructure() {
    // Keep a trace for one-time browser infrastructure setup diagnostics.
    const GuiScopeTrace scopeTrace("ObjectPropertyBrowser::_ensureBrowserInfrastructure", this);

    if (_variantManager == nullptr) {
        // Create the variant manager only once and keep QObject parent ownership.
        _variantManager = new QtVariantPropertyManager(this);
        connect(
            _variantManager,
            SIGNAL(valueChanged(QtProperty*,QVariant)),
            this,
            SLOT(valueChanged(QtProperty*,QVariant))
            );
    }

    if (_groupManager == nullptr) {
        // Create the group manager only once for grouped properties.
        _groupManager = new QtGroupPropertyManager(this);
    }

    if (_enumManager == nullptr) {
        // Create the enum manager only once and connect value notifications once.
        _enumManager = new QtEnumPropertyManager(this);
        connect(
            _enumManager,
            SIGNAL(valueChanged(QtProperty*,int)),
            this,
            SLOT(enumValueChanged(QtProperty*,int))
            );
    }

    if (_variantFactory == nullptr) {
        // Preserve commit-aware variant editor factory behavior with one-time creation.
        auto* commitFactory = new CommitAwareVariantEditorFactory(this);
        commitFactory->setCommitCallback([this](QtProperty* property, const QVariant& committedValue) {
            onVariantEditorCommitted(property, committedValue);
        });
        commitFactory->setEditorCreationFilter([this](QtProperty* property) {
            const auto binding = _bindings.find(property);
            return binding == _bindings.end() || !requiresDedicatedEditor(binding.value().descriptor);
        });
        commitFactory->setNumericEditorConfigurator([this](QtProperty* property, QAbstractSpinBox* editor) {
            // Network relation probabilities are canonical decimal values (not locale-formatted text).
            // In pt_BR, a dot typed into an inherited spin box can be treated as a group separator,
            // silently turning 0.25 into 25. Reject grouping on this bounded numeric editor.
            const auto binding = _bindings.constFind(property);
            if (binding == _bindings.constEnd() || binding->kind != BindingKind::GraphicsVariant
                || property->propertyName() != QStringLiteral("Probability")) return false;
            auto* doubleEditor = qobject_cast<QDoubleSpinBox*>(editor);
            if (doubleEditor == nullptr) return false;
            QLocale locale = QLocale::c();
            locale.setNumberOptions(locale.numberOptions() | QLocale::RejectGroupSeparator);
            doubleEditor->setLocale(locale);
            doubleEditor->setGroupSeparatorShown(false);
            return true;
        });
        _variantFactory = commitFactory;
    }

    if (_enumFactory == nullptr) {
        auto* listFactory = new ListAwareEnumEditorFactory(this);
        listFactory->configureEditor = [this](QtProperty* property, QComboBox* editor) {
            const auto binding = _bindings.constFind(property);
            if (binding == _bindings.constEnd() || !binding->isListItemAction || editor == nullptr) return;
            auto* model = qobject_cast<QStandardItemModel*>(editor->model());
            if (model == nullptr || editor->count() != 3) return;
            model->item(1)->setEnabled(binding->listElementIndex > 0);
            model->item(2)->setEnabled(binding->listElementIndex + 1 < static_cast<int>(binding->descriptor.choices.size()));
        };
        _enumFactory = listFactory;
    }

    // Bind manager/factory pairs only once to keep browser infrastructure idempotent.
    if (!_browserInfrastructureBound
        && _variantManager != nullptr
        && _variantFactory != nullptr
        && _enumManager != nullptr
        && _enumFactory != nullptr) {
        setFactoryForManager(_variantManager, _variantFactory);
        setFactoryForManager(_enumManager, _enumFactory);
        _browserInfrastructureBound = true;
    }
}

void ObjectPropertyBrowser::_clearAll() {
    // Adds scoped tracing for critical Property Editor crash-diagnosis paths.
    const GuiScopeTrace scopeTrace("ObjectPropertyBrowser::_clearAll", this);
    // Ensure infrastructure is available while clearing only transient browser content.
    _ensureBrowserInfrastructure();
    clear();
    _bindings.clear();
    _enumNames.clear();
    _objectListActions.clear();
    _modelObjectActions.clear();
}

void ObjectPropertyBrowser::clearCurrentlyConnectedObject() {
    // Adds scoped tracing for critical Property Editor crash-diagnosis paths.
    const GuiScopeTrace scopeTrace("ObjectPropertyBrowser::clearCurrentlyConnectedObject", this);
    // Fully detach object/editor pointers before clearing UI bindings.
    _graphicalObject = nullptr;
    _graphicalItem = nullptr;
    _modelObject = nullptr;
    _activeMode = ActiveMode::None;
    _graphicallyRepresentedModelObjects.clear();
    _editableModelObjects.clear();
    _activeKernelObjectReadOnly = false;
    _propertyEditor = nullptr;
    _pendingListSelection = nullptr;
    _pendingListSelectionIndex = -1;
    _isRebuildingProperties = false;
    _isNotifyingModelChange = false;
    _pendingRebuild = false;
    _isDeferredRebuildScheduled = false;
    _isDeferredModelChangedScheduled = false;
    // Logs binding state reset to correlate object detachment with rebuild activity.
    qInfo() << "[PropertyEditor] clearCurrentlyConnectedObject state graphical=" << static_cast<void*>(_graphicalObject.data())
            << " model=" << static_cast<void*>(_modelObject)
            << " rebuilding=" << _isRebuildingProperties
            << " notifying=" << _isNotifyingModelChange
            << " pendingRebuild=" << _pendingRebuild;
    _clearAll();
}

void ObjectPropertyBrowser::setModelChangedCallback(ModelChangedCallback callback) {
    _modelChangedCallback = std::move(callback);
}

void ObjectPropertyBrowser::setModelScene(ModelGraphicsScene* scene) {
    _modelScene = scene;
}

void ObjectPropertyBrowser::setGuiExtensionManager(GuiExtensionManager* manager) {
    _guiExtensionManager = manager;
}

void ObjectPropertyBrowser::refreshAfterUndo() {
    _notifyModelChangeApplied();
}

bool ObjectPropertyBrowser::isCommitPipelineBusy() const {
    return _isRebuildingProperties
        || _isNotifyingModelChange
        || _pendingRebuild
        || _isDeferredRebuildScheduled
        || _isDeferredModelChangedScheduled;
}

void ObjectPropertyBrowser::setActiveObject(
    QObject *obj,
    ModelDataDefinition* mdd,
    const QSet<QString>& graphicallyRepresentedModelObjects,
    const QSet<QString>& editableModelObjects,
    PropertyEditorGenesys* peg,
    std::map<GenesysKernel::SimulationControl*, DataComponentProperty*>* pl,
    std::map<GenesysKernel::SimulationControl*, DataComponentEditor*>* peUI,
    std::map<GenesysKernel::SimulationControl*, ComboBoxEnum*>* pb
    ) {
    // Adds scoped tracing for critical Property Editor crash-diagnosis paths.
    const GuiScopeTrace scopeTrace("ObjectPropertyBrowser::setActiveObject", this);
    // Always detach stale bindings first to avoid stale-pointer use during rebinding.
    clearCurrentlyConnectedObject();

    // Logs new active binding pointers and state for selection-to-editor diagnostics.
    qInfo() << "[PropertyEditor] setActiveObject bind graphical=" << static_cast<void*>(obj)
            << " model=" << static_cast<void*>(mdd)
            << " rebuilding=" << _isRebuildingProperties
            << " notifying=" << _isNotifyingModelChange
            << " pendingRebuild=" << _pendingRebuild;
    // Bind the new active object and editor dependencies for the next safe rebuild.
    _graphicalObject = obj;
    _graphicalItem = dynamic_cast<QGraphicsItem*>(obj);
    _modelObject = mdd;
    _activeMode = (mdd != nullptr) ? ActiveMode::KernelObject : ActiveMode::None;
    _graphicallyRepresentedModelObjects = graphicallyRepresentedModelObjects;
    _editableModelObjects = editableModelObjects;
    _activeKernelObjectReadOnly = false;
    const bool activeModelObjectIsComponent = dynamic_cast<ModelComponent*>(mdd) != nullptr;
    if (!activeModelObjectIsComponent) {
        auto* graphicalDataDefinition = dynamic_cast<GraphicalModelDataDefinition*>(obj);
        if (graphicalDataDefinition != nullptr) {
            if (graphicalDataDefinition->getDataDefinition() != nullptr) {
                ModelDataDefinition* definition = graphicalDataDefinition->getDataDefinition();
                const QString name = QString::fromStdString(definition->getName());
                const QString identity = QStringLiteral("@model-object:%1:%2")
                    .arg(QString::fromStdString(definition->getClassname()))
                    .arg(static_cast<qulonglong>(definition->getId()));
                graphicalDataDefinition->setEditableInPropertyEditor(
                    _editableModelObjects.contains(name) || _editableModelObjects.contains(identity));
            }
            _activeKernelObjectReadOnly = !graphicalDataDefinition->isEditableInPropertyEditor();
        } else if (mdd != nullptr) {
            // Inspector-driven editing may target a hidden GMDD, so read-only enforcement must
            // also work when there is no graphical QObject backing the selected data definition.
            const QString name = QString::fromStdString(mdd->getName());
            const QString identity = QStringLiteral("@model-object:%1:%2")
                .arg(QString::fromStdString(mdd->getClassname()))
                .arg(static_cast<qulonglong>(mdd->getId()));
            _activeKernelObjectReadOnly = !_editableModelObjects.contains(name)
                && !_editableModelObjects.contains(identity);
        }
    }
    _propertyEditor = peg;
    _propertyList = pl;
    _propertyEditorUI = peUI;
    _propertyBox = pb;

    // Rebuild once with guard logic so nested signals cannot recurse unsafely.
    _scheduleDeferredRebuild();
}

void ObjectPropertyBrowser::setActiveGraphicsItem(QGraphicsItem* item) {
    const GuiScopeTrace scopeTrace("ObjectPropertyBrowser::setActiveGraphicsItem", this);
    clearCurrentlyConnectedObject();

    if (item == nullptr) {
        return;
    }

    _graphicalItem = item;
    _graphicalObject = item->toGraphicsObject();
    _activeMode = ActiveMode::GraphicsItem;

    qInfo() << "[PropertyEditor] setActiveGraphicsItem bind item=" << static_cast<void*>(item)
            << " type=" << graphicsItemTypeName(item);

    _scheduleDeferredRebuild();
}

// Rebuild properties with explicit suppression of nested recursive rebuild execution.
void ObjectPropertyBrowser::_rebuildPropertiesGuarded() {
    // Adds scoped tracing for critical Property Editor crash-diagnosis paths.
    const GuiScopeTrace scopeTrace("ObjectPropertyBrowser::_rebuildPropertiesGuarded", this);
    // Logs guarded rebuild state transitions for crash-path observability.
    qInfo() << "[PropertyEditor] _rebuildPropertiesGuarded enter. graphical=" << static_cast<void*>(_graphicalObject.data())
            << " model=" << static_cast<void*>(_modelObject)
            << " rebuilding=" << _isRebuildingProperties
            << " notifying=" << _isNotifyingModelChange << " pending=" << _pendingRebuild;
    if (_isRebuildingProperties) {
        _pendingRebuild = true;
        qInfo() << "[PropertyEditor] _rebuildPropertiesGuarded deferred due to active rebuild";
        return;
    }

    _isRebuildingProperties = true;
    do {
        _pendingRebuild = false;
        _rebuildProperties();
    } while (_pendingRebuild);
    _isRebuildingProperties = false;
    qInfo() << "[PropertyEditor] _rebuildPropertiesGuarded exit";
}

void ObjectPropertyBrowser::_scheduleDeferredRebuild() {
    qInfo() << "[PropertyEditor] schedule deferred rebuild request. alreadyScheduled=" << _isDeferredRebuildScheduled
            << " rebuilding=" << _isRebuildingProperties << " notifying=" << _isNotifyingModelChange;
    if (_isRebuildingProperties || _isNotifyingModelChange) {
        _pendingRebuild = true;
    }
    if (_isDeferredRebuildScheduled) {
        return;
    }

    _isDeferredRebuildScheduled = true;
    QMetaObject::invokeMethod(this, [this]() {
        qInfo() << "[PropertyEditor] executing deferred rebuild";
        _isDeferredRebuildScheduled = false;
        if (!_hasValidActiveBindingContext()) {
            qWarning() << "[PropertyEditor] Deferred rebuild canceled due to invalid binding context";
            // A scene synchronization may have detached the selected GMDD.
            // There is then no rebuild to perform or wait for.
            _pendingRebuild = false;
            return;
        }
        _rebuildPropertiesGuarded();
    }, Qt::QueuedConnection);
}

void ObjectPropertyBrowser::_scheduleDeferredModelChangedCallback() {
    qInfo() << "[PropertyEditor] schedule deferred model-changed callback. alreadyScheduled="
            << _isDeferredModelChangedScheduled;
    if (_isDeferredModelChangedScheduled) {
        return;
    }

    _isDeferredModelChangedScheduled = true;
    QMetaObject::invokeMethod(this, [this]() {
        qInfo() << "[PropertyEditor] executing deferred model-changed callback. rebuildScheduled="
                << _isDeferredRebuildScheduled << " rebuilding=" << _isRebuildingProperties
                << " pendingRebuild=" << _pendingRebuild;
        _isDeferredModelChangedScheduled = false;
        if (_isRebuildingProperties || _pendingRebuild || _isDeferredRebuildScheduled) {
            qInfo() << "[PropertyEditor] deferring model-changed callback until rebuild stabilizes";
            _scheduleDeferredModelChangedCallback();
            return;
        }
        // The edit already committed. Scene synchronization may have removed
        // its old selection, but the document still needs its dirty/refresh
        // notification so that selecting another object works normally.
        QMetaObject::invokeMethod(this, [this]() {
            if (_isRebuildingProperties || _pendingRebuild || _isDeferredRebuildScheduled) {
                qInfo() << "[PropertyEditor] model-changed callback postponed one more turn due to pending rebuild";
                _scheduleDeferredModelChangedCallback();
                return;
            }
            if (_modelChangedCallback) {
                qInfo() << "[PropertyEditor] invoking model-changed callback after local rebuild stabilization";
                _modelChangedCallback();
            }
        }, Qt::QueuedConnection);
    }, Qt::QueuedConnection);
}

// Validate that active objects are still attached before applying property edits.
bool ObjectPropertyBrowser::_hasValidActiveBindingContext(QtProperty* property) const {
    if (_activeMode == ActiveMode::GraphicsItem) {
        if (_graphicalItem == nullptr) {
            return false;
        }
        if (property != nullptr) {
            auto it = _bindings.constFind(property);
            if (it == _bindings.constEnd()) {
                return false;
            }
            const Binding& binding = it.value();
            if (binding.kind != BindingKind::GraphicsVariant && binding.kind != BindingKind::GraphicsEnum) {
                return false;
            }
            if (binding.graphicsItem != _graphicalItem) {
                return false;
            }
        }
        return true;
    }

    if (_activeMode != ActiveMode::KernelObject || _modelObject == nullptr) {
        return false;
    }

    if (property != nullptr) {
        auto it = _bindings.constFind(property);
        if (it == _bindings.constEnd()) {
            return false;
        }
        const Binding& binding = it.value();
        if (binding.kind != BindingKind::Kernel) {
            return false;
        }
        if (binding.control == nullptr) {
            return false;
        }
        if (binding.owner != _modelObject) {
            return false;
        }
    }
    return true;
}

void ObjectPropertyBrowser::_rebuildProperties() {
    // Adds scoped tracing for critical Property Editor crash-diagnosis paths.
    const GuiScopeTrace scopeTrace("ObjectPropertyBrowser::_rebuildProperties", this);
    // Logs rebuild context pointers and flags before mutating property browser structures.
    qInfo() << "[PropertyEditor] _rebuildProperties enter graphical=" << static_cast<void*>(_graphicalObject.data())
            << " model=" << static_cast<void*>(_modelObject)
            << " rebuilding=" << _isRebuildingProperties
            << " notifying=" << _isNotifyingModelChange
            << " pendingRebuild=" << _pendingRebuild;
    // Clear existing browser state first so stale bindings cannot survive across rebuilds.
    _clearAll();

    if (_activeMode == ActiveMode::GraphicsItem) {
        if (_graphicalItem == nullptr) {
            qInfo() << "Skipping property rebuild because graphics item is null";
            return;
        }
        _populateGraphicsProperties(_graphicalItem);
        qInfo() << "[PropertyEditor] _rebuildProperties exit";
        return;
    }

    if (_activeMode != ActiveMode::KernelObject || _modelObject == nullptr) {
        qInfo() << "Skipping property rebuild because model object is null";
        return;
    }

    _populateKernelProperties(_modelObject);
    if (_pendingListSelection != nullptr) {
        for (auto it = _bindings.cbegin(); it != _bindings.cend(); ++it) {
            if (it.value().isListItemAction && it.value().control == _pendingListSelection
                && it.value().listElementIndex == _pendingListSelectionIndex) {
                const auto browserItems = items(it.key());
                if (!browserItems.isEmpty()) {
                    QtBrowserItem* selected = browserItems.first();
                    for (QtBrowserItem* parent = selected->parent(); parent != nullptr; parent = parent->parent()) setExpanded(parent, true);
                    setCurrentItem(selected);
                }
                break;
            }
        }
        _pendingListSelection = nullptr;
        _pendingListSelectionIndex = -1;
    }
    qInfo() << "[PropertyEditor] _rebuildProperties exit";
}

QStringList ObjectPropertyBrowser::_toQStringList(const std::vector<std::string>& values) const {
    QStringList result;
    for (const std::string& value : values) {
        result << QString::fromStdString(value);
    }
    return result;
}

int ObjectPropertyBrowser::_enumIndexFor(const GenesysPropertyDescriptor& desc) const {
    for (int i = 0; i < static_cast<int>(desc.choices.size()); ++i) {
        if (desc.choices[static_cast<std::size_t>(i)] == desc.currentValue) {
            return i;
        }
    }

    try {
        return std::stoi(desc.currentValue);
    } catch (...) {
        return 0;
    }
}

QVariant ObjectPropertyBrowser::_toVariant(const GenesysPropertyDescriptor& desc) const {
    if (desc.technicalTypeName == Util::TypeOf<GenesysKernel::SourceCodeString>()) {
        return QVariant(sourceCodePreviewText(desc.currentValue));
    }

    switch (desc.kind) {
    case GenesysPropertyKind::Boolean: {
        const bool value = (desc.currentValue == "true" || desc.currentValue == "1");
        return QVariant(value);
    }
    case GenesysPropertyKind::Integer:
    case GenesysPropertyKind::UnsignedInteger:
    case GenesysPropertyKind::UnsignedShort: {
        return QVariant(QString::fromStdString(desc.currentValue).toInt());
    }
    case GenesysPropertyKind::Double: {
        return QVariant(QString::fromStdString(desc.currentValue).toDouble());
    }
    case GenesysPropertyKind::String:
    case GenesysPropertyKind::Object:
    case GenesysPropertyKind::List:
    case GenesysPropertyKind::Unknown:
    case GenesysPropertyKind::Enum:
    case GenesysPropertyKind::TimeUnit:
    default: {
        return QVariant(QString::fromStdString(desc.currentValue));
    }
    }
}

std::string ObjectPropertyBrowser::_fromVariant(const GenesysPropertyDescriptor& desc, const QVariant& value) const {
    switch (desc.kind) {
    case GenesysPropertyKind::Boolean:
        return value.toBool() ? "true" : "false";

    case GenesysPropertyKind::Integer:
    case GenesysPropertyKind::UnsignedInteger:
    case GenesysPropertyKind::UnsignedShort:
        return std::to_string(value.toInt());

    case GenesysPropertyKind::Double: {
        std::ostringstream os;
        os.precision(15);
        os << value.toDouble();
        return os.str();
    }

    case GenesysPropertyKind::String:
    case GenesysPropertyKind::Unknown:
    default:
        return value.toString().toStdString();
    }
}

bool ObjectPropertyBrowser::_hasSpecializedEditor(const GenesysPropertyDescriptor& desc) const {
    return desc.technicalTypeName == Util::TypeOf<GenesysKernel::SourceCodeString>()
        || desc.editorHint == SimulationControlEditorHint::CodeEditor
        || desc.editorHint == SimulationControlEditorHint::ParserExpression
        || (desc.kind == GenesysPropertyKind::String && !desc.readOnly);
}

QString ObjectPropertyBrowser::_specializedEditorActionText(const GenesysPropertyDescriptor& desc) const {
    if (desc.supportsListEditor) {
        return "Edit list...";
    }

    if (desc.technicalTypeName == Util::TypeOf<GenesysKernel::SourceCodeString>()) {
        return "Edit source code...";
    }
    if (desc.editorHint == SimulationControlEditorHint::CodeEditor) {
        return "Edit source code...";
    }
    if (desc.kind == GenesysPropertyKind::String
        && desc.editorHint == SimulationControlEditorHint::MultiLineText) {
        return "Edit text...";
    }
    if (desc.kind == GenesysPropertyKind::String) {
        return "Build expression...";
    }

    switch (desc.editorHint) {
    case SimulationControlEditorHint::CodeEditor:
        return "Edit source code...";
    case SimulationControlEditorHint::ParserExpression:
        return "Build expression...";
    case SimulationControlEditorHint::Default:
    case SimulationControlEditorHint::MultiLineText:
    default:
        return QString();
    }
}

QtProperty* ObjectPropertyBrowser::_createLeafProperty(const GenesysPropertyDescriptor& desc) {
    const QString name = QString::fromStdString(desc.displayName);

    if (desc.editorHint == SimulationControlEditorHint::MultiLineText) {
        QtProperty* property = _enumManager->addProperty(name);
        QStringList choices;
        choices << QString::fromStdString(desc.currentValue);
        choices << "Edit InitialValue";
        _enumNames[property] = choices;
        _enumManager->setEnumNames(property, choices);
        _enumManager->setValue(property, 0);
        property->setEnabled(_isKernelEditingEnabled(desc));
        property->setToolTip("Select the current value or choose Edit InitialValue to open the multiline editor.");
        property->setStatusTip("InitialValue");

        Binding binding;
        binding.owner = _modelObject;
        binding.control = desc.control;
        binding.descriptor = desc;
        binding.isMultilineTextAction = true;
        _bindings[property] = binding;

        return property;
    }

    if ((desc.kind == GenesysPropertyKind::Enum || desc.kind == GenesysPropertyKind::TimeUnit)
        && !desc.choices.empty()) {

        QtProperty* property = _enumManager->addProperty(name);
        _enumNames[property] = _toQStringList(desc.choices);
        _enumManager->setEnumNames(property, _enumNames[property]);
        _enumManager->setValue(property, _enumIndexFor(desc));
        property->setEnabled(_isKernelEditingEnabled(desc));

        Binding binding;
        binding.owner = _modelObject;
        binding.control = desc.control;
        binding.descriptor = desc;
        _bindings[property] = binding;

        return property;
    }

    int variantType = QVariant::String;

    switch (desc.kind) {
    case GenesysPropertyKind::Boolean:
        variantType = QVariant::Bool;
        break;
    case GenesysPropertyKind::Integer:
    case GenesysPropertyKind::UnsignedInteger:
    case GenesysPropertyKind::UnsignedShort:
        variantType = QVariant::Int;
        break;
    case GenesysPropertyKind::Double:
        variantType = QVariant::Double;
        break;
    default:
        variantType = QVariant::String;
        break;
    }

    QtVariantProperty* property = _variantManager->addProperty(variantType, name);
    property->setValue(_toVariant(desc));

    // Only dedicated code editors suppress the inline widget; expression building is optional.
    property->setEnabled(_isKernelEditingEnabled(desc));

    // Keep specialized editors discoverable while preserving the generic property browser flow.
    if (_hasSpecializedEditor(desc)) {
        const QString actionText = _specializedEditorActionText(desc);
        property->setToolTip(QString("Use double click, Enter or context menu to %1").arg(actionText.left(actionText.size() - 3).toLower()));
        property->setStatusTip(actionText);
    }

    Binding binding;
    binding.owner = _modelObject;
    binding.control = desc.control;
    binding.descriptor = desc;
    _bindings[property] = binding;

    return property;
}

QtProperty* ObjectPropertyBrowser::_createObjectListProperty(
    GenesysKernel::SimulationControl* control,
    const GenesysPropertyDescriptor& desc,
    std::set<const GenesysKernel::SimulationControl*>& recursionPath,
    int depth
    ) {
    if (control == nullptr) {
        return nullptr;
    }

    QtProperty* property = _enumManager->addProperty(QString::fromStdString(desc.displayName));
    const int itemCount = static_cast<int>(desc.choices.size());
    QString countLabel = QString("%1 %2").arg(itemCount).arg(itemCount == 1 ? "item" : "itens");
    if (!desc.currentListElementType.empty()) {
        countLabel += QString(" (%1)").arg(QString::fromStdString(desc.currentListElementType));
    } else if (!desc.creatableListElementTypes.empty()) {
        countLabel += " (tipo indefinido)";
    }

    QStringList choices;
    std::vector<ObjectListAction> actions;
    choices << countLabel;
    actions.push_back(ObjectListAction{ObjectListAction::Kind::None, ""});
    if (desc.supportsNewListElementCreation && _isKernelEditingEnabled(desc)) {
        if (!desc.creatableListElementTypes.empty()) {
            if (!desc.currentListElementType.empty()) {
                choices << QString("Criar novo %1").arg(QString::fromStdString(desc.currentListElementType));
                actions.push_back(ObjectListAction{ObjectListAction::Kind::CreateNew, desc.currentListElementType});
                if (itemCount == 0) {
                    for (const std::string& typeName : desc.creatableListElementTypes) {
                        if (typeName == desc.currentListElementType) {
                            continue;
                        }
                        choices << QString("Definir tipo como %1").arg(QString::fromStdString(typeName));
                        actions.push_back(ObjectListAction{ObjectListAction::Kind::SetCurrentType, typeName});
                    }
                }
            } else {
                for (const std::string& typeName : desc.creatableListElementTypes) {
                    choices << QString("Definir tipo como %1").arg(QString::fromStdString(typeName));
                    actions.push_back(ObjectListAction{ObjectListAction::Kind::SetCurrentType, typeName});
                }
                for (const std::string& typeName : desc.creatableListElementTypes) {
                    choices << QString("Criar novo %1").arg(QString::fromStdString(typeName));
                    actions.push_back(ObjectListAction{ObjectListAction::Kind::CreateNew, typeName});
                }
            }
        } else {
            choices << QString("Criar novo %1").arg(control->supportsPositionalListEditing() ? QString::fromStdString(control->getListElementLabel()) : _modelObjectTypeName(desc));
            actions.push_back(ObjectListAction{ObjectListAction::Kind::CreateNew, ""});
        }
    }

    _enumNames[property] = choices;
    _objectListActions[property] = actions;
    _enumManager->setEnumNames(property, choices);
    _enumManager->setValue(property, 0);
    property->setEnabled(_isKernelEditingEnabled(desc));
    property->setToolTip("Expanda para editar os elementos da lista ou selecione uma ação para definir o tipo ou criar um novo elemento.");
    property->setStatusTip("Lista de objetos");

    Binding binding;
    binding.owner = _modelObject;
    binding.control = control;
    binding.descriptor = desc;
    binding.isObjectListAction = true;
    _bindings[property] = binding;

    if (recursionPath.find(control) != recursionPath.end()) {
        QtVariantProperty* cycleNode = _variantManager->addProperty(QVariant::String, "Cycle");
        cycleNode->setEnabled(false);
        cycleNode->setValue("Recursion stopped: list already visited in this branch");
        property->addSubProperty(cycleNode);
        return property;
    }

    if (depth > 10) {
        QtVariantProperty* depthNode = _variantManager->addProperty(QVariant::String, "Depth");
        depthNode->setEnabled(false);
        depthNode->setValue("Recursion depth limit reached");
        property->addSubProperty(depthNode);
        return property;
    }

    recursionPath.insert(control);
    for (int index = 0; index < itemCount; ++index) {
        const QString elementName = QString::fromStdString(desc.choices[static_cast<std::size_t>(index)]);
        const QString label = control->supportsPositionalListEditing()
            ? QString("%1 %2").arg(QString::fromStdString(control->getListElementLabel())).arg(index)
            : (elementName.isEmpty() ? QString("Item %1").arg(index) : QString("Item %1 - %2").arg(index).arg(elementName));
        QtProperty* elementGroup = _enumManager->addProperty(label);
        QStringList itemChoices{QStringLiteral("Item")};
        std::vector<ObjectListAction> itemActions{{ObjectListAction::Kind::None, ""}};
        if (control->supportsListElementMove() && _isKernelEditingEnabled(desc)) {
            itemChoices << QStringLiteral("Mover para cima") << QStringLiteral("Mover para baixo");
            itemActions.push_back({ObjectListAction::Kind::MoveUp, ""});
            itemActions.push_back({ObjectListAction::Kind::MoveDown, ""});
        }
        if (control->supportsListElementRemoval() && _isKernelEditingEnabled(desc)) {
            itemChoices << QStringLiteral("Remover item");
            itemActions.push_back({ObjectListAction::Kind::Remove, ""});
        }
        _enumNames[elementGroup] = itemChoices;
        _objectListActions[elementGroup] = itemActions;
        _enumManager->setEnumNames(elementGroup, itemChoices);
        _enumManager->setValue(elementGroup, 0);
        elementGroup->setEnabled(_isKernelEditingEnabled(desc));
        Binding itemBinding;
        itemBinding.owner = _modelObject;
        itemBinding.control = control;
        itemBinding.descriptor = desc;
        itemBinding.isListItemAction = true;
        itemBinding.listElementIndex = index;
        _bindings[elementGroup] = itemBinding;
        property->addSubProperty(elementGroup);
        if (control->supportsPositionalListEditing()) {
            QtVariantProperty* element = _variantManager->addProperty(QVariant::String, QStringLiteral("Value"));
            element->setValue(QString::fromStdString(desc.choices[static_cast<std::size_t>(index)]));
            element->setEnabled(_isKernelEditingEnabled(desc));
            Binding elementBinding;
            elementBinding.owner = _modelObject;
            elementBinding.control = control;
            elementBinding.descriptor = desc;
            elementBinding.descriptor.supportsListEditor = false;
            elementBinding.descriptor.kind = GenesysPropertyKind::String;
            elementBinding.descriptor.currentValue = desc.choices[static_cast<std::size_t>(index)];
            elementBinding.listElementIndex = index;
            _bindings[element] = elementBinding;
            elementGroup->addSubProperty(element);
            continue;
        }

        List<GenesysKernel::SimulationControl*>* elementProperties = control->getEditableChildSimulationControls(index);
        if (elementProperties == nullptr) {
            QtVariantProperty* emptyNode = _variantManager->addProperty(QVariant::String, "Info");
            emptyNode->setEnabled(false);
            emptyNode->setValue("Object not available");
            elementGroup->addSubProperty(emptyNode);
            continue;
        }

        std::vector<GenesysKernel::SimulationControl*> children;
        for (GenesysKernel::SimulationControl* child : *elementProperties->list()) {
            children.push_back(child);
        }

        for (GenesysKernel::SimulationControl* child : children) {
            _appendDescriptorRecursively(elementGroup, child, recursionPath, depth + 1);
        }
    }
    recursionPath.erase(control);

    return property;
}

QtProperty* ObjectPropertyBrowser::_createModelObjectActionProperty(const GenesysPropertyDescriptor& desc) {
    QtProperty* property = _enumManager->addProperty(QString::fromStdString(desc.displayName));

    ModelDataDefinition* referencedDataDefinition = desc.control != nullptr
                                                        ? desc.control->getReferencedModelDataDefinition()
                                                        : nullptr;
    const bool objectExists = referencedDataDefinition != nullptr;
    const QString referencedType = objectExists
                                       ? QString::fromStdString(referencedDataDefinition->getClassname())
                                       : _modelObjectTypeName(desc);

    QStringList choices;
    std::vector<ModelObjectAction> actions;
    if (objectExists && !desc.keepsExistingObjectChoicesWhenSet) {
        const QString objectName = QString::fromStdString(referencedDataDefinition->getName());
        choices << objectName;
        choices << QString("Selecionar %1 e Editar").arg(referencedType);
        choices << QString("Remover %1").arg(referencedType);
        actions.push_back(ModelObjectAction{ModelObjectAction::Kind::None, "", ""});
        actions.push_back(ModelObjectAction{ModelObjectAction::Kind::SelectAndEdit, "", ""});
        actions.push_back(ModelObjectAction{ModelObjectAction::Kind::RemoveReference, "", ""});
    } else {
        choices << (referencedType.isEmpty() ? QStringLiteral("") : QString("Selecione %1").arg(referencedType));
        actions.push_back(ModelObjectAction{ModelObjectAction::Kind::None, "", ""});
        QSet<QString> seenLabels;
        if (objectExists && desc.keepsExistingObjectChoicesWhenSet) {
            const std::string extensionLabel = _guiExtensionManager != nullptr
                ? _guiExtensionManager->formatModelReferenceChoice(_modelObject, desc.displayName, referencedDataDefinition)
                : std::string{};
            const QString currentName = extensionLabel.empty()
                ? QString::fromStdString(referencedDataDefinition->getName())
                : QString::fromStdString(extensionLabel);
            choices[0] = currentName;
            seenLabels.insert(currentName);
            if (desc.supportsReferenceRemoval) {
                choices << QStringLiteral("Remover referência");
                actions.push_back(ModelObjectAction{ModelObjectAction::Kind::RemoveReference, "", ""});
            }
        }
        for (const std::string& choiceValue : desc.choices) {
            const QString choiceLabel = QString::fromStdString(choiceValue);
            if (choiceLabel.isEmpty() || seenLabels.contains(choiceLabel)) {
                continue;
            }
            seenLabels.insert(choiceLabel);
            choices << choiceLabel;
            actions.push_back(ModelObjectAction{ModelObjectAction::Kind::SetReference, choiceValue, ""});
        }
        if (!desc.creatableReferenceTypes.empty()) {
            for (const std::string& typeName : desc.creatableReferenceTypes) {
                choices << QString("Criar novo %1").arg(QString::fromStdString(typeName));
                actions.push_back(ModelObjectAction{ModelObjectAction::Kind::CreateNew, "", typeName});
            }
        } else if (desc.supportsObjectCreation && _isKernelEditingEnabled(desc)) {
            choices << QString("Criar novo %1").arg(_modelObjectTypeName(desc));
            actions.push_back(ModelObjectAction{ModelObjectAction::Kind::CreateNew, "", ""});
        }
    }

    _enumNames[property] = choices;
    _modelObjectActions[property] = actions;
    _enumManager->setEnumNames(property, choices);
    _enumManager->setValue(property, 0);
    property->setEnabled(_isKernelEditingEnabled(desc));
    property->setToolTip("Selecione uma opção para vincular, criar, selecionar ou remover a referência do objeto.");
    property->setStatusTip("Referência para objeto gráfico do modelo");

    Binding binding;
    binding.owner = _modelObject;
    binding.control = desc.control;
    binding.descriptor = desc;
    binding.isModelObjectAction = true;
    _bindings[property] = binding;

    return property;
}

bool ObjectPropertyBrowser::_isObjectListProperty(const GenesysPropertyDescriptor& desc) const {
    return desc.isList && desc.supportsListEditor && (desc.isClass || (desc.control != nullptr && desc.control->supportsPositionalListEditing()));
}

bool ObjectPropertyBrowser::_isKernelEditingEnabled(const GenesysPropertyDescriptor& desc) const {
    return !_activeKernelObjectReadOnly && !desc.readOnly && desc.enabled;
}

bool ObjectPropertyBrowser::_hasGraphicalRepresentation(const GenesysPropertyDescriptor& desc) const {
    if (!desc.isModelDataDefinitionReference || desc.isInlineObject || desc.currentValue.empty()) {
        return false;
    }

    if (_modelObject == nullptr) {
        return false;
    }

    ModelDataDefinition* relatedDataDefinition = nullptr;
    for (const auto& internalData : *_modelObject->getInternalData()) {
        if (internalData.second != nullptr && internalData.second->getName() == desc.currentValue) {
            relatedDataDefinition = internalData.second;
            break;
        }
    }
    if (relatedDataDefinition == nullptr) {
        for (const auto& attachedData : *_modelObject->getAttachedData()) {
            if (attachedData.second != nullptr && attachedData.second->getName() == desc.currentValue) {
                relatedDataDefinition = attachedData.second;
                break;
            }
        }
    }
    if (relatedDataDefinition == nullptr) {
        return false;
    }

    return _graphicallyRepresentedModelObjects.contains(QString::fromStdString(relatedDataDefinition->getName()));
}

bool ObjectPropertyBrowser::_isModelObjectActionProperty(
    const GenesysPropertyDescriptor& desc,
    GenesysKernel::SimulationControl* control
    ) const {
    (void)control;
    return desc.isModelDataDefinitionReference && !desc.isInlineObject && _modelObject != nullptr;
}

ObjectPropertyBrowser::ModelObjectRelation ObjectPropertyBrowser::_relationForDataDefinition(
    ModelDataDefinition* dataDefinition
    ) const {
    ModelObjectRelation relation;
    if (_modelObject == nullptr || dataDefinition == nullptr) {
        return relation;
    }

    for (const auto& internalData : *_modelObject->getInternalData()) {
        if (internalData.second == dataDefinition) {
            relation.exists = true;
            relation.internal = true;
            relation.key = internalData.first;
            relation.dataDefinition = dataDefinition;
            return relation;
        }
    }
    for (const auto& attachedData : *_modelObject->getAttachedData()) {
        if (attachedData.second == dataDefinition) {
            relation.exists = true;
            relation.internal = false;
            relation.key = attachedData.first;
            relation.dataDefinition = dataDefinition;
            return relation;
        }
    }
    return relation;
}

ModelDataDefinition* ObjectPropertyBrowser::_referencedModelDataDefinition(const Binding& binding) const {
    if (binding.control != nullptr) {
        ModelDataDefinition* referenced = binding.control->getReferencedModelDataDefinition();
        if (referenced != nullptr) {
            return referenced;
        }
    }

    const QString currentName = QString::fromStdString(binding.descriptor.currentValue);
    if (currentName.trimmed().isEmpty() || _modelObject == nullptr) {
        return nullptr;
    }

    for (const auto& internalData : *_modelObject->getInternalData()) {
        if (internalData.second != nullptr &&
            QString::fromStdString(internalData.second->getName()) == currentName) {
            return internalData.second;
        }
    }
    for (const auto& attachedData : *_modelObject->getAttachedData()) {
        if (attachedData.second != nullptr &&
            QString::fromStdString(attachedData.second->getName()) == currentName) {
            return attachedData.second;
        }
    }

    ModelGraphicsScene* scene = dynamic_cast<ModelGraphicsScene*>(_graphicalItem != nullptr ? _graphicalItem->scene() : nullptr);
    Model* model = binding.descriptor.keepsExistingObjectChoicesWhenSet && _modelObject != nullptr
                       ? _modelObject->getParentModel()
                       : nullptr;
    if (model == nullptr) model = (scene != nullptr && scene->getSimulator() != nullptr &&
                    scene->getSimulator()->getModelManager() != nullptr)
                       ? scene->getSimulator()->getModelManager()->current()
                       : nullptr;
    if (model == nullptr || model->getDataManager() == nullptr || binding.descriptor.technicalTypeName.empty()) {
        return nullptr;
    }
    return model->getDataManager()->getDataDefinition(
        binding.descriptor.technicalTypeName,
        binding.descriptor.currentValue
        );
}

QString ObjectPropertyBrowser::_modelObjectTypeName(const GenesysPropertyDescriptor& desc) const {
    if (!desc.technicalTypeName.empty()) {
        return QString::fromStdString(desc.technicalTypeName);
    }
    return QString::fromStdString(desc.displayName);
}

QString ObjectPropertyBrowser::_defaultModelObjectName(const GenesysPropertyDescriptor& desc, const std::string& concreteTypeName) const {
    const QString ownerName = _modelObject != nullptr
                                  ? QString::fromStdString(_modelObject->getName())
                                  : QStringLiteral("Object");
    const QString propertyName = QString::fromStdString(desc.displayName);
    const QString baseName = QString("%1.%2").arg(ownerName, propertyName);

    ModelGraphicsScene* scene = dynamic_cast<ModelGraphicsScene*>(_graphicalItem != nullptr ? _graphicalItem->scene() : nullptr);
    Model* model = (scene != nullptr && scene->getSimulator() != nullptr &&
                    scene->getSimulator()->getModelManager() != nullptr)
                       ? scene->getSimulator()->getModelManager()->current()
                       : nullptr;
    const std::string typeName = !concreteTypeName.empty()
                                     ? concreteTypeName
                                     : (!desc.currentReferenceType.empty() ? desc.currentReferenceType : desc.technicalTypeName);
    if (model == nullptr || model->getDataManager() == nullptr || typeName.empty()) {
        return QString("%1_1").arg(baseName);
    }

    unsigned int suffix = 1;
    std::string candidate;
    do {
        candidate = QString("%1_%2").arg(baseName).arg(suffix).toStdString();
        suffix++;
    } while (model->getDataManager()->getDataDefinition(typeName, candidate) != nullptr);

    return QString::fromStdString(candidate);
}

bool ObjectPropertyBrowser::_isRegisteredModelDataDefinition(ModelDataDefinition* dataDefinition) const {
    if (dataDefinition == nullptr || _graphicalItem == nullptr || _graphicalItem->scene() == nullptr) {
        return false;
    }
    ModelGraphicsScene* scene = dynamic_cast<ModelGraphicsScene*>(_graphicalItem->scene());
    Model* model = (scene != nullptr && scene->getSimulator() != nullptr &&
                    scene->getSimulator()->getModelManager() != nullptr)
                       ? scene->getSimulator()->getModelManager()->current()
                       : nullptr;
    if (model == nullptr || model->getDataManager() == nullptr) {
        return false;
    }
    List<ModelDataDefinition*>* dataList = model->getDataManager()->getDataDefinitionList(dataDefinition->getClassname());
    return dataList != nullptr && dataList->find(dataDefinition) != dataList->list()->end();
}

void ObjectPropertyBrowser::_materializeAffectedModelDataDefinitions(ModelDataDefinition* referencedDataDefinition) const {
    // Property-editor mutations can affect both the edited owner and a referenced object created or
    // rebound by the same commit. Materialize both sides before any GUI refresh so the persisted
    // model, the data-definition tree, and the graphical layer observe the same kernel state.
    if (referencedDataDefinition != nullptr) {
        ModelDataDefinition::CreateInternalData(referencedDataDefinition);
    }
    if (_modelObject != nullptr && _modelObject != referencedDataDefinition) {
        ModelDataDefinition::CreateInternalData(_modelObject);
    }
}

void ObjectPropertyBrowser::_synchronizeGraphicalModelDataDefinitionsNow() const {
    if (_graphicalItem == nullptr || _graphicalItem->scene() == nullptr) {
        return;
    }
    ModelGraphicsScene* scene = dynamic_cast<ModelGraphicsScene*>(_graphicalItem->scene());
    if (scene == nullptr || scene->getSimulator() == nullptr) {
        return;
    }
    GraphicalModelBuilder::synchronizeGraphicalDataDefinitionsLayer(scene->getSimulator(), scene);
}

QtVariantProperty* ObjectPropertyBrowser::_createGraphicsVariantProperty(
    const QString& name,
    int variantType,
    const QVariant& value,
    std::function<void(const QVariant&)> setter,
    bool requiresCommit,
    bool enabled
    ) {
    QtVariantProperty* property = _variantManager->addProperty(variantType, name);
    property->setValue(value);
    property->setEnabled(enabled && setter != nullptr);

    Binding binding;
    binding.kind = BindingKind::GraphicsVariant;
    binding.graphicsItem = _graphicalItem;
    binding.graphicsRequiresCommit = requiresCommit;
    binding.graphicsVariantSetter = std::move(setter);
    _bindings[property] = binding;

    return property;
}

QtProperty* ObjectPropertyBrowser::_createGraphicsEnumProperty(
    const QString& name,
    const QStringList& choices,
    int value,
    std::function<void(int)> setter,
    bool enabled
    ) {
    QtProperty* property = _enumManager->addProperty(name);
    _enumNames[property] = choices;
    _enumManager->setEnumNames(property, choices);
    _enumManager->setValue(property, value);
    property->setEnabled(enabled && setter != nullptr);

    Binding binding;
    binding.kind = BindingKind::GraphicsEnum;
    binding.graphicsItem = _graphicalItem;
    binding.graphicsEnumSetter = std::move(setter);
    _bindings[property] = binding;

    return property;
}

void ObjectPropertyBrowser::_notifyGraphicsChangeApplied(QGraphicsItem* item) {
    if (item == nullptr) {
        return;
    }

    item->update();
    if (QGraphicsScene* itemScene = item->scene()) {
        itemScene->update();
    }
}

void ObjectPropertyBrowser::_appendCommonGraphicsProperties(QtProperty* group, QGraphicsItem* item) {
    if (group == nullptr || item == nullptr) {
        return;
    }

    group->addSubProperty(_createGraphicsVariantProperty(
        "Type",
        QVariant::String,
        graphicsItemTypeName(item),
        nullptr,
        false,
        false
        ));

    group->addSubProperty(_createGraphicsVariantProperty(
        "X",
        QVariant::Double,
        item->pos().x(),
        [item, this](const QVariant& value) {
            item->setX(value.toDouble());
            _notifyGraphicsChangeApplied(item);
        },
        true
        ));
    group->addSubProperty(_createGraphicsVariantProperty(
        "Y",
        QVariant::Double,
        item->pos().y(),
        [item, this](const QVariant& value) {
            item->setY(value.toDouble());
            _notifyGraphicsChangeApplied(item);
        },
        true
        ));
    group->addSubProperty(_createGraphicsVariantProperty(
        "Rotation",
        QVariant::Double,
        item->rotation(),
        [item, this](const QVariant& value) {
            item->setRotation(value.toDouble());
            _notifyGraphicsChangeApplied(item);
        },
        true
        ));
    group->addSubProperty(_createGraphicsVariantProperty(
        "Scale",
        QVariant::Double,
        item->scale(),
        [item, this](const QVariant& value) {
            item->setScale(value.toDouble());
            _notifyGraphicsChangeApplied(item);
        },
        true
        ));
    group->addSubProperty(_createGraphicsVariantProperty(
        "Z value",
        QVariant::Double,
        item->zValue(),
        [item, this](const QVariant& value) {
            item->setZValue(value.toDouble());
            _notifyGraphicsChangeApplied(item);
        },
        true
        ));
    group->addSubProperty(_createGraphicsVariantProperty(
        "Visible",
        QVariant::Bool,
        item->isVisible(),
        [item, this](const QVariant& value) {
            item->setVisible(value.toBool());
            _notifyGraphicsChangeApplied(item);
        }
        ));
    group->addSubProperty(_createGraphicsVariantProperty(
        "Opacity",
        QVariant::Double,
        item->opacity(),
        [item, this](const QVariant& value) {
            item->setOpacity(value.toDouble());
            _notifyGraphicsChangeApplied(item);
        },
        true
        ));
}

void ObjectPropertyBrowser::_appendPenProperties(QtProperty* group, const QPen& pen, std::function<void(const QPen&)> setter) {
    if (group == nullptr || setter == nullptr) {
        return;
    }

    group->addSubProperty(_createGraphicsVariantProperty(
        "Line color",
        QMetaType::QColor,
        pen.color(),
        [pen, setter, this](const QVariant& value) {
            QPen updatedPen = pen;
            updatedPen.setColor(value.value<QColor>());
            setter(updatedPen);
            _notifyGraphicsChangeApplied(_graphicalItem);
        }
        ));
    group->addSubProperty(_createGraphicsVariantProperty(
        "Line width",
        QVariant::Double,
        pen.widthF(),
        [pen, setter, this](const QVariant& value) {
            QPen updatedPen = pen;
            updatedPen.setWidthF(value.toDouble());
            setter(updatedPen);
            _notifyGraphicsChangeApplied(_graphicalItem);
        },
        true
        ));
    group->addSubProperty(_createGraphicsEnumProperty(
        "Line style",
        penStyleNames(),
        indexFromPenStyle(pen.style()),
        [pen, setter, this](int value) {
            QPen updatedPen = pen;
            updatedPen.setStyle(penStyleFromIndex(value));
            setter(updatedPen);
            _notifyGraphicsChangeApplied(_graphicalItem);
        }
        ));
}

void ObjectPropertyBrowser::_appendBrushProperties(QtProperty* group, const QBrush& brush, std::function<void(const QBrush&)> setter) {
    if (group == nullptr || setter == nullptr) {
        return;
    }

    group->addSubProperty(_createGraphicsVariantProperty(
        "Fill color",
        QMetaType::QColor,
        brush.color(),
        [brush, setter, this](const QVariant& value) {
            QBrush updatedBrush = brush;
            updatedBrush.setColor(value.value<QColor>());
            if (updatedBrush.style() == Qt::NoBrush) {
                updatedBrush.setStyle(Qt::SolidPattern);
            }
            setter(updatedBrush);
            _notifyGraphicsChangeApplied(_graphicalItem);
        }
        ));
    group->addSubProperty(_createGraphicsVariantProperty(
        "Filled",
        QVariant::Bool,
        brush.style() != Qt::NoBrush,
        [brush, setter, this](const QVariant& value) {
            QBrush updatedBrush = brush;
            updatedBrush.setStyle(value.toBool() ? Qt::SolidPattern : Qt::NoBrush);
            setter(updatedBrush);
            _notifyGraphicsChangeApplied(_graphicalItem);
        }
        ));
}

void ObjectPropertyBrowser::_appendDescriptorRecursively(
    QtProperty* parent,
    GenesysKernel::SimulationControl* control,
    std::set<const GenesysKernel::SimulationControl*>& recursionPath,
    int depth
    ) {
    if (parent == nullptr || control == nullptr) {
        return;
    }

    GenesysPropertyDescriptor desc = GenesysPropertyIntrospection::describe(control);

    if (_isObjectListProperty(desc)) {
        QtProperty* listProperty = _createObjectListProperty(control, desc, recursionPath, depth);
        if (listProperty != nullptr) {
            parent->addSubProperty(listProperty);
        }
        return;
    }

    if (_isModelObjectActionProperty(desc, control) || _hasGraphicalRepresentation(desc)) {
        QtProperty* reference = _createModelObjectActionProperty(desc);
        if (reference != nullptr) {
            parent->addSubProperty(reference);
        }
        if (_isModelObjectActionProperty(desc, control) && control->supportsReferenceChildEditing()) {
            List<GenesysKernel::SimulationControl*>* children = control->getEditableChildSimulationControls();
            if (children != nullptr && !children->empty()) {
                QtProperty* details = _groupManager->addProperty(QString::fromStdString(desc.displayName + " Details"));
                parent->addSubProperty(details);
                for (GenesysKernel::SimulationControl* child : *children->list()) {
                    _appendDescriptorRecursively(details, child, recursionPath, depth + 1);
                }
            }
        }
        return;
    }

    // This block uses explicit inline-expansion support metadata to decide recursion.
    if (!desc.supportsInlineExpansion) {
        QtProperty* leaf = _createLeafProperty(desc);
        if (leaf != nullptr) {
            parent->addSubProperty(leaf);
        }
        return;
    }

    QtProperty* group = _groupManager->addProperty(QString::fromStdString(desc.displayName));
    parent->addSubProperty(group);

    Binding groupBinding;
    groupBinding.owner = _modelObject;
    groupBinding.control = control;
    groupBinding.descriptor = desc;
    _bindings[group] = groupBinding;

    if (recursionPath.find(control) != recursionPath.end()) {
        QtVariantProperty* cycleNode = _variantManager->addProperty(QVariant::String, "Cycle");
        cycleNode->setEnabled(false);
        cycleNode->setValue("Recursion stopped: object already visited in this branch");
        group->addSubProperty(cycleNode);
        return;
    }

    if (depth > 10) {
        QtVariantProperty* depthNode = _variantManager->addProperty(QVariant::String, "Depth");
        depthNode->setEnabled(false);
        depthNode->setValue("Recursion depth limit reached");
        group->addSubProperty(depthNode);
        return;
    }

    // This block renders object selection when the contract declares selection among existing objects.
    if (desc.supportsExistingObjectSelection && !desc.choices.empty()) {
        QtProperty* refProperty = _enumManager->addProperty("Reference");
        _enumNames[refProperty] = _toQStringList(desc.choices);
        _enumManager->setEnumNames(refProperty, _enumNames[refProperty]);
        _enumManager->setValue(refProperty, _enumIndexFor(desc));
        refProperty->setEnabled(_isKernelEditingEnabled(desc));

        Binding refBinding = groupBinding;
        refBinding.isObjectSelector = true;
        _bindings[refProperty] = refBinding;
        group->addSubProperty(refProperty);
    }

    List<GenesysKernel::SimulationControl*>* childrenList = control->getEditableChildSimulationControls();
    if (childrenList == nullptr) {
        QtVariantProperty* emptyNode = _variantManager->addProperty(QVariant::String, "Info");
        emptyNode->setEnabled(false);
        if (desc.supportsObjectCreation && _isKernelEditingEnabled(desc)) {
            emptyNode->setValue("Object not available yet. Select or create an object reference to continue.");
        } else {
            emptyNode->setValue(!_isKernelEditingEnabled(desc) ? "Read-only object" : "Object not available");
        }
        group->addSubProperty(emptyNode);
        return;
    }

    std::vector<GenesysKernel::SimulationControl*> children;
    for (GenesysKernel::SimulationControl* child : *childrenList->list()) {
        children.push_back(child);
    }

    recursionPath.insert(control);
    for (GenesysKernel::SimulationControl* child : children) {
        _appendDescriptorRecursively(group, child, recursionPath, depth + 1);
    }
    recursionPath.erase(control);
}

void ObjectPropertyBrowser::_populateKernelProperties(ModelDataDefinition* mdd) {
    if (mdd == nullptr) {
        return;
    }

    const std::vector<GenesysPropertyDescriptor> properties =
        GenesysPropertyIntrospection::describe(mdd->getSimulationControls());

    std::map<std::string, QtProperty*> groups;

    for (const GenesysPropertyDescriptor& desc : properties) {
        std::string groupName = desc.ownerClassName.empty() ? "General" : desc.ownerClassName;

        auto found = groups.find(groupName);
        QtProperty* group = nullptr;

        if (found == groups.end()) {
            group = _groupManager->addProperty(QString::fromStdString(groupName));
            groups[groupName] = group;
            addProperty(group);
        } else {
            group = found->second;
        }

        std::set<const GenesysKernel::SimulationControl*> recursionPath;
        _appendDescriptorRecursively(group, desc.control, recursionPath);
    }
}

void ObjectPropertyBrowser::_populateGraphicsProperties(QGraphicsItem* item) {
    if (item == nullptr) {
        return;
    }

    ModelGraphicsScene* networkScene = _modelScene.data();
    ModelDataDefinition* networkOwner = networkScene != nullptr ? networkScene->networkEditorOwner() : nullptr;
    const auto networkProperties = GuiExtensionPluginCatalog::networkElementProperties(networkOwner, item);
    if (!networkProperties.empty()) {
        QtProperty* elementGroup = _groupManager->addProperty("Network Element");
        addProperty(elementGroup);
        for (const auto& descriptor : networkProperties) {
            const QString propertyName = QString::fromStdString(descriptor.name);
            auto setter = [this, networkScene, networkOwner, item, propertyName, kind = descriptor.kind](const QVariant& value) {
                if (networkScene == nullptr || networkScene->networkEditorOwner() != networkOwner
                    || networkScene->getUndoStack() == nullptr) return;
                QString serialized;
                switch (kind) {
                case GuiNetworkEditorContribution::ElementProperty::Kind::Boolean:
                    serialized = value.toBool() ? QStringLiteral("true") : QStringLiteral("false");
                    break;
                case GuiNetworkEditorContribution::ElementProperty::Kind::Integer:
                    serialized = QString::number(value.toLongLong());
                    break;
                case GuiNetworkEditorContribution::ElementProperty::Kind::Double:
                    serialized = QString::number(value.toDouble(), 'g', 17);
                    break;
                default:
                    serialized = value.toString();
                    break;
                }
                QUndoCommand* command = GuiExtensionPluginCatalog::createNetworkElementPropertyCommand(
                    networkOwner, item, propertyName.toStdString(), serialized.toStdString());
                if (command != nullptr) {
                    // indexChanged synchronously regenerates graphical overlays.
                    // Pushing here can destroy the selected relation (and its active editor)
                    // in the middle of the spin-box/line-edit commit callback.
                    const QPointer<ModelGraphicsScene> guardedScene(networkScene);
                    auto ownedCommand = std::make_shared<std::unique_ptr<QUndoCommand>>(command);
                    QTimer::singleShot(0, networkScene, [guardedScene, networkOwner, ownedCommand]() {
                        if (guardedScene != nullptr
                            && guardedScene->networkEditorOwner() == networkOwner
                            && guardedScene->getUndoStack() != nullptr)
                            guardedScene->getUndoStack()->push(ownedCommand->release());
                    });
                }
            };
            switch (descriptor.kind) {
            case GuiNetworkEditorContribution::ElementProperty::Kind::Boolean:
                elementGroup->addSubProperty(_createGraphicsVariantProperty(
                    propertyName, QVariant::Bool, descriptor.value == "true" || descriptor.value == "1",
                    std::move(setter), false, descriptor.editable));
                break;
            case GuiNetworkEditorContribution::ElementProperty::Kind::Integer:
                elementGroup->addSubProperty(_createGraphicsVariantProperty(
                    propertyName, QVariant::Int, QString::fromStdString(descriptor.value).toInt(),
                    std::move(setter), false, descriptor.editable));
                break;
            case GuiNetworkEditorContribution::ElementProperty::Kind::Double: {
                auto* numeric = _createGraphicsVariantProperty(
                    propertyName, QVariant::Double, QString::fromStdString(descriptor.value).toDouble(),
                    std::move(setter), false, descriptor.editable);
                if (propertyName == QStringLiteral("Probability")) {
                    numeric->setAttribute("minimum", 0.0);
                    numeric->setAttribute("maximum", 1.0);
                    numeric->setAttribute("decimals", 12);
                    numeric->setAttribute("singleStep", 0.05);
                }
                elementGroup->addSubProperty(numeric);
                break;
            }
            case GuiNetworkEditorContribution::ElementProperty::Kind::String:
            case GuiNetworkEditorContribution::ElementProperty::Kind::Enumeration:
                elementGroup->addSubProperty(_createGraphicsVariantProperty(
                    propertyName, QVariant::String, QString::fromStdString(descriptor.value),
                    std::move(setter), true, descriptor.editable));
                break;
            }
        }
    }

    QtProperty* graphicsGroup = _groupManager->addProperty("Graphics");
    addProperty(graphicsGroup);
    _appendCommonGraphicsProperties(graphicsGroup, item);

    if (QGraphicsLineItem* lineItem = dynamic_cast<QGraphicsLineItem*>(item)) {
        QtProperty* lineGroup = _groupManager->addProperty("Line");
        addProperty(lineGroup);
        const QLineF line = lineItem->line();
        lineGroup->addSubProperty(_createGraphicsVariantProperty(
            "X1", QVariant::Double, line.x1(),
            [lineItem, this](const QVariant& value) {
                QLineF line = lineItem->line();
                line.setP1(QPointF(value.toDouble(), line.y1()));
                lineItem->setLine(line);
                _notifyGraphicsChangeApplied(lineItem);
            }, true));
        lineGroup->addSubProperty(_createGraphicsVariantProperty(
            "Y1", QVariant::Double, line.y1(),
            [lineItem, this](const QVariant& value) {
                QLineF line = lineItem->line();
                line.setP1(QPointF(line.x1(), value.toDouble()));
                lineItem->setLine(line);
                _notifyGraphicsChangeApplied(lineItem);
            }, true));
        lineGroup->addSubProperty(_createGraphicsVariantProperty(
            "X2", QVariant::Double, line.x2(),
            [lineItem, this](const QVariant& value) {
                QLineF line = lineItem->line();
                line.setP2(QPointF(value.toDouble(), line.y2()));
                lineItem->setLine(line);
                _notifyGraphicsChangeApplied(lineItem);
            }, true));
        lineGroup->addSubProperty(_createGraphicsVariantProperty(
            "Y2", QVariant::Double, line.y2(),
            [lineItem, this](const QVariant& value) {
                QLineF line = lineItem->line();
                line.setP2(QPointF(line.x2(), value.toDouble()));
                lineItem->setLine(line);
                _notifyGraphicsChangeApplied(lineItem);
            }, true));
        _appendPenProperties(lineGroup, lineItem->pen(), [lineItem](const QPen& pen) {
            lineItem->setPen(pen);
        });
        return;
    }

    if (QGraphicsRectItem* rectItem = dynamic_cast<QGraphicsRectItem*>(item)) {
        QtProperty* rectGroup = _groupManager->addProperty("Rectangle");
        addProperty(rectGroup);
        const QRectF rect = rectItem->rect();
        rectGroup->addSubProperty(_createGraphicsVariantProperty(
            "Local X", QVariant::Double, rect.x(),
            [rectItem, this](const QVariant& value) {
                QRectF rect = rectItem->rect();
                rect.moveLeft(value.toDouble());
                rectItem->setRect(rect);
                _notifyGraphicsChangeApplied(rectItem);
            }, true));
        rectGroup->addSubProperty(_createGraphicsVariantProperty(
            "Local Y", QVariant::Double, rect.y(),
            [rectItem, this](const QVariant& value) {
                QRectF rect = rectItem->rect();
                rect.moveTop(value.toDouble());
                rectItem->setRect(rect);
                _notifyGraphicsChangeApplied(rectItem);
            }, true));
        rectGroup->addSubProperty(_createGraphicsVariantProperty(
            "Width", QVariant::Double, rect.width(),
            [rectItem, this](const QVariant& value) {
                QRectF rect = rectItem->rect();
                rect.setWidth(value.toDouble());
                rectItem->setRect(rect);
                _notifyGraphicsChangeApplied(rectItem);
            }, true));
        rectGroup->addSubProperty(_createGraphicsVariantProperty(
            "Height", QVariant::Double, rect.height(),
            [rectItem, this](const QVariant& value) {
                QRectF rect = rectItem->rect();
                rect.setHeight(value.toDouble());
                rectItem->setRect(rect);
                _notifyGraphicsChangeApplied(rectItem);
            }, true));
        _appendPenProperties(rectGroup, rectItem->pen(), [rectItem](const QPen& pen) {
            rectItem->setPen(pen);
        });
        _appendBrushProperties(rectGroup, rectItem->brush(), [rectItem](const QBrush& brush) {
            rectItem->setBrush(brush);
        });

        if (AnimationCounter* counter = dynamic_cast<AnimationCounter*>(rectItem)) {
            QtProperty* animationGroup = _groupManager->addProperty("Animation counter");
            addProperty(animationGroup);
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Value",
                QVariant::Double,
                counter->getValue(),
                [counter, this](const QVariant& value) {
                    counter->setValue(value.toDouble());
                    _notifyGraphicsChangeApplied(counter);
                },
                true
                ));
        } else if (AnimationVariable* variable = dynamic_cast<AnimationVariable*>(rectItem)) {
            QtProperty* animationGroup = _groupManager->addProperty("Animation variable and attribute");
            addProperty(animationGroup);
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Target",
                QVariant::String,
                variable->getTargetName(),
                [variable, this](const QVariant& value) {
                    variable->setTargetName(value.toString().toStdString());
                    _notifyGraphicsChangeApplied(variable);
                },
                true
                ));
            const unsigned int dimensionCount = variable->getDimensionCount();
            if (dimensionCount > 2u) {
                for (unsigned int dimensionIndex = 2u; dimensionIndex < dimensionCount; ++dimensionIndex) {
                    animationGroup->addSubProperty(_createGraphicsVariantProperty(
                        QString("Dimension %1").arg(dimensionIndex + 1),
                        QVariant::Int,
                        static_cast<int>(variable->getSliceIndex(dimensionIndex - 2u)),
                        [variable, dimensionIndex, this](const QVariant& value) {
                            variable->setSliceIndex(dimensionIndex - 2u, static_cast<unsigned int>(std::max(0, value.toInt())));
                            _notifyGraphicsChangeApplied(variable);
                        },
                        true
                        ));
                }
            }
        } else if (AnimationTimer* timer = dynamic_cast<AnimationTimer*>(rectItem)) {
            QtProperty* animationGroup = _groupManager->addProperty("Animation timer");
            addProperty(animationGroup);
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Time",
                QVariant::Double,
                timer->getTime(),
                [timer, this](const QVariant& value) {
                    timer->setTime(value.toDouble());
                    _notifyGraphicsChangeApplied(timer);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Initial hours",
                QVariant::Int,
                static_cast<int>(timer->getInitialHours()),
                [timer, this](const QVariant& value) {
                    timer->setInitialHours(static_cast<unsigned int>(value.toInt()));
                    _notifyGraphicsChangeApplied(timer);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Initial minutes",
                QVariant::Int,
                static_cast<int>(timer->getInitialMinutes()),
                [timer, this](const QVariant& value) {
                    timer->setInitialMinutes(static_cast<unsigned int>(value.toInt()));
                    _notifyGraphicsChangeApplied(timer);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Initial seconds",
                QVariant::Int,
                static_cast<int>(timer->getInitialSeconds()),
                [timer, this](const QVariant& value) {
                    timer->setInitialSeconds(static_cast<unsigned int>(value.toInt()));
                    _notifyGraphicsChangeApplied(timer);
                },
                true
                ));
        } else if (AnimationPlot* plot = dynamic_cast<AnimationPlot*>(rectItem)) {
            QtProperty* animationGroup = _groupManager->addProperty("Animation plot");
            addProperty(animationGroup);
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Title",
                QVariant::String,
                plot->getTitle(),
                [plot, this](const QVariant& value) {
                    plot->setTitle(value.toString());
                    _notifyGraphicsChangeApplied(plot);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Datasets",
                QVariant::String,
                plot->getDatasetsText(),
                [plot, this](const QVariant& value) {
                    plot->setDatasetsText(value.toString());
                    _notifyGraphicsChangeApplied(plot);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Chart type",
                QVariant::String,
                plot->getPlotType() == AnimationPlot::PlotType::Bar ? "Bar" : "Line",
                [plot, this](const QVariant& value) {
                    const QString text = value.toString().trimmed();
                    plot->setPlotType(text.compare("Bar", Qt::CaseInsensitive) == 0
                                          ? AnimationPlot::PlotType::Bar
                                          : AnimationPlot::PlotType::Line);
                    _notifyGraphicsChangeApplied(plot);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Y axis title",
                QVariant::String,
                plot->getYAxisTitle(),
                [plot, this](const QVariant& value) {
                    plot->setYAxisTitle(value.toString());
                    _notifyGraphicsChangeApplied(plot);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "X axis title",
                QVariant::String,
                plot->getXAxisTitle(),
                [plot, this](const QVariant& value) {
                    plot->setXAxisTitle(value.toString());
                    _notifyGraphicsChangeApplied(plot);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Show grid lines",
                QVariant::Bool,
                plot->getShowGridLines(),
                [plot, this](const QVariant& value) {
                    plot->setShowGridLines(value.toBool());
                    _notifyGraphicsChangeApplied(plot);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Show ticks",
                QVariant::Bool,
                plot->getShowTicks(),
                [plot, this](const QVariant& value) {
                    plot->setShowTicks(value.toBool());
                    _notifyGraphicsChangeApplied(plot);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "X axis min",
                QVariant::Double,
                plot->getXAxisMin(),
                [plot, this](const QVariant& value) {
                    plot->setXAxisMin(value.toDouble());
                    _notifyGraphicsChangeApplied(plot);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "X axis max",
                QVariant::Double,
                plot->getXAxisMax(),
                [plot, this](const QVariant& value) {
                    plot->setXAxisMax(value.toDouble());
                    _notifyGraphicsChangeApplied(plot);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Y axis min",
                QVariant::Double,
                plot->getYAxisMin(),
                [plot, this](const QVariant& value) {
                    plot->setYAxisMin(value.toDouble());
                    _notifyGraphicsChangeApplied(plot);
                },
                true
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Y axis max",
                QVariant::Double,
                plot->getYAxisMax(),
                [plot, this](const QVariant& value) {
                    plot->setYAxisMax(value.toDouble());
                    _notifyGraphicsChangeApplied(plot);
                },
                true
                ));
        } else if (AnimationPlaceholder* placeholder = dynamic_cast<AnimationPlaceholder*>(rectItem)) {
            QtProperty* animationGroup = _groupManager->addProperty("Animation " + placeholder->getAnimationType().toLower());
            addProperty(animationGroup);
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Type",
                QVariant::String,
                placeholder->getAnimationType(),
                [placeholder, this](const QVariant& value) {
                    Q_UNUSED(value);
                    _notifyGraphicsChangeApplied(placeholder);
                },
                false
                ));
            animationGroup->addSubProperty(_createGraphicsVariantProperty(
                "Target",
                QVariant::String,
                placeholder->getTargetName(),
                [placeholder, this](const QVariant& value) {
                    placeholder->setTargetName(value.toString());
                    _notifyGraphicsChangeApplied(placeholder);
                },
                true
                ));
        }
        return;
    }

    if (QGraphicsEllipseItem* ellipseItem = dynamic_cast<QGraphicsEllipseItem*>(item)) {
        QtProperty* ellipseGroup = _groupManager->addProperty("Ellipse");
        addProperty(ellipseGroup);
        const QRectF rect = ellipseItem->rect();
        ellipseGroup->addSubProperty(_createGraphicsVariantProperty(
            "Local X", QVariant::Double, rect.x(),
            [ellipseItem, this](const QVariant& value) {
                QRectF rect = ellipseItem->rect();
                rect.moveLeft(value.toDouble());
                ellipseItem->setRect(rect);
                _notifyGraphicsChangeApplied(ellipseItem);
            }, true));
        ellipseGroup->addSubProperty(_createGraphicsVariantProperty(
            "Local Y", QVariant::Double, rect.y(),
            [ellipseItem, this](const QVariant& value) {
                QRectF rect = ellipseItem->rect();
                rect.moveTop(value.toDouble());
                ellipseItem->setRect(rect);
                _notifyGraphicsChangeApplied(ellipseItem);
            }, true));
        ellipseGroup->addSubProperty(_createGraphicsVariantProperty(
            "Width", QVariant::Double, rect.width(),
            [ellipseItem, this](const QVariant& value) {
                QRectF rect = ellipseItem->rect();
                rect.setWidth(value.toDouble());
                ellipseItem->setRect(rect);
                _notifyGraphicsChangeApplied(ellipseItem);
            }, true));
        ellipseGroup->addSubProperty(_createGraphicsVariantProperty(
            "Height", QVariant::Double, rect.height(),
            [ellipseItem, this](const QVariant& value) {
                QRectF rect = ellipseItem->rect();
                rect.setHeight(value.toDouble());
                ellipseItem->setRect(rect);
                _notifyGraphicsChangeApplied(ellipseItem);
            }, true));
        _appendPenProperties(ellipseGroup, ellipseItem->pen(), [ellipseItem](const QPen& pen) {
            ellipseItem->setPen(pen);
        });
        _appendBrushProperties(ellipseGroup, ellipseItem->brush(), [ellipseItem](const QBrush& brush) {
            ellipseItem->setBrush(brush);
        });
        return;
    }

    if (QGraphicsPolygonItem* polygonItem = dynamic_cast<QGraphicsPolygonItem*>(item)) {
        QtProperty* polygonGroup = _groupManager->addProperty("Polygon");
        addProperty(polygonGroup);
        polygonGroup->addSubProperty(_createGraphicsVariantProperty(
            "Points",
            QVariant::String,
            polygonToString(polygonItem->polygon()),
            [polygonItem, this](const QVariant& value) {
                bool ok = false;
                const QPolygonF polygon = polygonFromString(value.toString(), &ok);
                if (!ok) {
                    return;
                }
                polygonItem->setPolygon(polygon);
                _notifyGraphicsChangeApplied(polygonItem);
            },
            true
            ));
        _appendPenProperties(polygonGroup, polygonItem->pen(), [polygonItem](const QPen& pen) {
            polygonItem->setPen(pen);
        });
        _appendBrushProperties(polygonGroup, polygonItem->brush(), [polygonItem](const QBrush& brush) {
            polygonItem->setBrush(brush);
        });
        return;
    }

    if (QGraphicsTextItem* textItem = dynamic_cast<QGraphicsTextItem*>(item)) {
        QtProperty* textGroup = _groupManager->addProperty("Text");
        addProperty(textGroup);
        textGroup->addSubProperty(_createGraphicsVariantProperty(
            "Content",
            QVariant::String,
            textItem->toPlainText(),
            [textItem, this](const QVariant& value) {
                textItem->setPlainText(value.toString());
                _notifyGraphicsChangeApplied(textItem);
            },
            true
            ));
        textGroup->addSubProperty(_createGraphicsVariantProperty(
            "Text color",
            QMetaType::QColor,
            textItem->defaultTextColor(),
            [textItem, this](const QVariant& value) {
                textItem->setDefaultTextColor(value.value<QColor>());
                _notifyGraphicsChangeApplied(textItem);
            }
            ));
        textGroup->addSubProperty(_createGraphicsVariantProperty(
            "Font",
            QMetaType::QFont,
            textItem->font(),
            [textItem, this](const QVariant& value) {
                textItem->setFont(value.value<QFont>());
                _notifyGraphicsChangeApplied(textItem);
            }
            ));
        textGroup->addSubProperty(_createGraphicsVariantProperty(
            "Text width",
            QVariant::Double,
            textItem->textWidth(),
            [textItem, this](const QVariant& value) {
                textItem->setTextWidth(value.toDouble());
                _notifyGraphicsChangeApplied(textItem);
            },
            true
            ));
    }
}

bool ObjectPropertyBrowser::_openExpressionBuilder(QtProperty* property, const Binding& binding) {
    if (binding.control == nullptr || binding.owner == nullptr ||
        !_isKernelEditingEnabled(binding.descriptor) || !_hasValidActiveBindingContext(property)) {
        return false;
    }

    // The modal editor owns a private text buffer. Cancel never calls the
    // control setter. Validation is syntax-only, not an expression evaluation.
    ExpressionBuilder dialog(this);
    dialog.setWindowTitle(tr("Expression Builder - %1")
                          .arg(QString::fromStdString(binding.descriptor.displayName)));
    dialog.setExpressionContext(binding.owner->getParentModel(),
                                QString::fromStdString(binding.control->getValue()));
    if (dialog.exec() != QDialog::Accepted || !_hasValidActiveBindingContext(property)) {
        return false;
    }

    const QString proposedExpression = dialog.expressionText();
    if (proposedExpression.toStdString() == binding.control->getValue()) {
        return true;
    }

    // The existing kernel-property path performs validation, mutation,
    // network undo routing and change notification exactly once.
    return _applyVariantChange(property, proposedExpression, true, true);
}

bool ObjectPropertyBrowser::_openSpecializedEditor(QtProperty* property) {
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "[PropertyEditor] openSpecializedEditor aborted due to invalid binding context";
        return false;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }

    const Binding binding = it.value();
    if (!_isKernelEditingEnabled(binding.descriptor)) {
        return false;
    }
    if (binding.isObjectListAction) {
        return false;
    }

    GenesysKernel::SimulationControl* control = binding.control;
    if (control == nullptr) {
        return false;
    }

    if (binding.descriptor.supportsListEditor) {
        return false;
    }

    if (binding.descriptor.technicalTypeName == Util::TypeOf<GenesysKernel::SourceCodeString>()
        || binding.descriptor.editorHint == SimulationControlEditorHint::CodeEditor) {
        return _openTextDialogEditor(binding, false);
    }

    if (binding.descriptor.editorHint == SimulationControlEditorHint::MultiLineText) {
        return _openMultilineTextDialogEditor(binding);
    }

    if (binding.descriptor.editorHint == SimulationControlEditorHint::ParserExpression
        || binding.descriptor.kind == GenesysPropertyKind::String) {
        return _openExpressionBuilder(property, binding);
    }

    return false;
}

void ObjectPropertyBrowser::_applyPositionalListChange() {
        ModelGraphicsScene* editedScene = _modelScene.data();
        if (_graphicalObject != nullptr) {
            if (auto* graphical = dynamic_cast<GraphicalModelDataDefinition*>(_graphicalObject.data())) {
                if (graphical->scene() != nullptr) editedScene = dynamic_cast<ModelGraphicsScene*>(graphical->scene());
            }
        }
        if (_guiExtensionManager != nullptr) {
            _guiExtensionManager->reconcilePropertyListChange(_modelObject, editedScene);
        }
        this->_notifyModelChangeApplied();
}

bool ObjectPropertyBrowser::_openTextDialogEditor(const Binding& binding, bool compactEditor) {
    if (binding.control == nullptr) {
        return false;
    }

    QDialog dialog(this);
    dialog.setModal(true);
    dialog.setWindowTitle(QString("Edit %1").arg(QString::fromStdString(binding.descriptor.displayName)));
    dialog.resize(compactEditor ? QSize(720, 260) : QSize(900, 640));

    auto* layout = new QVBoxLayout(&dialog);
    auto* editor = new CodeEditor(&dialog);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    QPushButton* applyButton = buttons->addButton("Apply", QDialogButtonBox::ApplyRole);

    configureSourceCodeEditor(editor, compactEditor);
    editor->setPlainText(QString::fromStdString(binding.descriptor.currentValue));
    layout->addWidget(editor);
    layout->addWidget(buttons);

    std::string appliedValue = binding.descriptor.currentValue;
    auto applyChange = [this, &dialog, editor, control = binding.control, &appliedValue]() -> bool {
        const std::string newValue = editor->toPlainText().toStdString();
        if (newValue == appliedValue) {
            return true;
        }

        std::string errorMessage;
        // Run the control-side validator first so source editors can reject syntax errors before commit.
        if (!control->validateProposedValue(newValue, errorMessage)) {
            QMessageBox::warning(
                &dialog,
                "Invalid property value",
                QString::fromStdString(errorMessage.empty() ? "The proposed value is invalid." : errorMessage)
                );
            return false;
        }

        if (!GenesysPropertyIntrospection::setValue(control, newValue, false, &errorMessage)) {
            QMessageBox::warning(
                &dialog,
                "Unable to update property",
                QString::fromStdString(errorMessage.empty() ? "Unknown property update error" : errorMessage)
                );
            return false;
        }

        appliedValue = newValue;
        _notifyModelChangeApplied();
        return true;
    };

    connect(applyButton, &QPushButton::clicked, &dialog, [applyChange]() {
        applyChange();
    });
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&dialog, applyChange]() {
        if (applyChange()) {
            dialog.accept();
        }
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    return dialog.exec() == QDialog::Accepted;
}

bool ObjectPropertyBrowser::_openMultilineTextDialogEditor(const Binding& binding) {
    if (binding.control == nullptr) {
        return false;
    }

    QDialog dialog(this);
    dialog.setModal(true);
    dialog.setWindowTitle(QString("Edit %1").arg(QString::fromStdString(binding.descriptor.displayName)));
    dialog.resize(QSize(620, 260));

    auto* layout = new QVBoxLayout(&dialog);
    auto* editor = new QPlainTextEdit(&dialog);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    QPushButton* applyButton = buttons->addButton("Apply", QDialogButtonBox::ApplyRole);

    configureMultilineTextEditor(editor);
    editor->setPlainText(QString::fromStdString(binding.descriptor.currentValue));
    layout->addWidget(editor);
    layout->addWidget(buttons);

    std::string appliedValue = binding.descriptor.currentValue;
    auto applyChange = [this, &dialog, editor, control = binding.control, &appliedValue]() -> bool {
        const std::string newValue = editor->toPlainText().toStdString();
        if (newValue == appliedValue) {
            return true;
        }

        std::string errorMessage;
        if (!GenesysPropertyIntrospection::setValue(control, newValue, false, &errorMessage)) {
            QMessageBox::warning(
                &dialog,
                "Unable to update property",
                QString::fromStdString(errorMessage.empty() ? "Unknown property update error" : errorMessage)
                );
            return false;
        }

        appliedValue = newValue;
        _notifyModelChangeApplied();
        return true;
    };

    connect(applyButton, &QPushButton::clicked, &dialog, [applyChange]() {
        applyChange();
    });
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&dialog, applyChange]() {
        if (applyChange()) {
            dialog.accept();
        }
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    return dialog.exec() == QDialog::Accepted;
}

bool ObjectPropertyBrowser::_openSpecializedEditorForCurrentItem() {
    QtBrowserItem* item = currentItem();
    if (item == nullptr || item->property() == nullptr) {
        return false;
    }
    if (!_hasValidActiveBindingContext(item->property())) {
        qWarning() << "[PropertyEditor] openSpecializedEditorForCurrentItem aborted due to invalid binding context";
        return false;
    }

    auto it = _bindings.find(item->property());
    if (it == _bindings.end()) {
        return false;
    }

    const Binding binding = it.value();
    if (!_isKernelEditingEnabled(binding.descriptor)) {
        return false;
    }
    if (binding.descriptor.technicalTypeName == Util::TypeOf<GenesysKernel::SourceCodeString>()
        || binding.descriptor.editorHint == SimulationControlEditorHint::CodeEditor) {
        return _openTextDialogEditor(binding, true);
    }

    return _openSpecializedEditor(item->property());
}

bool ObjectPropertyBrowser::_createObjectForProperty(QtProperty* property) {
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "[PropertyEditor] createObjectForProperty aborted due to invalid binding context";
        return false;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }

    const Binding binding = it.value();
    if (!_isKernelEditingEnabled(binding.descriptor)) {
        return false;
    }
    if (binding.control == nullptr) {
        return false;
    }
    if (!binding.descriptor.supportsObjectCreation || binding.control->hasObjectInstance()) {
        return false;
    }

    bool created = false;
    try {
        created = binding.control->createObjectInstance();
    } catch (...) {
        created = false;
    }

    if (!created) {
        return false;
    }

    _notifyModelChangeApplied();
    return true;
}

bool ObjectPropertyBrowser::_createNewListElementForProperty(QtProperty* property, const std::string& typeName) {
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "[PropertyEditor] createNewListElementForProperty aborted due to invalid binding context";
        return false;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }

    const Binding binding = it.value();
    if (!_isKernelEditingEnabled(binding.descriptor)) {
        return false;
    }
    if (binding.control == nullptr || !binding.descriptor.supportsNewListElementCreation) {
        return false;
    }

    bool created = false;
    try {
        // Polymorphic lists, such as Set::ElementSet, keep type creation rules in the kernel.
        // The editor only forwards the chosen type so the model can validate and instantiate it.
        created = typeName.empty()
                      ? binding.control->createNewListElement()
                      : binding.control->createNewListElementOfType(typeName);
    } catch (const std::exception& e) {
        qWarning() << "[PropertyEditor] failed to create list element:" << e.what();
        created = false;
    } catch (...) {
        qWarning() << "[PropertyEditor] failed to create list element: unknown error";
        created = false;
    }

    if (!created) {
        _scheduleDeferredRebuild();
        return false;
    }

    // List mutations can affect the owner's semantic graph. Rebuild it before the graphical layer
    // asks which GMDDs should be visible.
    _materializeAffectedModelDataDefinitions();
    _synchronizeGraphicalModelDataDefinitionsNow();
    if (binding.control->supportsPositionalListEditing()) {
        _applyPositionalListChange();
    } else {
        _notifyModelChangeApplied();
    }
    return true;
}

bool ObjectPropertyBrowser::_setCurrentListElementTypeForProperty(QtProperty* property, const std::string& typeName) {
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "[PropertyEditor] setCurrentListElementTypeForProperty aborted due to invalid binding context";
        return false;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }

    const Binding binding = it.value();
    if (!_isKernelEditingEnabled(binding.descriptor) || binding.control == nullptr || typeName.empty()) {
        return false;
    }

    bool updated = false;
    try {
        updated = binding.control->setCurrentListElementType(typeName);
    } catch (const std::exception& e) {
        qWarning() << "[PropertyEditor] failed to set list element type:" << e.what();
        updated = false;
    } catch (...) {
        qWarning() << "[PropertyEditor] failed to set list element type: unknown error";
        updated = false;
    }

    if (!updated) {
        _scheduleDeferredRebuild();
        return false;
    }

    _notifyModelChangeApplied();
    return true;
}

bool ObjectPropertyBrowser::_createModelObjectForProperty(QtProperty* property, const std::string& typeName) {
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "[PropertyEditor] createModelObjectForProperty aborted due to invalid binding context";
        return false;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }

    const Binding binding = it.value();
    if (!_isKernelEditingEnabled(binding.descriptor)) {
        return false;
    }
    if (binding.control == nullptr || !binding.descriptor.supportsObjectCreation) {
        return false;
    }

    ModelGraphicsScene* scene = dynamic_cast<ModelGraphicsScene*>(_graphicalItem != nullptr ? _graphicalItem->scene() : nullptr);
    Model* model = binding.descriptor.keepsExistingObjectChoicesWhenSet && _modelObject != nullptr
                       ? _modelObject->getParentModel()
                       : nullptr;
    if (model == nullptr) model = (scene != nullptr && scene->getSimulator() != nullptr &&
                    scene->getSimulator()->getModelManager() != nullptr)
                       ? scene->getSimulator()->getModelManager()->current()
                       : nullptr;
    if (model == nullptr || model->getDataManager() == nullptr || _modelObject == nullptr) {
        return false;
    }

    ModelDataDefinition* previousReference = _guiExtensionManager != nullptr
        ? _guiExtensionManager->currentModelReference(_modelObject) : nullptr;
    ModelDataDefinition* referencedDataDefinition = nullptr;
    bool created = false;
    try {
        const std::string defaultName = _defaultModelObjectName(binding.descriptor, typeName).toStdString();
        created = typeName.empty()
                      ? binding.control->createObjectInstance(defaultName)
                      : binding.control->createObjectInstanceOfType(typeName, defaultName);
    } catch (...) {
        created = false;
    }
    referencedDataDefinition = _referencedModelDataDefinition(binding);

    if (!created || referencedDataDefinition == nullptr) {
        return false;
    }

    if (!_isRegisteredModelDataDefinition(referencedDataDefinition)) {
        model->getDataManager()->insert(referencedDataDefinition);
    }

    if (_guiExtensionManager != nullptr) {
        _guiExtensionManager->notifyModelReferenceChanged(_modelObject, previousReference,
            _guiExtensionManager->currentModelReference(_modelObject), scene != nullptr ? scene : _modelScene.data(), this);
    }

    _materializeAffectedModelDataDefinitions(referencedDataDefinition);
    if (auto* graphical = dynamic_cast<GraphicalModelComponent*>(_graphicalObject.data());
        graphical != nullptr && graphical->getComponent() == _modelObject) {
        graphical->synchronizeDynamicPorts();
    }
    _synchronizeGraphicalModelDataDefinitionsNow();
    _notifyModelChangeApplied();
    return true;
}

bool ObjectPropertyBrowser::_setModelObjectReferenceForProperty(QtProperty* property, const QString& objectName) {
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "[PropertyEditor] setModelObjectReferenceForProperty aborted due to invalid binding context";
        return false;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }

    const Binding binding = it.value();
    if (!_isKernelEditingEnabled(binding.descriptor)) {
        return false;
    }
    if (binding.control == nullptr || objectName.isEmpty() || _modelObject == nullptr) {
        return false;
    }

    ModelDataDefinition* previousReference = _guiExtensionManager != nullptr
        ? _guiExtensionManager->currentModelReference(_modelObject) : nullptr;
    ModelDataDefinition* selectedReference = _guiExtensionManager != nullptr
        ? _guiExtensionManager->resolveModelReferenceChoice(_modelObject, objectName.toStdString()) : nullptr;
    if (_guiExtensionManager != nullptr
        && !_guiExtensionManager->confirmModelReferenceChange(_modelObject, previousReference, selectedReference, this)) {
        _scheduleDeferredRebuild();
        return false;
    }

    std::string errorMessage;
    const bool ok = GenesysPropertyIntrospection::setValue(
        binding.control,
        objectName.toStdString(),
        false,
        &errorMessage
        );

    if (!ok) {
        qWarning() << "[PropertyEditor] failed to set model object reference:"
                   << QString::fromStdString(errorMessage);
        QMessageBox::warning(this,
                             tr("Reference was not changed"),
                             QString::fromStdString(errorMessage));
        _scheduleDeferredRebuild();
        return false;
    }

    ModelGraphicsScene* scene = dynamic_cast<ModelGraphicsScene*>(
        _graphicalItem != nullptr ? _graphicalItem->scene() : nullptr);
    if (_guiExtensionManager != nullptr) {
        _guiExtensionManager->notifyModelReferenceChanged(_modelObject, previousReference,
            _guiExtensionManager->currentModelReference(_modelObject), scene != nullptr ? scene : _modelScene.data(), this);
    }

    if (auto* graphical = dynamic_cast<GraphicalModelComponent*>(_graphicalObject.data());
        graphical != nullptr && graphical->getComponent() == _modelObject) {
        graphical->synchronizeDynamicPorts();
    }
    _materializeAffectedModelDataDefinitions(_referencedModelDataDefinition(binding));
    _synchronizeGraphicalModelDataDefinitionsNow();
    _notifyModelChangeApplied();
    return true;
}

bool ObjectPropertyBrowser::_selectModelObjectForProperty(QtProperty* property) {
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "[PropertyEditor] selectModelObjectForProperty aborted due to invalid binding context";
        return false;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }

    const Binding binding = it.value();
    if (!_isKernelEditingEnabled(binding.descriptor)) {
        return false;
    }
    ModelDataDefinition* referencedDataDefinition = _referencedModelDataDefinition(binding);
    if (referencedDataDefinition == nullptr || _graphicalItem == nullptr || _graphicalItem->scene() == nullptr) {
        return false;
    }

    ModelGraphicsScene* scene = dynamic_cast<ModelGraphicsScene*>(_graphicalItem->scene());
    if (scene == nullptr) {
        return false;
    }
    _synchronizeGraphicalModelDataDefinitionsNow();

    GraphicalModelDataDefinition* graphicalDataDefinition =
        scene->findGraphicalModelDataDefinition(referencedDataDefinition);
    if (graphicalDataDefinition != nullptr) {
        scene->clearSelection();
        graphicalDataDefinition->setSelected(true);
        graphicalDataDefinition->setFocus();
    }
    setActiveObject(nullptr,
                    referencedDataDefinition,
                    _graphicallyRepresentedModelObjects,
                    _editableModelObjects,
                    _propertyEditor,
                    _propertyList,
                    _propertyEditorUI,
                    _propertyBox);
    return true;
}

bool ObjectPropertyBrowser::_removeModelObjectReferenceForProperty(QtProperty* property) {
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "[PropertyEditor] removeModelObjectReferenceForProperty aborted due to invalid binding context";
        return false;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }

    const Binding binding = it.value();
    if (!_isKernelEditingEnabled(binding.descriptor)) {
        return false;
    }
    if (binding.control == nullptr || _modelObject == nullptr) {
        return false;
    }

    ModelDataDefinition* referencedDataDefinition = _referencedModelDataDefinition(binding);
    if (referencedDataDefinition == nullptr) {
        return false;
    }
    Model* model = _modelObject != nullptr ? _modelObject->getParentModel() : nullptr;
    ModelDataDefinition* previousReference = _guiExtensionManager != nullptr
        ? _guiExtensionManager->currentModelReference(_modelObject) : nullptr;

    std::string errorMessage;
    const bool ok = GenesysPropertyIntrospection::setValue(
        binding.control,
        referencedDataDefinition->getName(),
        true,
        &errorMessage
        );

    if (!ok) {
        qWarning() << "[PropertyEditor] failed to remove model object reference:"
                   << QString::fromStdString(errorMessage);
        _scheduleDeferredRebuild();
        return false;
    }

    ModelGraphicsScene* scene = dynamic_cast<ModelGraphicsScene*>(
        _graphicalItem != nullptr ? _graphicalItem->scene() : nullptr);
    if (_guiExtensionManager != nullptr) {
        _guiExtensionManager->notifyModelReferenceChanged(_modelObject, previousReference,
            _guiExtensionManager->currentModelReference(_modelObject), scene != nullptr ? scene : _modelScene.data(), this);
    }

    // Existing-choice references are non-owning.  Clearing one must not run
    // the materialization/check path that prunes now-unreferenced definitions.
    if (!binding.descriptor.keepsExistingObjectChoicesWhenSet) {
        _materializeAffectedModelDataDefinitions();
        if (model != nullptr) {
            model->check();
        }
    }
    if (auto* graphical = dynamic_cast<GraphicalModelComponent*>(_graphicalObject.data());
        graphical != nullptr && graphical->getComponent() == _modelObject) {
        graphical->synchronizeDynamicPorts();
    }
    if (!binding.descriptor.keepsExistingObjectChoicesWhenSet) {
        _synchronizeGraphicalModelDataDefinitionsNow();
    }
    _notifyModelChangeApplied();
    return true;
}

bool ObjectPropertyBrowser::_deleteModelObjectForProperty(QtProperty* property) {
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "[PropertyEditor] deleteModelObjectForProperty aborted due to invalid binding context";
        return false;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }

    const Binding binding = it.value();
    if (!_isKernelEditingEnabled(binding.descriptor)) {
        return false;
    }
    ModelDataDefinition* referencedDataDefinition = _referencedModelDataDefinition(binding);
    if (referencedDataDefinition == nullptr || _graphicalItem == nullptr || _graphicalItem->scene() == nullptr) {
        return false;
    }

    ModelGraphicsScene* scene = dynamic_cast<ModelGraphicsScene*>(_graphicalItem->scene());
    if (scene == nullptr || scene->getUndoStack() == nullptr) {
        return false;
    }
    _synchronizeGraphicalModelDataDefinitionsNow();

    GraphicalModelDataDefinition* graphicalDataDefinition =
        scene->findGraphicalModelDataDefinition(referencedDataDefinition);
    if (graphicalDataDefinition == nullptr) {
        return false;
    }

    QList<QGraphicsItem*> items;
    items.append(graphicalDataDefinition);
    QUndoCommand* deleteUndoCommand = new DeleteUndoCommand(items, scene);
    scene->getUndoStack()->push(deleteUndoCommand);
    _notifyModelChangeApplied();
    return true;
}

bool ObjectPropertyBrowser::_applyObjectListSelection(QtProperty* property, int value) {
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "[PropertyEditor] object list selection ignored due to invalid binding context";
        return false;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }
    if (!_isKernelEditingEnabled(it.value().descriptor)) {
        return false;
    }

    const QStringList choices = _enumNames.value(property);
    if (value < 0 || value >= choices.size()) {
        return false;
    }

    if (value == 0) {
        return true;
    }

    const std::vector<ObjectListAction> actions = _objectListActions.value(property);
    if (value < static_cast<int>(actions.size())) {
        const ObjectListAction& action = actions[static_cast<std::size_t>(value)];
        switch (action.kind) {
            case ObjectListAction::Kind::CreateNew:
                return _createNewListElementForProperty(property, action.typeName);
            case ObjectListAction::Kind::SetCurrentType:
                return _setCurrentListElementTypeForProperty(property, action.typeName);
            case ObjectListAction::Kind::MoveUp:
                return _moveListItem(property, it.value().listElementIndex - 1);
            case ObjectListAction::Kind::MoveDown:
                return _moveListItem(property, it.value().listElementIndex + 1);
            case ObjectListAction::Kind::Remove:
                return _removeListItem(property);
            case ObjectListAction::Kind::None:
                return true;
        }
    }

    if (value == 1) {
        return _createNewListElementForProperty(property);
    }

    return false;
}

bool ObjectPropertyBrowser::_moveListItem(QtProperty* property, int destination) {
    if (isCommitPipelineBusy()) return false;
    auto it = _bindings.find(property);
    if (it == _bindings.end() || !_hasValidActiveBindingContext(property)) return false;
    const Binding binding = it.value();
    const int from = binding.listElementIndex;
    if (!binding.isListItemAction || binding.control == nullptr || !binding.control->supportsListElementMove()
        || !_isKernelEditingEnabled(binding.descriptor) || from < 0 || destination < 0
        || destination >= static_cast<int>(binding.descriptor.choices.size()) || destination == from) return false;

    QPointer<ObjectPropertyBrowser> browser(this);
    QPointer<QObject> graphicalObject = _graphicalObject;
    QPointer<GraphicalModelComponent> graphical = dynamic_cast<GraphicalModelComponent*>(_graphicalObject.data());
    ModelGraphicsScene* rawScene = _graphicalItem == nullptr ? _modelScene.data() : dynamic_cast<ModelGraphicsScene*>(_graphicalItem->scene());
    QPointer<ModelGraphicsScene> scene(rawScene);
    GenesysKernel::SimulationControl* control = binding.control;
    ModelDataDefinition* owner = binding.owner;
    auto apply = [browser, graphicalObject, graphical, scene, control, owner](int source, int target) {
        control->moveListElement(source, target);
        const bool specializedMove = browser != nullptr && browser->_guiExtensionManager != nullptr
            && browser->_guiExtensionManager->reconcilePropertyListMove(owner, scene.data(), source, target);
        if (!specializedMove && owner != nullptr && !control->handlesListMoveReconciliation()) {
            ModelDataDefinition::CreateInternalData(owner);
        }
        QGraphicsItem* graphicalItem = dynamic_cast<QGraphicsItem*>(graphicalObject.data());
        if (scene != nullptr) {
            scene->update();
            scene->notifyGraphicalModelChange(GraphicalModelEvent::EventType::EDIT,
                graphical != nullptr ? GraphicalModelEvent::EventObjectType::COMPONENT
                                     : GraphicalModelEvent::EventObjectType::DATADEFINITION, graphicalItem);
        }
        if (browser != nullptr && browser->_modelObject == owner) {
            browser->_pendingListSelection = control;
            browser->_pendingListSelectionIndex = target;
            browser->_synchronizeGraphicalModelDataDefinitionsNow();
            browser->_notifyModelChangeApplied();
        }
    };
    if (scene != nullptr && scene->getUndoStack() != nullptr) {
        scene->getUndoStack()->push(new ListMoveUndoCommand(from, destination, std::move(apply)));
    } else {
        apply(from, destination);
    }
    return true;
}

bool ObjectPropertyBrowser::_removeListItem(QtProperty* property) {
    if (isCommitPipelineBusy() || !_hasValidActiveBindingContext(property)) return false;
    auto it = _bindings.find(property);
    if (it == _bindings.end()) return false;
    const Binding binding = it.value();
    const int index = binding.listElementIndex;
    if (!binding.isListItemAction || binding.control == nullptr
        || !binding.control->supportsListElementRemoval()
        || !_isKernelEditingEnabled(binding.descriptor)
        || index < 0 || index >= static_cast<int>(binding.descriptor.choices.size())) {
        return false;
    }

    GenesysKernel::SimulationControl* control = binding.control;
    ModelDataDefinition* owner = binding.owner;
    ModelGraphicsScene* scene = _graphicalItem != nullptr && _graphicalItem->scene() != nullptr
        ? dynamic_cast<ModelGraphicsScene*>(_graphicalItem->scene()) : _modelScene.data();
    QGraphicsItem* graphicalItem = dynamic_cast<QGraphicsItem*>(_graphicalObject.data());

    try {
        // The control removes only the selected pointer from its owner's list. The referenced
        // ModelDataDefinition remains registered and owned by the model's DataManager.
        control->removeListValueAt(index);
    } catch (const std::exception& e) {
        qWarning() << "[PropertyEditor] failed to remove list element:" << e.what();
        _scheduleDeferredRebuild();
        return false;
    } catch (...) {
        qWarning() << "[PropertyEditor] failed to remove list element: unknown error";
        _scheduleDeferredRebuild();
        return false;
    }

    if (owner != nullptr) {
        ModelDataDefinition::CreateInternalData(owner);
        std::string validationMessage;
        ModelDataDefinition::Check(owner, validationMessage);
    }
    if (_guiExtensionManager != nullptr) {
        _guiExtensionManager->reconcilePropertyListChange(owner, scene);
    }
    if (scene != nullptr) {
        scene->update();
        scene->notifyGraphicalModelChange(
            GraphicalModelEvent::EventType::EDIT,
            dynamic_cast<GraphicalModelComponent*>(_graphicalObject.data()) != nullptr
                ? GraphicalModelEvent::EventObjectType::COMPONENT
                : GraphicalModelEvent::EventObjectType::DATADEFINITION,
            graphicalItem);
    }
    _synchronizeGraphicalModelDataDefinitionsNow();
    _notifyModelChangeApplied();
    return true;
}

bool ObjectPropertyBrowser::_applyModelObjectReferenceSelection(QtProperty* property, int value) {
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "[PropertyEditor] model object reference selection ignored due to invalid binding context";
        return false;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }
    if (!_isKernelEditingEnabled(it.value().descriptor)) {
        return false;
    }

    const std::vector<ModelObjectAction> actions = _modelObjectActions.value(property);
    if (value < 0 || value >= static_cast<int>(actions.size())) {
        return false;
    }

    const ModelObjectAction& action = actions[static_cast<std::size_t>(value)];
    switch (action.kind) {
        case ModelObjectAction::Kind::None:
            return true;
        case ModelObjectAction::Kind::SetReference:
            return _setModelObjectReferenceForProperty(property, QString::fromStdString(action.objectValue));
        case ModelObjectAction::Kind::CreateNew:
            return _createModelObjectForProperty(property, action.typeName);
        case ModelObjectAction::Kind::SelectAndEdit:
            return _selectModelObjectForProperty(property);
        case ModelObjectAction::Kind::RemoveReference:
            return _removeModelObjectReferenceForProperty(property);
    }
    return false;
}


bool ObjectPropertyBrowser::_requiresCommitConfirmation(const Binding& binding) const {
    if (binding.kind == BindingKind::GraphicsVariant) {
        return binding.graphicsRequiresCommit;
    }
    if (binding.kind == BindingKind::GraphicsEnum) {
        return false;
    }

    if (binding.descriptor.supportsInlineExpansion || requiresDedicatedEditor(binding.descriptor)) {
        return false;
    }

    if (binding.descriptor.kind == GenesysPropertyKind::Enum
        || binding.descriptor.kind == GenesysPropertyKind::TimeUnit
        || binding.descriptor.kind == GenesysPropertyKind::Boolean) {
        return false;
    }

    return binding.descriptor.kind == GenesysPropertyKind::String
        || binding.descriptor.kind == GenesysPropertyKind::Integer
        || binding.descriptor.kind == GenesysPropertyKind::UnsignedInteger
        || binding.descriptor.kind == GenesysPropertyKind::UnsignedShort
        || binding.descriptor.kind == GenesysPropertyKind::Double
        || binding.descriptor.kind == GenesysPropertyKind::Unknown;
}

bool ObjectPropertyBrowser::_applyVariantChange(QtProperty* property, const QVariant& value, bool committed,
                                               bool specializedEditorCommit) {
    qInfo() << "[PropertyEditor] _applyVariantChange property="
            << (property != nullptr ? property->propertyName() : QString("<null>"))
            << " committed=" << committed;
    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        qInfo() << "[PropertyEditor] variant apply ignored due to missing binding";
        return false;
    }

    Binding& binding = it.value();
    if (binding.control == nullptr) {
        qWarning() << "[PropertyEditor] variant apply ignored due to null binding control";
        return false;
    }
    if (!_isKernelEditingEnabled(binding.descriptor)) {
        qInfo() << "[PropertyEditor] variant apply ignored because kernel object is read-only";
        return false;
    }

    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "Ignoring variant apply because active binding context became invalid";
        return false;
    }

    if (binding.descriptor.supportsInlineExpansion
        || (requiresDedicatedEditor(binding.descriptor) && !specializedEditorCommit)
        || binding.descriptor.kind == GenesysPropertyKind::Enum
        || binding.descriptor.kind == GenesysPropertyKind::TimeUnit) {
        return false;
    }

    if (_requiresCommitConfirmation(binding) && !committed) {
        qInfo() << "[PropertyEditor] transient value change captured for" << property->propertyName();
        return false;
    }

    const std::string newValue = _fromVariant(binding.descriptor, value);
    if (newValue == binding.descriptor.currentValue) {
        qInfo() << "[PropertyEditor] variant apply ignored because value did not change";
        return false;
    }

    if (binding.listElementIndex >= 0) {
        binding.control->replaceListValueAt(binding.listElementIndex, newValue);
        binding.descriptor.currentValue = newValue;
        _applyPositionalListChange();
        return true;
    }

    ModelGraphicsScene* networkScene = _modelScene.data();
    if (networkScene != nullptr && networkScene->networkEditorOwner() != nullptr
        && networkScene->getUndoStack() != nullptr) {
        if (QUndoCommand* command = GuiExtensionPluginCatalog::createNetworkDataDefinitionPropertyCommand(
                networkScene->networkEditorOwner(), binding.owner,
                binding.descriptor.displayName, newValue)) {
            // A Network property undo command can synchronously rebuild the
            // Property Editor and invalidate its active Qt editor during this callback.
            // Commit after the current event; cancel if the owner context changes.
            const QPointer<ModelGraphicsScene> guardedScene(networkScene);
            const QPointer<ObjectPropertyBrowser> guardedBrowser(this);
            ModelDataDefinition* const networkOwner = networkScene->networkEditorOwner();
            auto commandOwner = std::make_shared<std::unique_ptr<QUndoCommand>>(command);
            QTimer::singleShot(0, networkScene,
                [guardedScene, guardedBrowser, networkOwner, commandOwner]() {
                    if (guardedScene == nullptr || guardedBrowser == nullptr
                        || guardedScene->networkEditorOwner() != networkOwner
                        || guardedScene->getUndoStack() == nullptr) return;
                    guardedScene->getUndoStack()->push(commandOwner->release());
                    if (guardedBrowser != nullptr)
                        guardedBrowser->_notifyModelChangeApplied();
                });
            binding.descriptor.currentValue = newValue;
            return true;
        }
    }

    std::string errorMessage;
    const bool ok = GenesysPropertyIntrospection::setValue(
        binding.control,
        newValue,
        false,
        &errorMessage
        );

    if (!ok) {
        _scheduleDeferredRebuild();
        qWarning() << "[PropertyEditor] variant apply failed to apply value. Scheduled deferred rebuild";
        return false;
    }

    ModelGraphicsScene* propertyScene = _graphicalItem != nullptr
        ? dynamic_cast<ModelGraphicsScene*>(_graphicalItem->scene()) : nullptr;
    if (propertyScene == nullptr) propertyScene = _modelScene.data();
    if (_guiExtensionManager != nullptr) {
        _guiExtensionManager->notifyModelPropertyChanged(binding.owner, binding.descriptor.displayName,
            binding.descriptor.currentValue, newValue, propertyScene, this);
    }

    binding.descriptor.currentValue = newValue;
    qInfo() << "[PropertyEditor] applied committed variant change for" << property->propertyName();
    _notifyModelChangeApplied();
    return true;
}

bool ObjectPropertyBrowser::_applyGraphicsVariantChange(QtProperty* property, const QVariant& value, bool committed) {
    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }

    Binding& binding = it.value();
    if (binding.kind != BindingKind::GraphicsVariant || binding.graphicsVariantSetter == nullptr) {
        return false;
    }

    if (!_hasValidActiveBindingContext(property)) {
        return false;
    }

    if (binding.graphicsRequiresCommit && !committed) {
        return false;
    }

    binding.graphicsVariantSetter(value);
    return true;
}

bool ObjectPropertyBrowser::_applyGraphicsEnumChange(QtProperty* property, int value) {
    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return false;
    }

    Binding& binding = it.value();
    if (binding.kind != BindingKind::GraphicsEnum || binding.graphicsEnumSetter == nullptr) {
        return false;
    }

    if (!_hasValidActiveBindingContext(property)) {
        return false;
    }

    binding.graphicsEnumSetter(value);
    return true;
}

void ObjectPropertyBrowser::onVariantEditorCommitted(QtProperty* property, const QVariant& committedValue) {
    if (property == nullptr) {
        return;
    }

    if (_isRebuildingProperties) {
        qInfo() << "[PropertyEditor] editor commit ignored because rebuild is active";
        return;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        return;
    }

    const Binding& binding = it.value();
    if (!_requiresCommitConfirmation(binding)) {
        return;
    }

    const QVariant pendingValue = committedValue.isValid() ? committedValue : _variantManager->value(property);
    qInfo() << "[PropertyEditor] editor commit received for" << property->propertyName();
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "[PropertyEditor] editor commit ignored because active binding context became invalid";
        return;
    }

    auto bindingIt = _bindings.find(property);
    if (bindingIt != _bindings.end() && bindingIt.value().kind == BindingKind::GraphicsVariant) {
        _applyGraphicsVariantChange(property, pendingValue, true);
        return;
    }
    _applyVariantChange(property, pendingValue, true);
}

void ObjectPropertyBrowser::valueChanged(QtProperty *property, const QVariant &value) {
    // Adds scoped tracing for critical Property Editor crash-diagnosis paths.
    const GuiScopeTrace scopeTrace("ObjectPropertyBrowser::valueChanged", this);
    // Logs value-change state for commit pipeline and active-object diagnostics.
    qInfo() << "[PropertyEditor] valueChanged enter graphical=" << static_cast<void*>(_graphicalObject.data())
            << " model=" << static_cast<void*>(_modelObject)
            << " rebuilding=" << _isRebuildingProperties
            << " notifying=" << _isNotifyingModelChange
            << " pendingRebuild=" << _pendingRebuild;
    // Drop edits while a guarded rebuild is in progress to avoid reentrant mutation.
    if (_isRebuildingProperties) {
        qInfo() << "[PropertyEditor] valueChanged ignored because rebuild is active";
        return;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        qInfo() << "[PropertyEditor] valueChanged ignored due to missing binding";
        return;
    }

    const Binding& binding = it.value();
    const bool requiresCommit = _requiresCommitConfirmation(binding);

    if (binding.kind == BindingKind::GraphicsVariant) {
        if (requiresCommit) {
            qInfo() << "[PropertyEditor] graphics valueChanged treated as transient for" << property->propertyName();
            return;
        }
        _applyGraphicsVariantChange(property, value, true);
        qInfo() << "[PropertyEditor] valueChanged exit";
        return;
    }

    if (requiresCommit) {
        qInfo() << "[PropertyEditor] valueChanged treated as transient for" << property->propertyName();
        return;
    }

    _applyVariantChange(property, value, true);
    qInfo() << "[PropertyEditor] valueChanged exit";
}

void ObjectPropertyBrowser::enumValueChanged(QtProperty *property, int value) {
    // Adds scoped tracing for critical Property Editor crash-diagnosis paths.
    const GuiScopeTrace scopeTrace("ObjectPropertyBrowser::enumValueChanged", this);
    // Logs enum-change state for commit pipeline and active-object diagnostics.
    qInfo() << "[PropertyEditor] enumValueChanged enter graphical=" << static_cast<void*>(_graphicalObject.data())
            << " model=" << static_cast<void*>(_modelObject)
            << " rebuilding=" << _isRebuildingProperties
            << " notifying=" << _isNotifyingModelChange
            << " pendingRebuild=" << _pendingRebuild;
    // Drop enum edits while a guarded rebuild is in progress to avoid reentrant mutation.
    if (_isRebuildingProperties) {
        qInfo() << "[PropertyEditor] enumValueChanged ignored because rebuild is active";
        return;
    }

    auto it = _bindings.find(property);
    if (it == _bindings.end()) {
        qInfo() << "[PropertyEditor] enumValueChanged ignored due to missing binding";
        return;
    }

    const Binding binding = it.value();
    if (binding.kind == BindingKind::GraphicsEnum) {
        _applyGraphicsEnumChange(property, value);
        qInfo() << "[PropertyEditor] enumValueChanged exit";
        return;
    }

    if (binding.isModelObjectAction) {
        _applyModelObjectReferenceSelection(property, value);
        qInfo() << "[PropertyEditor] enumValueChanged exit";
        return;
    }

    if (binding.isObjectListAction || binding.isListItemAction) {
        _applyObjectListSelection(property, value);
        qInfo() << "[PropertyEditor] enumValueChanged exit";
        return;
    }

    if (binding.isMultilineTextAction) {
        if (_isHandlingMultilineTextAction) {
            qInfo() << "[PropertyEditor] enumValueChanged ignored because multiline text action is resetting";
            return;
        }

        if (value == 0) {
            qInfo() << "[PropertyEditor] enumValueChanged left multiline text property on the current value";
            return;
        }
        if (value != 1) {
            return;
        }

        _isHandlingMultilineTextAction = true;
        _enumManager->setValue(property, 0);
        _isHandlingMultilineTextAction = false;

        if (!_openMultilineTextDialogEditor(binding)) {
            _scheduleDeferredRebuild();
        }
        qInfo() << "[PropertyEditor] enumValueChanged exit";
        return;
    }

    if (binding.control == nullptr) {
        qWarning() << "[PropertyEditor] enumValueChanged ignored due to null binding control";
        return;
    }
    if (!_isKernelEditingEnabled(binding.descriptor)) {
        qInfo() << "[PropertyEditor] enumValueChanged ignored because kernel object is read-only";
        return;
    }
    if (!_hasValidActiveBindingContext(property)) {
        qWarning() << "Ignoring enumValueChanged because active binding context became invalid";
        return;
    }

    if (value < 0 || value >= static_cast<int>(binding.descriptor.choices.size())) {
        return;
    }

    std::string newValue;
    if (binding.isObjectSelector || binding.descriptor.isModelDataDefinitionReference) {
        newValue = binding.descriptor.choices[static_cast<std::size_t>(value)];
    } else if (binding.descriptor.kind == GenesysPropertyKind::Enum
               || binding.descriptor.kind == GenesysPropertyKind::TimeUnit) {
        newValue = std::to_string(value);
    } else {
        return;
    }

    ModelGraphicsScene* networkScene = _modelScene.data();
    if (networkScene != nullptr && networkScene->networkEditorOwner() != nullptr
        && networkScene->getUndoStack() != nullptr) {
        if (QUndoCommand* command = GuiExtensionPluginCatalog::createNetworkDataDefinitionPropertyCommand(
                networkScene->networkEditorOwner(), binding.owner,
                binding.descriptor.displayName, newValue)) {
            // A Network property undo command can synchronously rebuild the
            // Property Editor and invalidate its active Qt editor during this callback.
            // Commit after the current event; cancel if the owner context changes.
            const QPointer<ModelGraphicsScene> guardedScene(networkScene);
            const QPointer<ObjectPropertyBrowser> guardedBrowser(this);
            ModelDataDefinition* const networkOwner = networkScene->networkEditorOwner();
            auto commandOwner = std::make_shared<std::unique_ptr<QUndoCommand>>(command);
            QTimer::singleShot(0, networkScene,
                [guardedScene, guardedBrowser, networkOwner, commandOwner]() {
                    if (guardedScene == nullptr || guardedBrowser == nullptr
                        || guardedScene->networkEditorOwner() != networkOwner
                        || guardedScene->getUndoStack() == nullptr) return;
                    guardedScene->getUndoStack()->push(commandOwner->release());
                    if (guardedBrowser != nullptr)
                        guardedBrowser->_notifyModelChangeApplied();
                });
            return;
        }
    }

    std::string errorMessage;
    const bool ok = GenesysPropertyIntrospection::setValue(
        binding.control,
        newValue,
        false,
        &errorMessage
        );

    if (!ok) {
        // Rebuild safely after failed enum update to restore editor consistency.
        _scheduleDeferredRebuild();
        qWarning() << "[PropertyEditor] enumValueChanged failed to apply value. Scheduled deferred rebuild";
        return;
    }

    _notifyModelChangeApplied();
    qInfo() << "[PropertyEditor] enumValueChanged exit";
}

void ObjectPropertyBrowser::_notifyModelChangeApplied() {
    // Adds scoped tracing for critical Property Editor crash-diagnosis paths.
    const GuiScopeTrace scopeTrace("ObjectPropertyBrowser::_notifyModelChangeApplied", this);
    // Logs model-change notification state to diagnose nested refresh cycles.
    qInfo() << "[PropertyEditor] _notifyModelChangeApplied enter graphical=" << static_cast<void*>(_graphicalObject.data())
            << " model=" << static_cast<void*>(_modelObject)
            << " rebuilding=" << _isRebuildingProperties
            << " notifying=" << _isNotifyingModelChange
            << " pendingRebuild=" << _pendingRebuild;
    // Suppress nested notification loops when model callbacks trigger additional edits.
    if (_isNotifyingModelChange) {
        _pendingRebuild = true;
        qInfo() << "[PropertyEditor] _notifyModelChangeApplied detected nested notification";
        return;
    }

    _isNotifyingModelChange = true;
    _scheduleDeferredRebuild();
    _scheduleDeferredModelChangedCallback();
    _isNotifyingModelChange = false;

    qInfo() << "[PropertyEditor] _notifyModelChangeApplied exit";
}

void ObjectPropertyBrowser::objectUpdated() {
    // Route external updates through the guarded rebuild path to avoid recursive crashes.
    _scheduleDeferredRebuild();
}

void ObjectPropertyBrowser::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (_openSpecializedEditorForCurrentItem()) {
            event->accept();
            return;
        }
    }

    QtTreePropertyBrowser::keyPressEvent(event);
}

void ObjectPropertyBrowser::contextMenuEvent(QContextMenuEvent* event) {
    QtBrowserItem* item = currentItem();
    if (item == nullptr || item->property() == nullptr) {
        QtTreePropertyBrowser::contextMenuEvent(event);
        return;
    }

    auto it = _bindings.find(item->property());
    if (it == _bindings.end()) {
        QtTreePropertyBrowser::contextMenuEvent(event);
        return;
    }

    const Binding binding = it.value();
    if (binding.control == nullptr) {
        QtTreePropertyBrowser::contextMenuEvent(event);
        return;
    }

    if (binding.isListItemAction
        && (binding.control->supportsListElementMove() || binding.control->supportsListElementRemoval())
        && _isKernelEditingEnabled(binding.descriptor)) {
        QMenu menu(this);
        QAction* up = binding.control->supportsListElementMove() ? menu.addAction(QStringLiteral("Mover para cima")) : nullptr;
        QAction* down = binding.control->supportsListElementMove() ? menu.addAction(QStringLiteral("Mover para baixo")) : nullptr;
        QAction* remove = binding.control->supportsListElementRemoval() ? menu.addAction(QStringLiteral("Remover item")) : nullptr;
        if (up != nullptr) up->setEnabled(binding.listElementIndex > 0);
        if (down != nullptr) down->setEnabled(binding.listElementIndex + 1 < static_cast<int>(binding.descriptor.choices.size()));
        QAction* selected = menu.exec(event->globalPos());
        if (selected == up) _moveListItem(item->property(), binding.listElementIndex - 1);
        else if (selected == down) _moveListItem(item->property(), binding.listElementIndex + 1);
        else if (selected == remove) _removeListItem(item->property());
        return;
    }

    if (binding.isModelObjectAction) {
        QtTreePropertyBrowser::contextMenuEvent(event);
        return;
    }

    if (binding.isObjectListAction) {
        QtTreePropertyBrowser::contextMenuEvent(event);
        return;
    }

    QMenu menu(this);
    QAction* editAction = nullptr;
    QAction* createAction = nullptr;
    QAction* expressionAction = nullptr;
    const bool editingEnabled = _isKernelEditingEnabled(binding.descriptor);
    if (editingEnabled && _hasSpecializedEditor(binding.descriptor)) {
        editAction = menu.addAction(_specializedEditorActionText(binding.descriptor));
    }
    const bool hasExpressionAlternative = editingEnabled
        && binding.descriptor.kind == GenesysPropertyKind::String
        && binding.descriptor.editorHint != SimulationControlEditorHint::ParserExpression;
    if (hasExpressionAlternative) {
        expressionAction = menu.addAction(QStringLiteral("Build expression..."));
    }
    if (editingEnabled && binding.descriptor.supportsObjectCreation && !binding.control->hasObjectInstance()) {
        createAction = menu.addAction("Create object");
    }
    if (editAction == nullptr && createAction == nullptr) {
        QtTreePropertyBrowser::contextMenuEvent(event);
        return;
    }
    QAction* chosen = menu.exec(event->globalPos());

    if (chosen == editAction && editAction != nullptr) {
        _openSpecializedEditor(item->property());
    } else if (chosen == expressionAction && expressionAction != nullptr) {
        const auto currentBinding = _bindings.find(item->property());
        if (currentBinding != _bindings.end()) {
            _openExpressionBuilder(item->property(), currentBinding.value());
        }
    } else if (chosen == createAction && createAction != nullptr) {
        _createObjectForProperty(item->property());
    }
}

void ObjectPropertyBrowser::mouseDoubleClickEvent(QMouseEvent* event) {
    QtTreePropertyBrowser::mouseDoubleClickEvent(event);
    if (!_isRebuildingProperties) {
        _openSpecializedEditorForCurrentItem();
    }
}
