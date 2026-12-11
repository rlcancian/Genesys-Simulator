#include "plugins/data/BiochemicalSimulation/BioNetwork.h"

#include <algorithm>
#include <cctype>
#include <functional>
#include <iomanip>
#include <map>
#include <sstream>

#include "plugins/data/BiochemicalSimulation/BioReaction.h"
#include "plugins/data/BiochemicalSimulation/BioParameter.h"
#include "plugins/data/BiochemicalSimulation/BioSpecies.h"
#include "kernel/simulator/Event.h"
#include "../../../kernel/simulator/model/Model.h"
#include "../../../kernel/simulator/model/ModelDataManager.h"
#include "tools/Biochemical/BioKineticLawExpression.h"
#include "tools/Biochemical/MassActionOdeSystem.h"
#include "tools/Continuous/RungeKutta4OdeSolver.h"

using namespace GenesysKernel;

#ifdef PLUGINCONNECT_DYNAMIC

extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &BioNetwork::GetPluginInformation;
}
#endif

namespace {

constexpr const char* kNetworkSpeciesAttachmentPrefix = "Species";
constexpr const char* kNetworkReactionAttachmentPrefix = "Reaction";
constexpr const char* kNetworkParameterAttachmentPrefix = "Parameter";

std::string jsonEscape(const std::string& value) {
	std::string escaped;
	for (char ch : value) {
		switch (ch) {
			case '\\':
				escaped += "\\\\";
				break;
			case '"':
				escaped += "\\\"";
				break;
			case '\n':
				escaped += "\\n";
				break;
			case '\r':
				escaped += "\\r";
				break;
			case '\t':
				escaped += "\\t";
				break;
			default:
				escaped += ch;
				break;
		}
	}
	return escaped;
}

std::string formatDouble(double value) {
	std::ostringstream out;
	out << std::setprecision(15) << value;
	return out.str();
}

bool isSupportedKineticLawFunction(const std::string& name) {
	return name == "abs" || name == "exp" || name == "log" || name == "sqrt" ||
	       name == "min" || name == "max" || name == "pow";
}

void collectKineticLawIdentifiers(const std::string& expression, std::vector<std::string>* identifiers) {
	if (identifiers == nullptr) {
		return;
	}
	for (size_t i = 0; i < expression.size();) {
		const unsigned char ch = static_cast<unsigned char>(expression[i]);
		if (std::isalpha(ch) == 0 && expression[i] != '_') {
			++i;
			continue;
		}
		const size_t start = i++;
		while (i < expression.size()) {
			const unsigned char current = static_cast<unsigned char>(expression[i]);
			if (std::isalnum(current) == 0 && expression[i] != '_' && expression[i] != '.') {
				break;
			}
			++i;
		}
		const std::string identifier = expression.substr(start, i - start);
		if (isSupportedKineticLawFunction(identifier) ||
		    std::find(identifiers->begin(), identifiers->end(), identifier) != identifiers->end()) {
			continue;
		}
		identifiers->push_back(identifier);
	}
}

std::vector<std::pair<std::string, double>> collectParameterValues(ModelDataManager* dataManager) {
	std::vector<std::pair<std::string, double>> parameterValues;
	List<ModelDataDefinition*>* list = dataManager->getDataDefinitionList(Util::TypeOf<BioParameter>());
	for (ModelDataDefinition* definition : *list->list()) {
		auto* parameter = dynamic_cast<BioParameter*>(definition);
		if (parameter != nullptr) {
			parameterValues.push_back({parameter->getName(), parameter->getValue()});
		}
	}
	return parameterValues;
}

bool reactionHasParticipantSpecies(const BioReaction* reaction, const std::string& speciesName) {
	for (const BioReaction::StoichiometricTerm& term : reaction->getReactants()) {
		if (term.speciesName == speciesName) {
			return true;
		}
	}
	for (const BioReaction::StoichiometricTerm& term : reaction->getProducts()) {
		if (term.speciesName == speciesName) {
			return true;
		}
	}
	for (const std::string& modifierName : reaction->getModifiers()) {
		if (modifierName == speciesName) {
			return true;
		}
	}
	return false;
}

bool hasParameterValue(const std::vector<std::pair<std::string, double>>& parameterValues, const std::string& parameterName) {
	for (const auto& parameter : parameterValues) {
		if (parameter.first == parameterName) {
			return true;
		}
	}
	return false;
}

bool validateKineticLawInNetwork(
		const std::string& expression,
		const std::string& label,
		const std::vector<BioSpecies*>& species,
		const std::map<std::string, unsigned int>& indexes,
		const MassActionOdeSystem::Reaction& odeReaction,
		const BioReaction* reaction,
		const std::string& networkName,
		std::string& errorMessage) {
	if (expression.empty()) {
		return true;
	}
	BioKineticLawExpression evaluator;
	double initialRate = 0.0;
	std::string kineticLawError;
	std::string nonParticipantSpecies;
	const bool ok = evaluator.evaluate(expression,
			[&species, &indexes, &odeReaction, reaction, &nonParticipantSpecies](const std::string& symbolName, double& value) {
				auto speciesIt = indexes.find(symbolName);
				if (speciesIt != indexes.end()) {
					if (!reactionHasParticipantSpecies(reaction, symbolName)) {
						nonParticipantSpecies = symbolName;
						return false;
					}
					value = species[speciesIt->second]->getAmount();
					return true;
				}
				for (const auto& parameter : odeReaction.parameters) {
					if (parameter.first == symbolName) {
						value = parameter.second;
						return true;
					}
				}
				return false;
			},
			initialRate, kineticLawError);
	if (!ok) {
		if (!nonParticipantSpecies.empty()) {
			errorMessage += "BioReaction \"" + reaction->getName() + "\" " + label + " references BioSpecies \"" + nonParticipantSpecies + "\" that is not a reactant, product, or modifier in BioNetwork \"" + networkName + "\". ";
			return false;
		}
		errorMessage += "BioReaction \"" + reaction->getName() + "\" has invalid " + label + " \"" + expression + "\" in BioNetwork \"" + networkName + "\": " + kineticLawError + " ";
		return false;
	}
	if (initialRate < 0.0) {
		errorMessage += "BioReaction \"" + reaction->getName() + "\" " + label + " must evaluate to a non-negative rate. ";
		return false;
	}
	return true;
}

} // namespace

