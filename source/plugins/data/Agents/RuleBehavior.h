#ifndef RULEBEHAVIOR_H
#define RULEBEHAVIOR_H

#include "AgentBehavior.h"
#include "RuleCode.h"
#include "RuleLibrary.h"
#include "kernel/simulator/PluginInformation.h"

#include <map>
#include <memory>
#include <string>
#include <utility>

class CppCompiler;
namespace GenesysKernel {
class Sampler_if;
}
namespace Plugins {
class StatisticsCollector;
}

/*!
 * \brief Behavior of rule-based agents, whose decision rule is C++ code written by the modeler.
 *
 * The initialization code builds the world model common to the agents at each replication, and
 * the decision code is the body of decide(), reading the fields of the agent at the start of the
 * round, its messages, its neighbors and the environment, and setting fields and messages. Both are
 * compiled by a CppCompiler of the model at the model check, as CppForG does, and compiled again only
 * when they change.
 */
class RuleBehavior : public AgentBehavior {
public:
	RuleBehavior(Model* model, std::string name = "");
	virtual ~RuleBehavior() override;

public:
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelDataDefinition* LoadInstance(Model* model, GenesysKernel::PersistenceRecord* fields);
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");

public:
	virtual std::unique_ptr<AgentDecision> decide(const AgentPerception& perception, const AgentWorldModel* worldModel) override;
	virtual void apply(AgentDecision* decision, AgentWorldModel* worldModel) override;
	virtual void initialize(const std::vector<AgentNode*>& agents) override;
	virtual void endRound(const std::vector<AgentNode*>& agents) override;
	virtual std::string worldModelType() const override;
	virtual std::vector<std::string> producedMessageTypes() const override;
	virtual std::vector<std::string> acceptedMessageTypes() const override;

public:
	/*! \brief Body of a method that sets the fields common to the agents at each replication. */
	void setInitializationCode(const std::string& code);
	std::string getInitializationCode() const;
	/*! \brief Body of the decision of one agent in one round. */
	void setDecisionCode(const std::string& code);
	std::string getDecisionCode() const;
	/*! \brief Includes and declarations, such as the types of the objects kept in fields. */
	void setIncludes(const std::string& includes);
	std::string getIncludes() const;
	void setCppCompiler(CppCompiler* compiler);
	CppCompiler* getCppCompiler() const;
	/*! \brief Names of the numeric fields measured at each round, separated by spaces or commas. */
	void setMeasuredFields(const std::string& fields);
	std::string getMeasuredFields() const;
	/*! \brief Number of times the code was compiled. */
	unsigned int getCompilations() const;

protected:
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord* fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues) override;
	virtual bool _check(std::string& errorMessage) override;
	virtual void _createInternalStatisticReporters() override;

private:
	using Function = void (*)(rule::AgentData&);
	std::string _source() const;
	rule::AgentData _data(const AgentPerception& perception);
	static CppCompiler* _findCppCompiler(Model* model, const std::string& name);

private:
	std::string _initializationCode;
	std::string _decisionCode;
	std::string _includes;
	std::string _measuredFields;
	CppCompiler* _cppCompiler = nullptr;
	RuleLibrary _library;
	Function _initialize = nullptr;
	Function _decide = nullptr;
	std::unique_ptr<GenesysKernel::Sampler_if> _sampler;
	/*! \brief For each measured field, the collector of each agent value and the collector of the average over the agents. */
	std::map<std::string, std::pair<Plugins::StatisticsCollector*, Plugins::StatisticsCollector*>> _collectors;
};

#endif /* RULEBEHAVIOR_H */
