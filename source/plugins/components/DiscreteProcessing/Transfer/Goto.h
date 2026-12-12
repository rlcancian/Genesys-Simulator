#pragma once

#include "../../../../kernel/simulator/model/ModelComponent.h"
#include "../../../data/DiscreteProcessing/Transfer/LabelDefinition.h"
#include "../../../../kernel/util/Util.h"

/** Transfers its incoming entity to a LabelDefinition without a conventional output. */
class Goto : public ModelComponent {
public:
    explicit Goto(Model* model, std::string name = "");
    ~Goto() override = default;

    static GenesysKernel::PluginInformation* GetPluginInformation();
    static ModelComponent* LoadInstance(Model* model, GenesysKernel::PersistenceRecord* fields);
    static ModelDataDefinition* NewInstance(Model* model, std::string name = "");

    std::string show() override;
    void setLabelDefinition(LabelDefinition* definition);
    LabelDefinition* getLabelDefinition() const;
    void setTimeDelayExpression(const std::string& expression);
    std::string getTimeDelayExpression() const;
    void setTimeDelayTimeUnit(GenesysKernel::Util::TimeUnit unit);
    GenesysKernel::Util::TimeUnit getTimeDelayTimeUnit() const;

protected:
    bool _loadInstance(GenesysKernel::PersistenceRecord* fields) override;
    void _saveInstance(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues) override;
    bool _check(std::string& errorMessage) override;
    void _onDispatchEvent(Entity* entity, unsigned int inputPortNumber) override;
    void _createEditableDataDefinitions() override;

private:
    const struct {
        const std::string timeDelayExpression = "0.0";
        const GenesysKernel::Util::TimeUnit timeDelayTimeUnit = GenesysKernel::Util::TimeUnit::second;
    } DEFAULT;

    LabelDefinition* _destination = nullptr; // attached, never owned
    std::string _destinationName;
    std::string _timeDelayExpression = DEFAULT.timeDelayExpression;
    GenesysKernel::Util::TimeUnit _timeDelayTimeUnit = DEFAULT.timeDelayTimeUnit;
};