ModelDataDefinition* BioNetwork::NewInstance(Model* model, std::string name) {
	return new BioNetwork(model, name);
}

BioNetwork::BioNetwork(Model* model, std::string name) : ModelDataDefinition(model, Util::TypeOf<BioNetwork>(), name) {
	auto* propStartTime = new SimulationControlDouble(
			std::bind(&BioNetwork::getStartTime, this), std::bind(&BioNetwork::setStartTime, this, std::placeholders::_1),
			Util::TypeOf<BioNetwork>(), getName(), "StartTime", "");
	auto* propStopTime = new SimulationControlDouble(
			std::bind(&BioNetwork::getStopTime, this), std::bind(&BioNetwork::setStopTime, this, std::placeholders::_1),
			Util::TypeOf<BioNetwork>(), getName(), "StopTime", "");
	auto* propStepSize = new SimulationControlDouble(
			std::bind(&BioNetwork::getStepSize, this), std::bind(&BioNetwork::setStepSize, this, std::placeholders::_1),
			Util::TypeOf<BioNetwork>(), getName(), "StepSize", "");
	auto* propCurrentTime = new SimulationControlDouble(
			std::bind(&BioNetwork::getCurrentTime, this), std::bind(&BioNetwork::setCurrentTime, this, std::placeholders::_1),
			Util::TypeOf<BioNetwork>(), getName(), "CurrentTime", "");
	auto* propAutoSchedule = new SimulationControlGeneric<bool>(
			std::bind(&BioNetwork::getAutoSchedule, this), std::bind(&BioNetwork::setAutoSchedule, this, std::placeholders::_1),
			Util::TypeOf<BioNetwork>(), getName(), "AutoSchedule", "");
	auto* propLastStatus = new SimulationControlGeneric<std::string>(
			std::bind(&BioNetwork::getLastStatus, this), std::bind(&BioNetwork::setLastStatus, this, std::placeholders::_1),
			Util::TypeOf<BioNetwork>(), getName(), "LastStatus", "");
	auto* propLastErrorMessage = new SimulationControlGeneric<std::string>(
			std::bind(&BioNetwork::getLastErrorMessage, this), std::bind(&BioNetwork::setLastErrorMessage, this, std::placeholders::_1),
			Util::TypeOf<BioNetwork>(), getName(), "LastErrorMessage", "");
	auto* propLastResponsePayload = new SimulationControlGeneric<std::string>(
			std::bind(&BioNetwork::getLastResponsePayload, this), std::bind(&BioNetwork::setLastResponsePayload, this, std::placeholders::_1),
			Util::TypeOf<BioNetwork>(), getName(), "LastResponsePayload", "");

	_parentModel->getControls()->insert(propStartTime);
	_parentModel->getControls()->insert(propStopTime);
	_parentModel->getControls()->insert(propStepSize);
	_parentModel->getControls()->insert(propCurrentTime);
	_parentModel->getControls()->insert(propAutoSchedule);
	_parentModel->getControls()->insert(propLastStatus);
	_parentModel->getControls()->insert(propLastErrorMessage);
	_parentModel->getControls()->insert(propLastResponsePayload);

	_addSimulationControl(propStartTime);
	_addSimulationControl(propStopTime);
	_addSimulationControl(propStepSize);
	_addSimulationControl(propCurrentTime);
	_addSimulationControl(propAutoSchedule);
	_addSimulationControl(propLastStatus);
	_addSimulationControl(propLastErrorMessage);
	_addSimulationControl(propLastResponsePayload);
}

