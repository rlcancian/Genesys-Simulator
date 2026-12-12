#include "ModelInspectorController.h"

#include "graphicals/ModelGraphicsView.h"

#include "../../../../kernel/simulator/model/Model.h"
#include "../../../../kernel/simulator/model/ModelComponent.h"
#include "../../../../kernel/simulator/model/ModelDataDefinition.h"
#include "../../../../kernel/simulator/model/ModelDataManager.h"
#include "kernel/simulator/GenesysPropertyIntrospection.h"
#include "graphicals/ModelGraphicsScene.h"
#include "graphicals/GraphicalModelComponent.h"
#include "graphicals/GraphicalModelDataDefinition.h"
#include "../../../../kernel/simulator/model/ModelManager.h"
#include "kernel/simulator/Simulator.h"
#include "kernel/util/Util.h"

#include <Qt>
#include <QFont>
#include <QSignalBlocker>

#include <memory>
#include <set>

using namespace GenesysKernel;


namespace {
void collectEditableReferencedDataDefinitionIds(
    List<GenesysKernel::SimulationControl*>* controls,
    QSet<Util::identification>& ids,
    std::set<const GenesysKernel::SimulationControl*>& recursionPath,
    int depth = 0
    ) {
    if (controls == nullptr || depth > 10) {
        return;
    }

    for (GenesysKernel::SimulationControl* control : *controls->list()) {
        if (control == nullptr || recursionPath.find(control) != recursionPath.end()) {
            continue;
        }

        const GenesysKernel::GenesysPropertyDescriptor descriptor = GenesysKernel::GenesysPropertyIntrospection::describe(control);
        if (descriptor.isModelDataDefinitionReference && !descriptor.readOnly) {
            ModelDataDefinition* referenced = control->getReferencedModelDataDefinition();
            if (referenced != nullptr) {
                ids.insert(referenced->getId());
            }
        }

        recursionPath.insert(control);
        if (descriptor.supportsListEditor && descriptor.isClass) {
            const int itemCount = static_cast<int>(descriptor.choices.size());
            for (int index = 0; index < itemCount; ++index) {
                collectEditableReferencedDataDefinitionIds(
                    control->getChildSimulationControls(index),
                    ids,
                    recursionPath,
                    depth + 1
                    );
            }
        } else if (descriptor.supportsInlineExpansion && control->hasObjectInstance()) {
            collectEditableReferencedDataDefinitionIds(
                control->getChildSimulationControls(),
                ids,
                recursionPath,
                depth + 1
                );
        }
        recursionPath.erase(control);
    }
}

QSet<Util::identification> editableDataDefinitionIds(Model* model) {
    QSet<Util::identification> ids;
    if (model == nullptr) {
        return ids;
    }

    std::set<const GenesysKernel::SimulationControl*> recursionPath;
    if (model->getComponentManager() != nullptr) {
        for (ModelComponent* component : *model->getComponentManager()->getAllComponents()) {
            if (component != nullptr) {
                collectEditableReferencedDataDefinitionIds(component->getSimulationControls(), ids, recursionPath);
            }
        }
    }

    if (model->getDataManager() != nullptr) {
        for (const std::string& dataTypename : model->getDataManager()->getDataDefinitionClassnames()) {
            List<ModelDataDefinition*>* definitions = model->getDataManager()->getDataDefinitionList(dataTypename);
            if (definitions == nullptr) {
                continue;
            }
            for (ModelDataDefinition* definition : *definitions->list()) {
                if (definition != nullptr) {
                    collectEditableReferencedDataDefinitionIds(definition->getSimulationControls(), ids, recursionPath);
                }
            }
        }
    }
    return ids;
}
} // namespace

// Build the controller with narrow Qt/kernel dependencies for Phase 3.
ModelInspectorController::ModelInspectorController(Simulator* simulator,
                                                   QTreeWidget* componentsTree,
                                                   QTreeWidget* dataDefinitionsTree,
                                                   ModelGraphicsView* graphicsView)
    : _simulator(simulator),
      _componentsTree(componentsTree),
      _dataDefinitionsTree(dataDefinitionsTree),
      _graphicsView(graphicsView) {
}

