#ifndef RULEWORLDMODEL_H
#define RULEWORLDMODEL_H

#include "AgentWorldModel.h"
#include "RuleCode.h"
#include "kernel/simulator/PluginInformation.h"

#include <string>

/*!
 * \brief Fields of one rule-based agent, each with a number, a text or an object.
 *
 * At each replication the initialization code of the behavior builds the fields common to its
 * agents, and the initial values of this world model replace numbers and texts of those fields for
 * this agent only.
 */
class RuleWorldModel : public AgentWorldModel {
public:
	RuleWorldModel(Model* model, std::string name = "");
	virtual ~RuleWorldModel() override = default;

public:
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelDataDefinition* LoadInstance(Model* model, GenesysKernel::PersistenceRecord* fields);
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");

public:
	void setInitialValue(const std::string& field, double value);
	void setInitialValue(const std::string& field, const std::string& value);
	/*! \brief Initial values as "field = value; ...", with texts in double quotes. */
	void setInitialValues(const std::string& text);
	std::string getInitialValues() const;
	const rule::Fields& getInitialFields() const;
	rule::Fields& getFields();
	const rule::Fields& getFields() const;
	/*! \brief Restores the initial values. The behavior then runs its initialization code. */
	virtual void reset() override;
	virtual std::string show() override;

protected:
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord* fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues) override;

private:
	rule::Fields _initialValues;
	rule::Fields _fields;
};

#endif /* RULEWORLDMODEL_H */