GenesysKernel::PluginInformation* BioNetwork::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<BioNetwork>(), &BioNetwork::LoadInstance, &BioNetwork::NewInstance);
	info->setCategory("Biologic/Biochemical");
	info->setDescriptionHelp("Native biochemical network runner. It advances BioSpecies and BioReaction data definitions with mass-action kinetics using a fixed-step RK4 solver, optionally constrained to explicit network membership.");
	return info;
}

ModelDataDefinition* BioNetwork::LoadInstance(Model* model, PersistenceRecord *fields) {
	BioNetwork* newElement = new BioNetwork(model);
	try {
		newElement->_loadInstance(fields);
	} catch (const std::exception& e) {
		newElement->traceError("Failed to load BioNetwork instance: " + std::string(e.what()));
	}
	return newElement;
}

std::string BioNetwork::show() {
	return ModelDataDefinition::show() +
			",startTime=" + Util::StrTruncIfInt(std::to_string(_startTime)) +
			",stopTime=" + Util::StrTruncIfInt(std::to_string(_stopTime)) +
			",stepSize=" + Util::StrTruncIfInt(std::to_string(_stepSize)) +
			",currentTime=" + Util::StrTruncIfInt(std::to_string(_currentTime)) +
			",autoSchedule=" + std::to_string(_autoSchedule ? 1 : 0) +
			",species=" + std::to_string(_speciesNames.size()) +
			",reactions=" + std::to_string(_reactionNames.size()) +
			",lastStatus=\"" + _lastStatus + "\"" +
			",lastResponsePayloadSize=" + std::to_string(_lastResponsePayload.size());
}

bool BioNetwork::_loadInstance(PersistenceRecord *fields) {
	bool res = ModelDataDefinition::_loadInstance(fields);
	if (res) {
		_startTime = fields->loadField("startTime", DEFAULT.startTime);
		_stopTime = fields->loadField("stopTime", DEFAULT.stopTime);
		_stepSize = fields->loadField("stepSize", DEFAULT.stepSize);
		_currentTime = fields->loadField("currentTime", _startTime);
		_autoSchedule = fields->loadField("autoSchedule", DEFAULT.autoSchedule ? 1u : 0u) != 0u;
		_lastStatus = fields->loadField("lastStatus", DEFAULT.lastStatus);
		_lastErrorMessage = fields->loadField("lastErrorMessage", DEFAULT.lastErrorMessage);
		_lastResponsePayload = fields->loadField("lastResponsePayload", DEFAULT.lastResponsePayload);
		_speciesNames.clear();
		const unsigned int speciesCount = fields->loadField("species", 0u);
		for (unsigned int i = 0; i < speciesCount; ++i) {
			_speciesNames.push_back(fields->loadField("speciesName" + Util::StrIndex(i), ""));
		}
		_reactionNames.clear();
		const unsigned int reactionCount = fields->loadField("reactions", 0u);
		for (unsigned int i = 0; i < reactionCount; ++i) {
			_reactionNames.push_back(fields->loadField("reactionName" + Util::StrIndex(i), ""));
		}
	}
	return res;
}

void BioNetwork::_saveInstance(PersistenceRecord *fields, bool saveDefaultValues) {
	ModelDataDefinition::_saveInstance(fields, saveDefaultValues);
	fields->saveField("startTime", _startTime, DEFAULT.startTime, saveDefaultValues);
	fields->saveField("stopTime", _stopTime, DEFAULT.stopTime, saveDefaultValues);
	fields->saveField("stepSize", _stepSize, DEFAULT.stepSize, saveDefaultValues);
	fields->saveField("currentTime", _currentTime, DEFAULT.currentTime, saveDefaultValues);
	fields->saveField("autoSchedule", _autoSchedule ? 1u : 0u, DEFAULT.autoSchedule ? 1u : 0u, saveDefaultValues);
	fields->saveField("lastStatus", _lastStatus, DEFAULT.lastStatus, saveDefaultValues);
	fields->saveField("lastErrorMessage", _lastErrorMessage, DEFAULT.lastErrorMessage, saveDefaultValues);
	fields->saveField("lastResponsePayload", _lastResponsePayload, DEFAULT.lastResponsePayload, saveDefaultValues);
	fields->saveField("species", static_cast<unsigned int>(_speciesNames.size()), 0u, saveDefaultValues);
	for (unsigned int i = 0; i < _speciesNames.size(); ++i) {
		fields->saveField("speciesName" + Util::StrIndex(i), _speciesNames[i], "", saveDefaultValues);
	}
	fields->saveField("reactions", static_cast<unsigned int>(_reactionNames.size()), 0u, saveDefaultValues);
	for (unsigned int i = 0; i < _reactionNames.size(); ++i) {
		fields->saveField("reactionName" + Util::StrIndex(i), _reactionNames[i], "", saveDefaultValues);
	}
}