// Keep the Components tree actualization behavior equivalent to legacy MainWindow logic.
void ModelInspectorController::actualizeModelComponents(bool force) const {
    Q_UNUSED(force)

    Model* m = _simulator->getModelManager()->current();
    _componentsTree->clear();
    if (m == nullptr) {
        return;
    }

    for (ModelComponent* comp : *m->getComponentManager()->getAllComponents()) {
        QList<QTreeWidgetItem*> items = _componentsTree->findItems(
            QString::fromStdString(std::to_string(comp->getId())),
            Qt::MatchExactly | Qt::MatchRecursive,
            0);
        if (items.size() == 0) {
            QTreeWidgetItem* treeComp = new QTreeWidgetItem(_componentsTree);
            treeComp->setData(0, Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(comp)));
            treeComp->setText(0, QString::fromStdString(std::to_string(comp->getId())));
            treeComp->setText(1, QString::fromStdString(comp->getClassname()));
            treeComp->setText(2, QString::fromStdString(comp->getName()));
            std::string properties = "";
            for (auto control : *comp->getSimulationControls()->list()) {
                properties += control->getName() + ":" + control->getValue() + ", ";
            }
            properties = properties.substr(0, properties.length() - 2);
            treeComp->setText(3, QString::fromStdString(properties));
        }
    }

    _componentsTree->resizeColumnToContents(0);
    _componentsTree->resizeColumnToContents(1);
    _componentsTree->resizeColumnToContents(2);
}

// Keep the Data Definitions tree actualization behavior equivalent to legacy MainWindow logic.
void ModelInspectorController::actualizeModelDataDefinitions(bool force) const {
    Q_UNUSED(force)

    Model* m = _simulator->getModelManager()->current();
    const QList<QTreeWidgetItem*> selectedItems = _dataDefinitionsTree->selectedItems();
    const quintptr selectedIdentity = selectedItems.isEmpty() ? 0
        : selectedItems.first()->data(0, Qt::UserRole).value<quintptr>();
    bool selectedStillInModel = false;
    if (m != nullptr && selectedIdentity != 0) {
        for (const std::string& type : m->getDataManager()->getDataDefinitionClassnames()) {
            for (ModelDataDefinition* definition : *m->getDataManager()->getDataDefinitionList(type)->list()) {
                selectedStillInModel |= reinterpret_cast<quintptr>(definition) == selectedIdentity;
            }
        }
    }
    // Rebuilding rows for an existing selection must not emit a transient empty
    // selection, which detaches the Property Editor during a list edit.
    std::unique_ptr<QSignalBlocker> selectionBlocker;
    if (selectedStillInModel) {
        selectionBlocker = std::make_unique<QSignalBlocker>(_dataDefinitionsTree);
    }
    _dataDefinitionsTree->clear();
    if (m == nullptr) {
        return;
    }

    const QSet<Util::identification> editableIds = editableDataDefinitionIds(m);

    // Iterate over a value snapshot of class names to populate the tree without manual ownership handling.
    for (std::string dataTypename : m->getDataManager()->getDataDefinitionClassnames()) {
        for (ModelDataDefinition* comp : *m->getDataManager()->getDataDefinitionList(dataTypename)->list()) {
            QList<QTreeWidgetItem*> items = _dataDefinitionsTree->findItems(
                QString::fromStdString(std::to_string(comp->getId())),
                Qt::MatchExactly | Qt::MatchRecursive,
                0);
            if (items.size() == 0) {
                QTreeWidgetItem* treeComp = new QTreeWidgetItem(_dataDefinitionsTree);
                treeComp->setData(0, Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(comp)));
                if (selectedStillInModel && reinterpret_cast<quintptr>(comp) == selectedIdentity) {
                    _dataDefinitionsTree->setCurrentItem(treeComp);
                    treeComp->setSelected(true);
                }
                treeComp->setText(0, QString::fromStdString(std::to_string(comp->getId())));
                treeComp->setText(1, QString::fromStdString(comp->getClassname()));
                treeComp->setText(2, QString::fromStdString(comp->getName()));
                std::string properties = "";
                for (auto control : *comp->getSimulationControls()->list()) {
                    properties += control->getName() + ":" + control->getValue() + ", ";
                }
                properties = properties.substr(0, properties.length() - 2);
                treeComp->setText(3, QString::fromStdString(properties));

                if (editableIds.contains(comp->getId())) {
                    // Bold names identify DataDefinitions that are editable through an owning model object.
                    QFont nameFont = treeComp->font(2);
                    nameFont.setBold(true);
                    treeComp->setFont(2, nameFont);
                    treeComp->setToolTip(2, QObject::tr("Editable DataDefinition referenced by a model property."));
                }
            }
        }
    }

    _dataDefinitionsTree->resizeColumnToContents(0);
    _dataDefinitionsTree->resizeColumnToContents(1);
    _dataDefinitionsTree->resizeColumnToContents(2);
}

// Preserve rename-start behavior by enabling editability only for the name column.
void ModelInspectorController::beginDataDefinitionNameEdit(QTreeWidgetItem* item, int column) const {
    if (item == nullptr) {
        return;
    }

    if (column == 2) {
        item->setFlags(item->flags() | Qt::ItemIsEditable);
        _dataDefinitionsTree->editItem(item, column);
        item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    }
}

