#ifndef BIOPARAMETER_H
#define BIOPARAMETER_H

#include <string>

#include "../../../kernel/simulator/model/ModelDataDefinition.h"
#include "kernel/simulator/PluginInformation.h"

/**
 * Scalar biochemical parameter, typically used as a kinetic constant.
 *
 * BioReaction may reference a BioParameter by name. Parameter lookup remains a
 * model-data responsibility, so missing references are reported by BioReaction
 * validation rather than by this value object.
 */
class BioParameter : public ModelDataDefinition {
public:
	BioParameter(Model* model, std::string name = "");
	virtual ~BioParameter() override = default;

public:
	static ModelDataDefinition* LoadInstance(Model* model, GenesysKernel::PersistenceRecord *fields);
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");

public:
	void setValue(double value);
	double getValue() const;
	void setUnit(std::string unit);
	std::string getUnit() const;

	virtual std::string show() override;

protected:
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord *fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord *fields, bool saveDefaultValues) override;
	virtual bool _check(std::string& errorMessage) override;


protected:
	// virtual void _createInternalStatisticReporters() override;
	// virtual void _createNonEditableDataDefinitions() override;
	// virtual void _createEditableDataDefinitions() override;
	// virtual void _createAttachedAttributes() override;

private:
	const struct DEFAULT_VALUES {
		double value = 0.0;
		std::string unit = "";
	} DEFAULT;

	double _value = DEFAULT.value;
	std::string _unit = DEFAULT.unit;
};

#endif /* BIOPARAMETER_H */