void BioNetwork::_createEditableDataDefinitions() {
	auto removeAttachedDataWithPrefix = [this](const std::string& prefix) {
		std::vector<std::string> keysToRemove;
		for (const auto& attachedEntry : *getAttachedData()) {
			if (attachedEntry.first.rfind(prefix, 0) == 0) {
				keysToRemove.push_back(attachedEntry.first);
			}
		}
		for (const std::string& key : keysToRemove) {
			_optionalEditableDataDefinitionRemove(key);
		}
	};

	removeAttachedDataWithPrefix(kNetworkSpeciesAttachmentPrefix);
	removeAttachedDataWithPrefix(kNetworkReactionAttachmentPrefix);
	removeAttachedDataWithPrefix(kNetworkParameterAttachmentPrefix);

	if (_parentModel == nullptr || _parentModel->getDataManager() == nullptr) {
		return;
	}

	ModelDataManager* dataManager = _parentModel->getDataManager();
	for (unsigned int i = 0; i < _speciesNames.size(); ++i) {
		auto* species = dynamic_cast<BioSpecies*>(dataManager->getDataDefinition(Util::TypeOf<BioSpecies>(), _speciesNames[i]));
		_optionalEditableDataDefinitionInsert(std::string(kNetworkSpeciesAttachmentPrefix) + Util::StrIndex(i), species);
	}

	std::vector<std::string> parameterNames;
	for (unsigned int i = 0; i < _reactionNames.size(); ++i) {
		auto* reaction = dynamic_cast<BioReaction*>(dataManager->getDataDefinition(Util::TypeOf<BioReaction>(), _reactionNames[i]));
		_optionalEditableDataDefinitionInsert(std::string(kNetworkReactionAttachmentPrefix) + Util::StrIndex(i), reaction);
		if (reaction == nullptr) {
			continue;
		}
		if (!reaction->getRateConstantParameterName().empty()) {
			parameterNames.push_back(reaction->getRateConstantParameterName());
		}
		if (!reaction->getReverseRateConstantParameterName().empty()) {
			parameterNames.push_back(reaction->getReverseRateConstantParameterName());
		}
		collectKineticLawIdentifiers(reaction->getKineticLawExpression(), &parameterNames);
		collectKineticLawIdentifiers(reaction->getReverseKineticLawExpression(), &parameterNames);
	}

	unsigned int parameterIndex = 0;
	for (const std::string& parameterName : parameterNames) {
		auto* parameter = dynamic_cast<BioParameter*>(dataManager->getDataDefinition(Util::TypeOf<BioParameter>(), parameterName));
		if (parameter == nullptr) {
			continue;
		}
		_optionalEditableDataDefinitionInsert(
				std::string(kNetworkParameterAttachmentPrefix) + Util::StrIndex(parameterIndex++), parameter);
	}
}

bool BioNetwork::_check(std::string& errorMessage) {
	bool resultAll = true;
	if (getName().empty()) {
		errorMessage += "BioNetwork must define a non-empty name. ";
		resultAll = false;
	}
	if (_stepSize <= 0.0) {
		errorMessage += "BioNetwork \"" + getName() + "\" must define stepSize > 0. ";
		resultAll = false;
	}
	if (_stopTime < _startTime) {
		errorMessage += "BioNetwork \"" + getName() + "\" must define stopTime >= startTime. ";
		resultAll = false;
	}

	std::vector<BioSpecies*> species;
	std::vector<BioReaction*> reactions;
	resultAll = collectSpecies(species, errorMessage) && resultAll;
	resultAll = collectReactions(reactions, errorMessage) && resultAll;
	return resultAll;
}

void BioNetwork::_initBetweenReplications() {
	_currentTime = _startTime;
	_lastStatus = "Idle";
	_lastErrorMessage.clear();
	_lastResponsePayload.clear();
	_lastSimulationResult.clear();
	if (_autoSchedule) {
		scheduleNextInternalEvent();
	}
}

