#include "RuleBehavior.h"
#include "AgentNode.h"
#include "GenericMessage.h"
#include "RuleDecision.h"
#include "RuleWorldModel.h"

#include "kernel/TraitsKernel.h"
#include "kernel/simulator/PluginInformation.h"
#include "kernel/simulator/SimulationControlAndResponse.h"
#include "kernel/simulator/essentialPlugins/StatisticsCollector.h"
#include "kernel/simulator/model/Model.h"
#include "kernel/statistics/SamplerDefaultImpl1.h"
#include "plugins/data/ExternalIntegration/CppCompiler.h"

#include <algorithm>
#include <functional>
#include <sstream>
#include <stdexcept>

using namespace GenesysKernel;

using namespace Plugins;

#ifdef PLUGINCONNECT_DYNAMIC
extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &RuleBehavior::GetPluginInformation;
}
#endif

namespace {
std::vector<std::string> splitNames(std::string names) {
	std::replace(names.begin(), names.end(), ',', ' ');
	std::istringstream stream(names);
	std::vector<std::string> result;
	for (std::string name; stream >> name;) {
		result.push_back(name);
	}
	return result;
}
}

RuleBehavior::RuleBehavior(Model* model, std::string name)
	: AgentBehavior(model, Util::TypeOf<RuleBehavior>(), name), _sampler(new GenesysKernel::TraitsKernel<GenesysKernel::Sampler_if>::Implementation()) {
	auto code = [this](const std::string& property, std::string RuleBehavior::*field, const std::string& help) {
		return new SimulationControlSourceCodeString(
			[this, field]() { return GenesysKernel::SourceCodeString(this->*field); }, [this, field](GenesysKernel::SourceCodeString value) { this->*field = value.str(); },
			Util::TypeOf<RuleBehavior>(), getName(), property, help);
	};
	std::vector<GenesysKernel::SimulationControl*> controls{
		code("InitializationCode", &RuleBehavior::_initializationCode, "C++ code that sets the fields common to the agents at each replication, with set(field, value)."),
		code("DecisionCode", &RuleBehavior::_decisionCode, "C++ code of the decision of one agent, with name, round, get, set, received, neighbors, send, environment and random."),
		code("Includes", &RuleBehavior::_includes, "Includes and declarations used by the code, such as the types of the objects kept in fields."),
		new SimulationControlString(
			[this]() { return _cppCompiler != nullptr ? _cppCompiler->getName() : std::string(""); },
			[this](std::string name) { setCppCompiler(_findCppCompiler(_parentModel, name)); },
			Util::TypeOf<RuleBehavior>(), getName(), "CppCompiler", "CppCompiler that compiles the code at the model check."),
		new SimulationControlString(
			std::bind(&RuleBehavior::getMeasuredFields, this), std::bind(&RuleBehavior::setMeasuredFields, this, std::placeholders::_1),
			Util::TypeOf<RuleBehavior>(), getName(), "MeasuredFields", "Numeric fields measured at each round, for each agent and on average over the agents.")};
	for (GenesysKernel::SimulationControl* control : controls) {
		_parentModel->getControls()->insert(control);
		_addSimulationControl(control);
	}
}

RuleBehavior::~RuleBehavior() = default;

GenesysKernel::PluginInformation* RuleBehavior::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<RuleBehavior>(), &RuleBehavior::LoadInstance, &RuleBehavior::NewInstance);
	info->setCategory("Agents");
	info->insertDynamicLibFileDependence("cppcompiler.so");
	info->setDescriptionHelp("Behavior of rule-based agents, whose initialization and decision are C++ code compiled at the model check.");
	return info;
}

ModelDataDefinition* RuleBehavior::LoadInstance(Model* model, PersistenceRecord* fields) {
	// The CppCompiler is another element of the model. Until it is loaded, the loader tries this behavior again.
	const std::string compiler = fields->loadField("cppCompiler", std::string(""));
	if (!compiler.empty() && _findCppCompiler(model, compiler) == nullptr) {
		return nullptr;
	}
	RuleBehavior* behavior = new RuleBehavior(model);
	behavior->_loadInstance(fields);
	return behavior;
}

ModelDataDefinition* RuleBehavior::NewInstance(Model* model, std::string name) {
	return new RuleBehavior(model, name);
}

