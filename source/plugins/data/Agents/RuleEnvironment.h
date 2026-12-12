#ifndef RULEENVIRONMENT_H
#define RULEENVIRONMENT_H

#include "AgentEnvironment.h"
#include "RuleCode.h"
#include "RuleLibrary.h"
#include "kernel/simulator/PluginInformation.h"

#include <memory>
#include <string>
#include <vector>

class CppCompiler;
class GenericMessage;
namespace GenesysKernel {
class Sampler_if;
}

/*!
 * \brief Environment whose state is a set of named fields, built and updated by C++ code written
 * by the modeler.
 *
 * The initialization code sets the fields at each replication. Every agent perceives the fields,
 * without changing them, and at the end of each round the update code receives the messages sent to
 * the environment, ordered by sender, and changes the fields, resolving conflicts between agents.
 * Both are compiled by a CppCompiler of the model at the model check.
 */
class RuleEnvironment : public AgentEnvironment {
public:
	RuleEnvironment(Model* model, std::string name = "");
	virtual ~RuleEnvironment() override;

public:
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelDataDefinition* LoadInstance(Model* model, GenesysKernel::PersistenceRecord* fields);
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");

public:
	virtual std::vector<std::shared_ptr<AgentMessage>> perceive(AgentNode* agent) const override;
	virtual void apply(const std::vector<std::shared_ptr<AgentMessage>>& messages) override;
	virtual std::vector<std::string> acceptedMessageTypes() const override;

public:
	void setInitializationCode(const std::string& code);
	std::string getInitializationCode() const;
	void setUpdateCode(const std::string& code);
	std::string getUpdateCode() const;
	void setIncludes(const std::string& includes);
	std::string getIncludes() const;
	void setCppCompiler(CppCompiler* compiler);
	CppCompiler* getCppCompiler() const;
	const rule::Fields& getFields() const;
	virtual std::string show() override;

protected:
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord* fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues) override;
	virtual bool _check(std::string& errorMessage) override;
	virtual void _initBetweenReplications() override;

private:
	using Function = void (*)(rule::EnvironmentData&);
	std::string _source() const;
	void _run(Function function, rule::EnvironmentData& data);
	static CppCompiler* _findCppCompiler(Model* model, const std::string& name);

private:
	std::string _initializationCode;
	std::string _updateCode;
	std::string _includes;
	CppCompiler* _cppCompiler = nullptr;
	RuleLibrary _library;
	Function _initialize = nullptr;
	Function _update = nullptr;
	std::unique_ptr<GenesysKernel::Sampler_if> _sampler;
	rule::Fields _fields;
	/*! \brief The fields as every agent perceives them, rebuilt when they change. */
	std::shared_ptr<GenericMessage> _perceived;
};

#endif /* RULEENVIRONMENT_H */