bool BioNetwork::simulate(std::string& errorMessage) {
	return simulate(_startTime, _stopTime, _stepSize, errorMessage);
}

bool BioNetwork::simulate(double startTime, double stopTime, double stepSize, std::string& errorMessage) {
	_startTime = startTime;
	_stopTime = stopTime;
	_stepSize = stepSize;
	_currentTime = _startTime;
	_lastStatus = "Running";
	_lastErrorMessage.clear();
	_lastResponsePayload.clear();
	_lastSimulationResult.clear();

	if (!_check(errorMessage)) {
		_lastStatus = "Failed";
		_lastErrorMessage = errorMessage;
		return false;
	}

	while (_currentTime < _stopTime) {
		if (!advanceOneStep(errorMessage)) {
			return false;
		}
	}
	_lastStatus = "Completed";
	return true;
}

bool BioNetwork::advanceOneStep(std::string& errorMessage) {
	errorMessage.clear();
	if (_stepSize <= 0.0) {
		_lastStatus = "Failed";
		_lastErrorMessage = "BioNetwork \"" + getName() + "\" must define stepSize > 0.";
		errorMessage = _lastErrorMessage;
		return false;
	}
	if (_currentTime >= _stopTime) {
		_lastStatus = "Completed";
		return true;
	}

	std::vector<BioSpecies*> species;
	std::vector<BioReaction*> reactions;
	if (!collectSpecies(species, errorMessage) || !collectReactions(reactions, errorMessage)) {
		_lastStatus = "Failed";
		_lastErrorMessage = errorMessage;
		return false;
	}
	if (_lastSimulationResult.empty()) {
		configureSimulationResult(species);
		appendSimulationResultSample(species);
	}

	MassActionOdeSystem system;
	if (!buildSystem(species, reactions, &system, errorMessage)) {
		_lastStatus = "Failed";
		_lastErrorMessage = errorMessage;
		return false;
	}

	const double dt = std::min(_stepSize, _stopTime - _currentTime);
	std::vector<double> y0(species.size(), 0.0);
	std::vector<double> y1(species.size(), 0.0);
	for (unsigned int i = 0; i < species.size(); ++i) {
		y0[i] = species[i]->getAmount();
	}

	RungeKutta4OdeSolver solver;
	if (!solver.advance(system, _currentTime, dt, y0.data(), y1.data())) {
		_lastStatus = "Failed";
		_lastErrorMessage = "BioNetwork \"" + getName() + "\" failed to advance the ODE system.";
		errorMessage = _lastErrorMessage;
		return false;
	}

	for (unsigned int i = 0; i < species.size(); ++i) {
		if (!species[i]->isBoundaryCondition() && !species[i]->isConstant()) {
			species[i]->setAmount(std::max(0.0, y1[i]));
		}
	}
	_currentTime += dt;
	_lastStatus = _currentTime >= _stopTime ? "Completed" : "Running";
	appendSimulationResultSample(species);
	updatePayload(species);
	return true;
}

bool BioNetwork::collectSpecies(std::vector<BioSpecies*>& species, std::string& errorMessage) const {
	species.clear();
	bool resultAll = true;
	if (_speciesNames.empty()) {
		List<ModelDataDefinition*>* list = _parentModel->getDataManager()->getDataDefinitionList(Util::TypeOf<BioSpecies>());
		for (ModelDataDefinition* definition : *list->list()) {
			auto* bioSpecies = dynamic_cast<BioSpecies*>(definition);
			if (bioSpecies != nullptr) {
				species.push_back(bioSpecies);
			}
		}
	} else {
		for (const std::string& speciesName : _speciesNames) {
			if (speciesName.empty()) {
				errorMessage += "BioNetwork \"" + getName() + "\" has an empty BioSpecies reference. ";
				resultAll = false;
				continue;
			}
			ModelDataDefinition* definition = _parentModel->getDataManager()->getDataDefinition(Util::TypeOf<BioSpecies>(), speciesName);
			auto* bioSpecies = dynamic_cast<BioSpecies*>(definition);
			if (bioSpecies == nullptr) {
				errorMessage += "BioNetwork \"" + getName() + "\" references missing BioSpecies \"" + speciesName + "\". ";
				resultAll = false;
				continue;
			}
			species.push_back(bioSpecies);
		}
	}
	if (species.empty()) {
		errorMessage += "BioNetwork \"" + getName() + "\" requires at least one BioSpecies. ";
		return false;
	}
	return resultAll;
}

