#ifndef GRAPHICALMODELBUILDER_H
#define GRAPHICALMODELBUILDER_H

#include <map>
#include <string>

#include <QColor>

namespace GenesysKernel { class Simulator; }
using GenesysKernel::Simulator;
class QTextEdit;
class ModelGraphicsView;
class ModelGraphicsScene;
namespace GenesysKernel { class ModelComponent; }
using GenesysKernel::ModelComponent;
class GraphicalModelComponent;
namespace GenesysKernel { class ModelDataDefinition; }
using GenesysKernel::ModelDataDefinition;
class GraphicalModelDataDefinition;
namespace GenesysKernel {
template<typename T> class List;
}

// Document the service that rebuilds graphical scene artifacts from kernel models.
/**
 * @brief Service that reconstructs graphical components/connections from kernel model data.
 *
 * This builder is used after model loading to recreate the scene representation while keeping
 * MainWindow as a compatibility façade. It acts as a model-representation bridge between the
 * kernel component graph and GUI graphical items.
 *
 * Responsibilities:
 * - recursively create graphical nodes/connections for component branches;
 * - generate a full scene representation from model source components;
 * - apply plugin-category visual metadata needed during reconstruction.
 *
 * Boundaries:
 * - it does not persist files or parse textual model language;
 * - it does not manage selection/property editor/simulation command flows;
 * - it operates as a reconstruction service, not a controller.
 */
class GraphicalModelBuilder {
public:
    /** @brief Creates the reconstruction service used by load/rebuild compatibility flows. */
    GraphicalModelBuilder(Simulator* simulator,
                          ModelGraphicsView* graphicsView,
                          ModelGraphicsScene* scene,
                          std::map<std::string, QColor>* pluginCategoryColor,
                          QTextEdit* console);

    /**
     * @brief Restricts this builder and the target scene to one ModelDataDefinition level.
     *
     * Root model tabs use level 0 today. Submodel tabs will use the owner component/data
     * definition level, so rebuilds can be reused without mixing visual scopes.
     */
    void setModelLevelFilter(unsigned int modelLevel);
    /** @brief Clears the level restriction and restores full-model rebuild semantics. */
    void clearModelLevelFilter();

    /**
     * @brief Recursively rebuilds graphical items and links from one model-component branch.
     */
    void recursivalyGenerateGraphicalModelFromModel(ModelComponent* component,
                                                    GenesysKernel::List<ModelComponent*>* visited,
                                                    std::map<ModelComponent*, GraphicalModelComponent*>* map,
                                                    int* x,
                                                    int* y,
                                                    int* ymax,
                                                    int sequenceInLine);

    /** @brief Rebuilds the full scene model representation from kernel source components. */
    void generateGraphicalModelFromModel();
    /**
     * @brief Synchronizes graphical data definitions while preserving existing layout.
     * @details A non-root level discovers its directly registered ModelDataDefinitions
     * even without process components or attached/internal links. Root-level visibility
     * retains the established process-association behavior. This does not draw
     * mathematical Network transitions or change domain object ownership.
     */
    static void synchronizeGraphicalDataDefinitionsLayer(Simulator* simulator, ModelGraphicsScene* scene);

private:
    void rebuildGraphicalDataDefinitionsLayer(std::map<ModelComponent*, GraphicalModelComponent*>* componentMap);
    bool componentBelongsToActiveModelLevel(ModelComponent* component) const;

    Simulator* _simulator;
    ModelGraphicsView* _graphicsView;
    ModelGraphicsScene* _scene;
    std::map<std::string, QColor>* _pluginCategoryColor;
    QTextEdit* _console;
};

#endif // GRAPHICALMODELBUILDER_H