std::unique_ptr<AgentDecision> RuleBehavior::decide(const AgentPerception& perception, const AgentWorldModel* worldModel) {
	if (_decide == nullptr) {
		throw std::runtime_error("the code of RuleBehavior \"" + getName() + "\" is not compiled");
	}
	rule::AgentData data = _data(perception);
	data.world = &static_cast<const RuleWorldModel*>(worldModel)->getFields();
	_decide(data);

	auto decision = std::make_unique<RuleDecision>();
	decision->fields = std::move(data.changes);
	for (rule::Message& message : data.sent) {
		AgentNode* receiver = nullptr;
		if (!message.receiver.empty()) {
			auto neighbor = std::find_if(perception.neighbors.begin(), perception.neighbors.end(),
					[&](AgentNode* node) { return node->getName() == message.receiver; });
			if (neighbor == perception.neighbors.end()) {
				throw std::invalid_argument("no channel to \"" + message.receiver + "\"");
			}
			receiver = *neighbor;
		}
		decision->messages.push_back(std::make_shared<GenericMessage>(perception.agent, receiver, std::move(message)));
	}
	return decision;
}

void RuleBehavior::apply(AgentDecision* decision, AgentWorldModel* worldModel) {
	static_cast<RuleWorldModel*>(worldModel)->getFields().merge(static_cast<RuleDecision*>(decision)->fields);
}

void RuleBehavior::initialize(const std::vector<AgentNode*>& agents) {
	// The sampler restarts only with the simulation, so the replications differ and a run repeats with the same seed.
	if (_parentModel->getSimulation()->getCurrentReplicationNumber() == 1) {
		if (auto* sampler = dynamic_cast<SamplerDefaultImpl1*>(_sampler.get())) {
			sampler->reset();
		}
	}
	if (_initialize == nullptr) {
		return;
	}
	const rule::Fields empty;
	for (AgentNode* agent : agents) {
		auto* world = static_cast<RuleWorldModel*>(agent->getWorldModel());
		AgentPerception perception;
		perception.agent = agent;
		rule::AgentData data = _data(perception);
		data.world = &empty;
		// A failure reaches the network, which stops the simulation, and the agent keeps none of the fields set before it.
		try {
			_initialize(data);
		} catch (const std::exception& e) {
			throw std::runtime_error("agent \"" + agent->getName() + "\": " + e.what());
		}
		world->getFields() = std::move(data.changes);
		world->getFields().merge(world->getInitialFields());
	}
}

void RuleBehavior::endRound(const std::vector<AgentNode*>& agents) {
	for (const auto& [name, collectors] : _collectors) {
		double sum = 0.0;
		unsigned int count = 0;
		for (AgentNode* agent : agents) {
			const rule::Fields& fields = static_cast<RuleWorldModel*>(agent->getWorldModel())->getFields();
			if (fields.isNumber(name)) {
				const double value = fields.get<double>(name);
				collectors.first->getStatistics()->getCollector()->addValue(value);
				sum += value;
				count++;
			}
		}
		if (count > 0) {
			collectors.second->getStatistics()->getCollector()->addValue(sum / count);
		}
	}
}

std::string RuleBehavior::worldModelType() const {
	return Util::TypeOf<RuleWorldModel>();
}

std::vector<std::string> RuleBehavior::producedMessageTypes() const {
	return {Util::TypeOf<GenericMessage>()};
}

std::vector<std::string> RuleBehavior::acceptedMessageTypes() const {
	return {Util::TypeOf<GenericMessage>()};
}

void RuleBehavior::setInitializationCode(const std::string& code) {
	_initializationCode = code;
}

std::string RuleBehavior::getInitializationCode() const {
	return _initializationCode;
}

void RuleBehavior::setDecisionCode(const std::string& code) {
	_decisionCode = code;
}

std::string RuleBehavior::getDecisionCode() const {
	return _decisionCode;
}

void RuleBehavior::setIncludes(const std::string& includes) {
	_includes = includes;
}

std::string RuleBehavior::getIncludes() const {
	return _includes;
}

void RuleBehavior::setCppCompiler(CppCompiler* compiler) {
	RuleLibrary::Prepare(compiler);
	_cppCompiler = compiler;
	if (compiler != nullptr) {
		_attachedDataInsert("CppCompiler", compiler);
	} else {
		_attachedDataRemove("CppCompiler");
	}
}

CppCompiler* RuleBehavior::getCppCompiler() const {
	return _cppCompiler;
}

void RuleBehavior::setMeasuredFields(const std::string& fields) {
	_measuredFields = fields;
}

std::string RuleBehavior::getMeasuredFields() const {
	return _measuredFields;
}