bool BioNetwork::collectReactions(std::vector<BioReaction*>& reactions, std::string& errorMessage) const {
	reactions.clear();
	bool resultAll = true;
	if (_reactionNames.empty()) {
		List<ModelDataDefinition*>* list = _parentModel->getDataManager()->getDataDefinitionList(Util::TypeOf<BioReaction>());
		for (ModelDataDefinition* definition : *list->list()) {
			auto* reaction = dynamic_cast<BioReaction*>(definition);
			if (reaction != nullptr) {
				reactions.push_back(reaction);
			}
		}
	} else {
		for (const std::string& reactionName : _reactionNames) {
			if (reactionName.empty()) {
				errorMessage += "BioNetwork \"" + getName() + "\" has an empty BioReaction reference. ";
				resultAll = false;
				continue;
			}
			ModelDataDefinition* definition = _parentModel->getDataManager()->getDataDefinition(Util::TypeOf<BioReaction>(), reactionName);
			auto* reaction = dynamic_cast<BioReaction*>(definition);
			if (reaction == nullptr) {
				errorMessage += "BioNetwork \"" + getName() + "\" references missing BioReaction \"" + reactionName + "\". ";
				resultAll = false;
				continue;
			}
			reactions.push_back(reaction);
		}
	}
	if (reactions.empty()) {
		errorMessage += "BioNetwork \"" + getName() + "\" requires at least one BioReaction. ";
		return false;
	}
	return resultAll;
}

bool BioNetwork::buildSystem(const std::vector<BioSpecies*>& species, const std::vector<BioReaction*>& reactions, MassActionOdeSystem* system, std::string& errorMessage) const {
	if (system == nullptr) {
		errorMessage += "BioNetwork \"" + getName() + "\" received a null ODE system. ";
		return false;
	}

	std::vector<MassActionOdeSystem::Species> odeSpecies;
	std::map<std::string, unsigned int> indexes;
	for (unsigned int i = 0; i < species.size(); ++i) {
		odeSpecies.push_back({
				species[i]->getName(),
				species[i]->getAmount(),
				species[i]->isBoundaryCondition(),
				species[i]->isConstant()
		});
		indexes[species[i]->getName()] = i;
	}

	std::vector<MassActionOdeSystem::Reaction> odeReactions;
	std::vector<std::pair<std::string, double>> parameterValues = collectParameterValues(_parentModel->getDataManager());
	for (BioReaction* reaction : reactions) {
		MassActionOdeSystem::Reaction odeReaction;
		odeReaction.name = reaction->getName();
		odeReaction.kineticLawExpression = reaction->getKineticLawExpression();
		odeReaction.reverseKineticLawExpression = reaction->getReverseKineticLawExpression();
		odeReaction.parameters = parameterValues;
		odeReaction.reversible = reaction->isReversible();
		if (odeReaction.kineticLawExpression.empty()) {
			if (!reaction->getRateConstantParameterName().empty() && !hasParameterValue(parameterValues, reaction->getRateConstantParameterName())) {
				errorMessage += "BioReaction \"" + reaction->getName() + "\" references missing BioParameter \"" + reaction->getRateConstantParameterName() + "\". ";
				return false;
			}
			const double rateConstant = reaction->resolveRateConstant();
			if (rateConstant < 0.0) {
				errorMessage += "BioReaction \"" + reaction->getName() + "\" must resolve to a non-negative rate constant. ";
				return false;
			}
			odeReaction.rateConstant = rateConstant;
		}
		if (odeReaction.reversible) {
			if (odeReaction.reverseKineticLawExpression.empty()) {
				if (!reaction->getReverseRateConstantParameterName().empty() && !hasParameterValue(parameterValues, reaction->getReverseRateConstantParameterName())) {
					errorMessage += "BioReaction \"" + reaction->getName() + "\" references missing reverse BioParameter \"" + reaction->getReverseRateConstantParameterName() + "\". ";
					return false;
				}
				const double reverseRateConstant = reaction->resolveReverseRateConstant();
				if (reverseRateConstant < 0.0) {
					errorMessage += "BioReaction \"" + reaction->getName() + "\" must resolve to a non-negative reverse rate constant. ";
					return false;
				}
				odeReaction.reverseRateConstant = reverseRateConstant;
			}
		}

		for (const BioReaction::StoichiometricTerm& term : reaction->getReactants()) {
			auto it = indexes.find(term.speciesName);
			if (it == indexes.end()) {
				errorMessage += "BioReaction \"" + reaction->getName() + "\" references missing reactant BioSpecies \"" + term.speciesName + "\". ";
				return false;
			}
			odeReaction.reactants.push_back({it->second, term.stoichiometry});
		}
		for (const BioReaction::StoichiometricTerm& term : reaction->getProducts()) {
			auto it = indexes.find(term.speciesName);
			if (it == indexes.end()) {
				errorMessage += "BioReaction \"" + reaction->getName() + "\" references missing product BioSpecies \"" + term.speciesName + "\". ";
				return false;
			}
			odeReaction.products.push_back({it->second, term.stoichiometry});
		}
		for (const std::string& modifierName : reaction->getModifiers()) {
			if (indexes.find(modifierName) == indexes.end()) {
				errorMessage += "BioReaction \"" + reaction->getName() + "\" references missing modifier BioSpecies \"" + modifierName + "\" in BioNetwork \"" + getName() + "\". ";
				return false;
			}
		}
		if (!validateKineticLawInNetwork(odeReaction.kineticLawExpression, "kineticLawExpression", species, indexes, odeReaction, reaction, getName(), errorMessage)) {
			return false;
		}
		if (odeReaction.reversible && !validateKineticLawInNetwork(odeReaction.reverseKineticLawExpression, "reverseKineticLawExpression", species, indexes, odeReaction, reaction, getName(), errorMessage)) {
			return false;
		}
		odeReactions.push_back(odeReaction);
	}

	*system = MassActionOdeSystem(odeSpecies, odeReactions);
	return true;
}