// Preserve rename-apply behavior by updating matched data-definition names in the model.
void ModelInspectorController::applyDataDefinitionNameChange(QTreeWidgetItem* item, int column) const {
    if (item == nullptr) {
        return;
    }

    if (column == 2) {
        QString after = item->text(column);
        Model* m = _simulator->getModelManager()->current();
        if (m == nullptr) {
            return;
        }

        // Iterate over a value snapshot of class names when applying renames to matching data definitions.
        for (std::string dataTypename : m->getDataManager()->getDataDefinitionClassnames()) {
            for (ModelDataDefinition* comp : *m->getDataManager()->getDataDefinitionList(dataTypename)->list()) {
                QString id = QString::fromStdString(Util::StrIndex(comp->getId()));
                if (id.contains(item->text(0))) {
                    comp->setName(after.toStdString());
                }
            }
        }
    }
}

// Preserve tree-to-scene selection synchronization and viewport centering behavior.
void ModelInspectorController::syncSelectedComponentTreeItemToScene() const {
    if (_componentsTree == nullptr || _graphicsView == nullptr) {
        return;
    }
    if (!_componentsTree->hasFocus() && !_componentsTree->viewport()->hasFocus()) {
        return;
    }

    QList<QTreeWidgetItem*> selectedItems = _componentsTree->selectedItems();
    if (selectedItems.isEmpty()) {
        return;
    }

    bool ok = false;
    const Util::identification compId = selectedItems.first()->text(0).toULongLong(&ok);
    if (!ok) {
        return;
    }

    ModelGraphicsScene* scene = _graphicsView->getScene();
    if (scene == nullptr) {
        return;
    }

    GraphicalModelComponent* gmc = scene->findGraphicalModelComponent(compId);
    if (gmc == nullptr) {
        return;
    }

    if (scene->selectedItems().size() == 1 && scene->selectedItems().first() == gmc) {
        _graphicsView->ensureVisible(gmc);
        return;
    }

    scene->clearSelection();
    gmc->setSelected(true);
    _graphicsView->ensureVisible(gmc);
    _graphicsView->centerOn(gmc);
}

ModelInspectorController::DataDefinitionSelection
ModelInspectorController::syncSelectedDataDefinitionTreeItemToScene() const {
    DataDefinitionSelection selection;
    if (_dataDefinitionsTree == nullptr || _graphicsView == nullptr) {
        return selection;
    }

    selection.handled = true;
    QList<QTreeWidgetItem*> selectedItems = _dataDefinitionsTree->selectedItems();
    if (selectedItems.isEmpty()) {
        return selection;
    }

    bool ok = false;
    const Util::identification dataDefinitionId = selectedItems.first()->text(0).toULongLong(&ok);
    if (!ok) {
        return selection;
    }

    Model* model = _simulator->getModelManager()->current();
    if (model == nullptr || model->getDataManager() == nullptr) {
        return selection;
    }

    for (const std::string& dataTypename : model->getDataManager()->getDataDefinitionClassnames()) {
        List<ModelDataDefinition*>* dataDefinitions = model->getDataManager()->getDataDefinitionList(dataTypename);
        if (dataDefinitions == nullptr) {
            continue;
        }
        for (ModelDataDefinition* candidate : *dataDefinitions->list()) {
            if (candidate != nullptr && candidate->getId() == dataDefinitionId) {
                selection.dataDefinition = candidate;
                break;
            }
        }
        if (selection.dataDefinition != nullptr) {
            break;
        }
    }

    ModelGraphicsScene* scene = _graphicsView->getScene();
    if (scene == nullptr || selection.dataDefinition == nullptr) {
        return selection;
    }

    GraphicalModelDataDefinition* gmdd =
        scene->findGraphicalModelDataDefinition(selection.dataDefinition);
    const bool gmddIsVisible =
        gmdd != nullptr
        && gmdd->scene() == scene
        && scene->getGraphicalModelDataDefinitions() != nullptr
        && scene->getGraphicalModelDataDefinitions()->contains(gmdd);

    // Selecting a DataDefinition in the inspector should leave the scene focused on the
    // corresponding GMDD when it is visible. If the GMDD is hidden by View/Show filters,
    // clearing the scene selection avoids keeping a stale unrelated object selected.
    scene->clearSelection();
    if (!gmddIsVisible) {
        return selection;
    }

    gmdd->setSelected(true);
    _graphicsView->ensureVisible(gmdd);
    _graphicsView->centerOn(gmdd);
    selection.graphicalDataDefinition = gmdd;
    return selection;
}