unsigned int RuleBehavior::getCompilations() const {
	return _library.getCompilations();
}

bool RuleBehavior::_loadInstance(PersistenceRecord* fields) {
	bool res = AgentBehavior::_loadInstance(fields);
	if (res) {
		_initializationCode = fields->loadField("initializationCode", std::string(""));
		_decisionCode = fields->loadField("decisionCode", std::string(""));
		_includes = fields->loadField("includes", std::string(""));
		_measuredFields = fields->loadField("measuredFields", std::string(""));
		setCppCompiler(_findCppCompiler(_parentModel, fields->loadField("cppCompiler", std::string(""))));
	}
	return res;
}

void RuleBehavior::_saveInstance(PersistenceRecord* fields, bool saveDefaultValues) {
	AgentBehavior::_saveInstance(fields, saveDefaultValues);
	fields->saveField("initializationCode", _initializationCode, std::string(""), saveDefaultValues);
	fields->saveField("decisionCode", _decisionCode, std::string(""), saveDefaultValues);
	fields->saveField("includes", _includes, std::string(""), saveDefaultValues);
	fields->saveField("measuredFields", _measuredFields, std::string(""), saveDefaultValues);
	fields->saveField("cppCompiler", _cppCompiler != nullptr ? _cppCompiler->getName() : std::string(""), std::string(""), saveDefaultValues);
}

bool RuleBehavior::_check(std::string& errorMessage) {
	if (_cppCompiler == nullptr) {
		errorMessage += "RuleBehavior \"" + getName() + "\" has no CppCompiler. ";
		return false;
	}
	_initialize = nullptr;
	_decide = nullptr;
	std::string error;
	if (!_library.build(_cppCompiler, _source(), {"genesysRuleInitialize", "genesysRuleDecide"}, error)) {
		errorMessage += "RuleBehavior \"" + getName() + "\" code does not compile: " + error;
		return false;
	}
	_initialize = reinterpret_cast<Function>(_library.symbol("genesysRuleInitialize"));
	_decide = reinterpret_cast<Function>(_library.symbol("genesysRuleDecide"));
	return true;
}

void RuleBehavior::_createInternalStatisticReporters() {
	_statisticReportersClear();
	_collectors.clear();
	if (_reportStatistics) {
		for (const std::string& name : splitNames(_measuredFields)) {
			auto* agents = new StatisticsCollector(_parentModel, getName() + "." + name, this);
			auto* average = new StatisticsCollector(_parentModel, getName() + "." + name + ".Average", this);
			_statisticReporterInsert(name, agents);
			_statisticReporterInsert(name + ".Average", average);
			_collectors[name] = {agents, average};
		}
	}
}

std::string RuleBehavior::_source() const {
	// The code of the modeler becomes the body of two methods of a class derived from rule::Agent,
	// so it calls get, set, send and the other methods of the agent directly.
	return "#include \"plugins/data/Agents/RuleCode.h\"\n" + _includes + R"(
using namespace rule;
namespace {
struct GenesysRuleBehavior : Agent {
	using Agent::Agent;
	void initialize() {
)" + _initializationCode + R"(
	}
	void decide() {
)" + _decisionCode + R"(
	}
};
}
extern "C" void genesysRuleInitialize(rule::AgentData& data) { GenesysRuleBehavior(data).initialize(); }
extern "C" void genesysRuleDecide(rule::AgentData& data) { GenesysRuleBehavior(data).decide(); }
)";
}

rule::AgentData RuleBehavior::_data(const AgentPerception& perception) {
	rule::AgentData data;
	data.name = perception.agent->getName();
	data.round = perception.round;
	for (const std::shared_ptr<AgentMessage>& message : perception.messages) {
		if (auto* generic = dynamic_cast<const GenericMessage*>(message.get())) {
			data.received.push_back(generic->getContent());
		}
	}
	for (AgentNode* neighbor : perception.neighbors) {
		data.neighbors.push_back(neighbor->getName());
	}
	for (const std::shared_ptr<AgentMessage>& message : perception.environment) {
		if (auto* generic = dynamic_cast<const GenericMessage*>(message.get())) {
			data.environment = &generic->getContent().fields;
		}
	}
	data.random = [this]() { return _sampler->random(); };
	return data;
}

CppCompiler* RuleBehavior::_findCppCompiler(Model* model, const std::string& name) {
	return dynamic_cast<CppCompiler*>(model->getDataManager()->getDataDefinition(Util::TypeOf<CppCompiler>(), name));
}