void BioNetwork::updatePayload(const std::vector<BioSpecies*>& species) {
	std::string payload = "{\"status\":\"" + jsonEscape(_lastStatus) + "\"" +
			",\"time\":" + formatDouble(_currentTime) +
			",\"species\":{";
	for (const BioSpecies* bioSpecies : species) {
		payload += "\"" + jsonEscape(bioSpecies->getName()) + "\":" + formatDouble(bioSpecies->getAmount()) + ",";
	}
	if (!species.empty()) {
		payload.pop_back();
	}
	payload += "}}";
	_lastResponsePayload = payload;
}

void BioNetwork::configureSimulationResult(const std::vector<BioSpecies*>& species) {
	std::vector<std::string> speciesNames;
	speciesNames.reserve(species.size());
	for (const BioSpecies* bioSpecies : species) {
		speciesNames.push_back(bioSpecies->getName());
	}
	_lastSimulationResult.configure(getName(), _startTime, _stopTime, _stepSize, speciesNames);
}

void BioNetwork::appendSimulationResultSample(const std::vector<BioSpecies*>& species) {
	std::vector<BioSimulationSpeciesAmount> amounts;
	amounts.reserve(species.size());
	for (const BioSpecies* bioSpecies : species) {
		amounts.push_back({bioSpecies->getName(), bioSpecies->getAmount()});
	}
	_lastSimulationResult.appendSample(_currentTime, amounts);
}

void BioNetwork::handleInternalEvent(void*) {
	std::string errorMessage;
	if (advanceOneStep(errorMessage) && _autoSchedule && _currentTime < _stopTime) {
		scheduleNextInternalEvent();
	}
}

void BioNetwork::scheduleNextInternalEvent() {
	if (_stepSize <= 0.0 || _currentTime >= _stopTime) {
		return;
	}
	const double eventTime = std::min(_currentTime + _stepSize, _stopTime);
	auto* event = new InternalEvent(eventTime, "BioNetworkStep");
	event->setEventHandler(this, &BioNetwork::handleInternalEvent, nullptr);
	_parentModel->getFutureEvents()->insert(event);
}

void BioNetwork::setStartTime(double startTime) {
	_startTime = startTime;
}

double BioNetwork::getStartTime() const {
	return _startTime;
}

void BioNetwork::setStopTime(double stopTime) {
	_stopTime = stopTime;
}

double BioNetwork::getStopTime() const {
	return _stopTime;
}

void BioNetwork::setStepSize(double stepSize) {
	_stepSize = stepSize;
}

double BioNetwork::getStepSize() const {
	return _stepSize;
}

void BioNetwork::setCurrentTime(double currentTime) {
	_currentTime = currentTime;
}

double BioNetwork::getCurrentTime() const {
	return _currentTime;
}

void BioNetwork::setAutoSchedule(bool autoSchedule) {
	_autoSchedule = autoSchedule;
}

bool BioNetwork::getAutoSchedule() const {
	return _autoSchedule;
}

void BioNetwork::setLastStatus(std::string lastStatus) {
	_lastStatus = lastStatus;
}

std::string BioNetwork::getLastStatus() const {
	return _lastStatus;
}

void BioNetwork::setLastErrorMessage(std::string lastErrorMessage) {
	_lastErrorMessage = lastErrorMessage;
}

std::string BioNetwork::getLastErrorMessage() const {
	return _lastErrorMessage;
}

