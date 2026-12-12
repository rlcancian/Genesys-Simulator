#include "RuleWorldModel.h"

#include "kernel/simulator/PluginInformation.h"
#include "kernel/simulator/model/Model.h"

#include <charconv>
#include <functional>
#include <vector>

using namespace GenesysKernel;

#ifdef PLUGINCONNECT_DYNAMIC
extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &RuleWorldModel::GetPluginInformation;
}
#endif

RuleWorldModel::RuleWorldModel(Model* model, std::string name)
	: AgentWorldModel(model, Util::TypeOf<RuleWorldModel>(), name) {
	auto* initialValues = new SimulationControlString(
		std::bind(&RuleWorldModel::getInitialValues, this), std::bind(&RuleWorldModel::setInitialValues, this, std::placeholders::_1),
		Util::TypeOf<RuleWorldModel>(), getName(), "InitialValues",
		"Numbers and texts of this agent that replace those set by the initialization code, as field = value; field = \"text\"");
	_parentModel->getControls()->insert(initialValues);
	_addSimulationControl(initialValues);
}

GenesysKernel::PluginInformation* RuleWorldModel::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<RuleWorldModel>(), &RuleWorldModel::LoadInstance, &RuleWorldModel::NewInstance);
	info->setCategory("Agents");
	info->setDescriptionHelp("World model of a rule-based agent, with named fields that keep numbers, texts or objects.");
	return info;
}

ModelDataDefinition* RuleWorldModel::LoadInstance(Model* model, PersistenceRecord* fields) {
	RuleWorldModel* worldModel = new RuleWorldModel(model);
	worldModel->_loadInstance(fields);
	return worldModel;
}

ModelDataDefinition* RuleWorldModel::NewInstance(Model* model, std::string name) {
	return new RuleWorldModel(model, name);
}

void RuleWorldModel::setInitialValue(const std::string& field, double value) {
	_initialValues.set(field, value);
	_fields.set(field, value);
}

void RuleWorldModel::setInitialValue(const std::string& field, const std::string& value) {
	_initialValues.set(field, value);
	_fields.set(field, value);
}

void RuleWorldModel::setInitialValues(const std::string& text) {
	_initialValues.clear();
	// Clauses end at semicolons outside double quotes.
	std::vector<std::string> clauses(1);
	bool quoted = false;
	for (char c : text) {
		if (c == '"') {
			quoted = !quoted;
		}
		if (c == ';' && !quoted) {
			clauses.emplace_back();
		} else {
			clauses.back() += c;
		}
	}
	for (const std::string& clause : clauses) {
		const std::size_t equals = clause.find('=');
		if (equals == std::string::npos) {
			continue;
		}
		const std::string field = Util::Trim(clause.substr(0, equals));
		const std::string value = Util::Trim(clause.substr(equals + 1));
		double number = 0.0;
		const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), number);
		if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
			_initialValues.set(field, value.substr(1, value.size() - 2));
		} else if (error == std::errc() && end == value.data() + value.size()) {
			_initialValues.set(field, number);
		} else {
			_initialValues.set(field, value);
		}
	}
	reset();
}

std::string RuleWorldModel::getInitialValues() const {
	return _initialValues.show();
}

const rule::Fields& RuleWorldModel::getInitialFields() const {
	return _initialValues;
}

rule::Fields& RuleWorldModel::getFields() {
	return _fields;
}

const rule::Fields& RuleWorldModel::getFields() const {
	return _fields;
}

void RuleWorldModel::reset() {
	_fields = _initialValues;
}

std::string RuleWorldModel::show() {
	return _fields.show();
}

bool RuleWorldModel::_loadInstance(PersistenceRecord* fields) {
	bool res = AgentWorldModel::_loadInstance(fields);
	if (res) {
		setInitialValues(fields->loadField("initialValues", std::string("")));
	}
	return res;
}

void RuleWorldModel::_saveInstance(PersistenceRecord* fields, bool saveDefaultValues) {
	AgentWorldModel::_saveInstance(fields, saveDefaultValues);
	fields->saveField("initialValues", getInitialValues(), std::string(""), saveDefaultValues);
}
