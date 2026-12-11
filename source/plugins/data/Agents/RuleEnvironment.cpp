#include "RuleEnvironment.h"
#include "GenericMessage.h"

#include "kernel/TraitsKernel.h"
#include "kernel/simulator/PluginInformation.h"
#include "kernel/simulator/SimulationControlAndResponse.h"
#include "kernel/simulator/model/Model.h"
#include "kernel/statistics/SamplerDefaultImpl1.h"
#include "plugins/data/ExternalIntegration/CppCompiler.h"

using namespace GenesysKernel;

#ifdef PLUGINCONNECT_DYNAMIC
extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &RuleEnvironment::GetPluginInformation;
}
#endif

RuleEnvironment::RuleEnvironment(Model* model, std::string name)
	: AgentEnvironment(model, Util::TypeOf<RuleEnvironment>(), name), _sampler(new GenesysKernel::TraitsKernel<GenesysKernel::Sampler_if>::Implementation()) {
	auto code = [this](const std::string& property, std::string RuleEnvironment::*field, const std::string& help) {
		return new SimulationControlSourceCodeString(
			[this, field]() { return GenesysKernel::SourceCodeString(this->*field); }, [this, field](GenesysKernel::SourceCodeString value) { this->*field = value.str(); },
			Util::TypeOf<RuleEnvironment>(), getName(), property, help);
	};
	std::vector<GenesysKernel::SimulationControl*> controls{
		code("InitializationCode", &RuleEnvironment::_initializationCode, "C++ code that sets the fields of the environment at each replication, with set(field, value)."),
		code("UpdateCode", &RuleEnvironment::_updateCode, "C++ code that changes the fields with the messages received in the round, with received, get, set and random."),
		code("Includes", &RuleEnvironment::_includes, "Includes and declarations used by the code, such as the types of the objects kept in fields."),
		new SimulationControlString(
			[this]() { return _cppCompiler != nullptr ? _cppCompiler->getName() : std::string(""); },
			[this](std::string name) { setCppCompiler(_findCppCompiler(_parentModel, name)); },
			Util::TypeOf<RuleEnvironment>(), getName(), "CppCompiler", "CppCompiler that compiles the code at the model check.")};
	for (GenesysKernel::SimulationControl* control : controls) {
		_parentModel->getControls()->insert(control);
		_addSimulationControl(control);
	}
}

RuleEnvironment::~RuleEnvironment() = default;

GenesysKernel::PluginInformation* RuleEnvironment::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<RuleEnvironment>(), &RuleEnvironment::LoadInstance, &RuleEnvironment::NewInstance);
	info->setCategory("Agents");
	info->insertDynamicLibFileDependence("cppcompiler.so");
	info->setDescriptionHelp("Environment of rule-based agents, with named fields built and updated by C++ code compiled at the model check.");
	return info;
}

ModelDataDefinition* RuleEnvironment::LoadInstance(Model* model, PersistenceRecord* fields) {
	RuleEnvironment* environment = new RuleEnvironment(model);
	environment->_loadInstance(fields);
	return environment;
}

ModelDataDefinition* RuleEnvironment::NewInstance(Model* model, std::string name) {
	return new RuleEnvironment(model, name);
}

std::vector<std::shared_ptr<AgentMessage>> RuleEnvironment::perceive(AgentNode* /*agent*/) const {
	return {_perceived != nullptr ? _perceived : std::make_shared<GenericMessage>(nullptr, nullptr, rule::Message{"", "", _fields})};
}

void RuleEnvironment::apply(const std::vector<std::shared_ptr<AgentMessage>>& messages) {
	rule::EnvironmentData data;
	for (const std::shared_ptr<AgentMessage>& message : messages) {
		if (auto* generic = dynamic_cast<const GenericMessage*>(message.get())) {
			data.received.push_back(generic->getContent());
		}
	}
	_run(_update, data);
}

std::vector<std::string> RuleEnvironment::acceptedMessageTypes() const {
	return {Util::TypeOf<GenericMessage>()};
}

void RuleEnvironment::setInitializationCode(const std::string& code) {
	_initializationCode = code;
}

std::string RuleEnvironment::getInitializationCode() const {
	return _initializationCode;
}

void RuleEnvironment::setUpdateCode(const std::string& code) {
	_updateCode = code;
}

std::string RuleEnvironment::getUpdateCode() const {
	return _updateCode;
}