void BioNetwork::setLastResponsePayload(std::string lastResponsePayload) {
	_lastResponsePayload = lastResponsePayload;
}

std::string BioNetwork::getLastResponsePayload() const {
	return _lastResponsePayload;
}

void BioNetwork::addSpecies(std::string speciesName) {
	_speciesNames.push_back(speciesName);
}

void BioNetwork::addReaction(std::string reactionName) {
	_reactionNames.push_back(reactionName);
}

void BioNetwork::clearSpecies() {
	_speciesNames.clear();
}

void BioNetwork::clearReactions() {
	_reactionNames.clear();
}

const std::vector<std::string>& BioNetwork::getSpeciesNames() const {
	return _speciesNames;
}

const std::vector<std::string>& BioNetwork::getReactionNames() const {
	return _reactionNames;
}

const BioSimulationResult& BioNetwork::getLastSimulationResult() const {
	return _lastSimulationResult;
}

bool BioNetwork::getSpeciesTimeCourseDataset(const std::string& speciesName, SimulationResultsDataset* dataset,
                                             std::string* errorMessage) const {
	return _lastSimulationResult.toDataset(speciesName, dataset, errorMessage);
}

bool BioNetwork::buildOdeSystemForAnalysis(MassActionOdeSystem* system, std::string& errorMessage) const {
	std::vector<BioSpecies*> species;
	std::vector<BioReaction*> reactions;
	if (!collectSpecies(species, errorMessage) || !collectReactions(reactions, errorMessage)) {
		return false;
	}
	return buildSystem(species, reactions, system, errorMessage);
}

bool BioNetwork::getStoichiometryMatrix(BioStoichiometryMatrix* matrix, std::string* errorMessage) const {
	if (matrix == nullptr) {
		if (errorMessage != nullptr) {
			*errorMessage = "Invalid stoichiometry matrix output parameter.";
		}
		return false;
	}

	std::string localError;
	MassActionOdeSystem system;
	if (!buildOdeSystemForAnalysis(&system, localError)) {
		if (errorMessage != nullptr) {
			*errorMessage = localError;
		}
		return false;
	}
	*matrix = BioSimulationAnalysis::buildStoichiometryMatrix(system);
	return true;
}

bool BioNetwork::getReactionRateTimeCourse(BioReactionRateTimeCourse* timeCourse, std::string* errorMessage) const {
	if (_lastSimulationResult.empty()) {
		if (errorMessage != nullptr) {
			*errorMessage = "BioNetwork \"" + getName() + "\" has no simulation result.";
		}
		return false;
	}

	std::string localError;
	MassActionOdeSystem system;
	if (!buildOdeSystemForAnalysis(&system, localError)) {
		if (errorMessage != nullptr) {
			*errorMessage = localError;
		}
		return false;
	}
	return BioSimulationAnalysis::buildReactionRateTimeCourse(system, _lastSimulationResult, timeCourse, errorMessage);
}

bool BioNetwork::checkLastSampleSteadyState(double tolerance, BioSteadyStateCheck* check, std::string* errorMessage) const {
	if (_lastSimulationResult.empty()) {
		if (errorMessage != nullptr) {
			*errorMessage = "BioNetwork \"" + getName() + "\" has no simulation result.";
		}
		return false;
	}

	std::string localError;
	MassActionOdeSystem system;
	if (!buildOdeSystemForAnalysis(&system, localError)) {
		if (errorMessage != nullptr) {
			*errorMessage = localError;
		}
		return false;
	}
	return BioSimulationAnalysis::checkSteadyState(system, _lastSimulationResult.getSamples().back(), tolerance, check, errorMessage);
}

bool BioNetwork::scanLocalParameterSensitivity(double relativeStep, double absoluteStep, BioSensitivityScan* scan,
                                               std::string* errorMessage) const {
	if (_lastSimulationResult.empty()) {
		if (errorMessage != nullptr) {
			*errorMessage = "BioNetwork \"" + getName() + "\" has no simulation result.";
		}
		return false;
	}

	std::string localError;
	MassActionOdeSystem system;
	if (!buildOdeSystemForAnalysis(&system, localError)) {
		if (errorMessage != nullptr) {
			*errorMessage = localError;
		}
		return false;
	}
	return BioSimulationAnalysis::scanLocalParameterSensitivity(system, _lastSimulationResult.getSamples().back(),
			relativeStep, absoluteStep, scan, errorMessage);
}

// void BioNetwork::_createInternalStatisticReporters() { }

// void BioNetwork::_createEditableDataDefinitions() { }

// void BioNetwork::_createAttachedAttributes() { }
