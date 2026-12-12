#pragma once

#include "../../../../kernel/simulator/model/ModelDataDefinition.h"
#include "../../../../kernel/simulator/essentialPlugins/Entity.h"

namespace GenesysKernel { class ModelComponent; }
using GenesysKernel::ModelComponent;

/**
 * Logical transfer destination. The model owns this definition; its receiver
 * is a non-owning reference to one registered Label ModelComponent.
 */
class LabelDefinition : public ModelDataDefinition {
public:
    LabelDefinition(Model* model, std::string name = "");
    ~LabelDefinition() override = default;

    static ModelDataDefinition* LoadInstance(Model* model, GenesysKernel::PersistenceRecord* fields);
    static GenesysKernel::PluginInformation* GetPluginInformation();
    static ModelDataDefinition* NewInstance(Model* model, std::string name = "");

    std::string show() override;

    /** Reject a second live receiver; nullptr detaches the current receiver. */
    void setEnterIntoLabelComponent(ModelComponent* enteringLabelComponent);
    /** Returns nullptr for a receiver no longer registered in this model. */
    ModelComponent* getEnterIntoLabelComponent() const;
    /** Schedules the original entity for a future Label dispatch event. */
    void sendEntityToLabelComponent(Entity* entity, double timeDelay);

protected:
    bool _loadInstance(GenesysKernel::PersistenceRecord* fields) override;
    void _saveInstance(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues) override;
    bool _check(std::string& errorMessage) override;

private:
    ModelComponent* _enteringLabelComponent = nullptr; // non-owning
};