void RuleEnvironment::setIncludes(const std::string& includes) {
	_includes = includes;
}

std::string RuleEnvironment::getIncludes() const {
	return _includes;
}

void RuleEnvironment::setCppCompiler(CppCompiler* compiler) {
	RuleLibrary::Prepare(compiler);
	_cppCompiler = compiler;
	if (compiler != nullptr) {
		_attachedDataInsert("CppCompiler", compiler);
	} else {
		_attachedDataRemove("CppCompiler");
	}
}

CppCompiler* RuleEnvironment::getCppCompiler() const {
	return _cppCompiler;
}

const rule::Fields& RuleEnvironment::getFields() const {
	return _fields;
}

std::string RuleEnvironment::show() {
	return _fields.show();
}

bool RuleEnvironment::_loadInstance(PersistenceRecord* fields) {
	bool res = AgentEnvironment::_loadInstance(fields);
	if (res) {
		_initializationCode = fields->loadField("initializationCode", std::string(""));
		_updateCode = fields->loadField("updateCode", std::string(""));
		_includes = fields->loadField("includes", std::string(""));
		setCppCompiler(_findCppCompiler(_parentModel, fields->loadField("cppCompiler", std::string(""))));
	}
	return res;
}

void RuleEnvironment::_saveInstance(PersistenceRecord* fields, bool saveDefaultValues) {
	AgentEnvironment::_saveInstance(fields, saveDefaultValues);
	fields->saveField("initializationCode", _initializationCode, std::string(""), saveDefaultValues);
	fields->saveField("updateCode", _updateCode, std::string(""), saveDefaultValues);
	fields->saveField("includes", _includes, std::string(""), saveDefaultValues);
	fields->saveField("cppCompiler", _cppCompiler != nullptr ? _cppCompiler->getName() : std::string(""), std::string(""), saveDefaultValues);
}

bool RuleEnvironment::_check(std::string& errorMessage) {
	if (_cppCompiler == nullptr) {
		errorMessage += "RuleEnvironment \"" + getName() + "\" has no CppCompiler. ";
		return false;
	}
	_initialize = nullptr;
	_update = nullptr;
	std::string error;
	if (!_library.build(_cppCompiler, _source(), {"genesysEnvironmentInitialize", "genesysEnvironmentUpdate"}, error)) {
		errorMessage += "RuleEnvironment \"" + getName() + "\" code does not compile: " + error;
		return false;
	}
	_initialize = reinterpret_cast<Function>(_library.symbol("genesysEnvironmentInitialize"));
	_update = reinterpret_cast<Function>(_library.symbol("genesysEnvironmentUpdate"));
	return true;
}

void RuleEnvironment::_initBetweenReplications() {
	if (_parentModel->getSimulation()->getCurrentReplicationNumber() == 1) {
		if (auto* sampler = dynamic_cast<SamplerDefaultImpl1*>(_sampler.get())) {
			sampler->reset();
		}
	}
	_fields.clear();
	rule::EnvironmentData data;
	_run(_initialize, data);
}

std::string RuleEnvironment::_source() const {
	return "#include \"plugins/data/Agents/RuleCode.h\"\n" + _includes + R"(
using namespace rule;
namespace {
struct GenesysRuleEnvironment : Environment {
	using Environment::Environment;
	void initialize() {
)" + _initializationCode + R"(
	}
	void update() {
)" + _updateCode + R"(
	}
};
}
extern "C" void genesysEnvironmentInitialize(rule::EnvironmentData& data) { GenesysRuleEnvironment(data).initialize(); }
extern "C" void genesysEnvironmentUpdate(rule::EnvironmentData& data) { GenesysRuleEnvironment(data).update(); }
)";
}

void RuleEnvironment::_run(Function function, rule::EnvironmentData& data) {
	// The code changes a copy of the fields, published only when it ends. A failure reaches the network, which stops the simulation.
	rule::Fields fields = _fields;
	if (function != nullptr) {
		data.fields = &fields;
		data.random = [this]() { return _sampler->random(); };
		function(data);
	}
	_fields = std::move(fields);
	_perceived = std::make_shared<GenericMessage>(nullptr, nullptr, rule::Message{"", "", _fields});
}

CppCompiler* RuleEnvironment::_findCppCompiler(Model* model, const std::string& name) {
	return dynamic_cast<CppCompiler*>(model->getDataManager()->getDataDefinition(Util::TypeOf<CppCompiler>(), name));
}
