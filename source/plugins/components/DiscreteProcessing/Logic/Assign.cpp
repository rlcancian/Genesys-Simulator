/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   Assign.cpp
 * Author: rafael.luiz.cancian
 *
 * Created on 31 de Agosto de 2018, 10:10
 */

#include "plugins/components/DiscreteProcessing/Logic/Assign.h"
#include <string>
#include <algorithm>
#include <cctype>
#include "../../../../kernel/simulator/model/Model.h"
#include "../../../../kernel/simulator/essentialPlugins/Attribute.h"
#include "kernel/simulator/Simulator.h"
#include "../../../data/DiscreteProcessing/Logic/Variable.h"
#include "plugins/data/DiscreteProcessing/Allocation/Resource.h"

using namespace GenesysKernel;

using namespace Plugins;

namespace {
std::string _trimCopy(std::string value) {
	value.erase(value.begin(), std::find_if(value.begin(), value.end(), [](unsigned char ch) { return !std::isspace(ch); }));
	value.erase(std::find_if(value.rbegin(), value.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), value.end());
	return value;
}
}

#ifdef PLUGINCONNECT_DYNAMIC

extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &Assign::GetPluginInformation;
}
#endif

ModelDataDefinition* Assign::NewInstance(Model* model, std::string name) {
	return new Assign(model, name);
}

Assign::Assign(Model* model, std::string name) : ModelComponent(model, Util::TypeOf<Assign>(), name) {
	// This block enables explicit typed creation for Assignment list elements.
	SimulationControlGenericListPointer<Assignment*, Model*, Assignment>* propAssignments = new SimulationControlGenericListPointer<Assignment*, Model*, Assignment> (
									_parentModel,
                                    std::bind(&Assign::getAssignments, this), std::bind(&Assign::addAssignment, this, std::placeholders::_1), std::bind(&Assign::removeAssignment, this, std::placeholders::_1),
									Util::TypeOf<Assign>(), getName(), "Assignments", "", true, true, false,
                                    [](Model* model, const std::string& name) {
                                        return new Assignment(model, name, "");
                                    },
                                    [](Model* model) {
                                        return new Assignment(model, "", "");
                                    });

	_parentModel->getControls()->insert(propAssignments);

	_addSimulationControl(propAssignments);
}

Assign::~Assign() {
	for (Assignment* item : *_assignments->list()) {
		delete item;
	}
	delete _assignments;
}

std::string Assign::show() {
	std::string txt = ModelComponent::show() + ",assignments=[";
	for (Assignment* let : *_assignments->list()) {
		txt += let->getDestination() + "=" + let->getExpression() + ",";
	}
	txt = txt.substr(0, txt.length() - 1) + "]";
	return txt;
}

List<Assignment*>* Assign::getAssignments() const {
	for (Assignment* assignment : *_assignments->list()) {
		const_cast<Assign*>(this)->_prepareAssignment(assignment);
	}
	return _assignments;
}

void Assign::addAssignment(Assignment* newAssignment) {
	_prepareAssignment(newAssignment);
	_assignments->insert(newAssignment);
	_createEditableDataDefinitions();
}

void Assign::removeAssignment(Assignment* assignment) {
	if (assignment != nullptr) {
		assignment->setChangeCallback(nullptr);
	}
	_assignments->remove(assignment);
	_createEditableDataDefinitions();
}

GenesysKernel::PluginInformation* Assign::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<Assign>(), &Assign::LoadInstance, &Assign::NewInstance);
	//info->insertDynamicLibFileDependence("attribute.so");
	info->insertDynamicLibFileDependence("variable.so");
	info->setCategory("Arena/Logic");
	std::string text = "";
	text += "This module is used for assigning new values to variables, entity attributes, entity types, entity pictures, or other system variables.";
	text += " Multiple assignments can be made with a single Assign module.";
	text += " TYPICAL USES: (1) Accumulate the number of subassemblies added to a part;";
	text += " (2) Change an entity’s type to represent the customer copy of a multi - page form;";
	text += " (3) Establish a customer’s priority";
	info->setDescriptionHelp(text);

	return info;
}

ModelComponent* Assign::LoadInstance(Model* model, PersistenceRecord *fields) {
	Assign* newComponent = new Assign(model);
	try {
		newComponent->_loadInstance(fields);
	} catch (const std::exception& e) {
		newComponent->traceError("Failed to load Assign instance: " + std::string(e.what()));
	}

	return newComponent;
}

void Assign::_onDispatchEvent(Entity* entity, unsigned int inputPortNumber) {
	traceSimulation(this, TraceManager::Level::L7_internal, "Applying " + std::to_string(_assignments->size()) + " assignment(s)");
	for (Assignment* let : *_assignments->list()) {
		double value = 0.0;
		const std::string baseDestination = _destinationBaseName(let->getDestination());
		const std::string indexDestination = _destinationIndex(let->getDestination());
		if (baseDestination.empty()) {
			traceError("Assignment destination cannot be empty", TraceManager::Level::L3_errorRecover);
			continue;
		}

		if (let->isAttributeNotVariable()) {
			if (entity == nullptr) {
				traceError("Assignment destination \"" + let->getDestination() +
				           "\" requires a current entity", TraceManager::Level::L3_errorRecover);
				continue;
			}
			ModelDataDefinition* data = _parentModel->getDataManager()->getDataDefinition(Util::TypeOf<Attribute>(), baseDestination);
			if (data == nullptr) {
				data = new Attribute(_parentModel, baseDestination);
			}
			value = _parentModel->parseExpression(let->getExpression());
			entity->setAttributeValue(baseDestination, value, indexDestination);
		} else {
			ModelDataDefinition* data = _parentModel->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), baseDestination);
			if (data == nullptr) {
				data = new Variable(_parentModel, baseDestination);
			}
			value = _parentModel->parseExpression(let->getExpression());
			static_cast<Variable*>(data)->setValue(value, indexDestination);
		}

		traceSimulation(this, "Assignment expression \"" + let->getExpression() + "\" evaluated for " + let->getDestination(), TraceManager::Level::L8_detailed);
		traceSimulation(this, "Let " + let->getDestination() + " = " + Util::StrTruncIfInt(std::to_string(value)), TraceManager::Level::L9_mostDetailed);
    }
	this->_parentModel->sendEntityToComponent(entity, this->getConnectionManager()->getFrontConnection());
}

//void Assign::_initBetweenReplications() {}

bool Assign::_loadInstance(PersistenceRecord *fields) {
	bool res = ModelComponent::_loadInstance(fields);
	if (res) {
		unsigned int nv = fields->loadField("assignments", DEFAULT.assignmentsSize);
		for (unsigned short i = 0; i < nv; i++) {
			Assignment* item = new Assignment("", "");
			item->loadInstance(fields, i);
			this->addAssignment(item);
		}
	}
	return res;
}

void Assign::_saveInstance(PersistenceRecord *fields, bool saveDefaultValues) {
	ModelComponent::_saveInstance(fields, saveDefaultValues);
	fields->saveField("assignments", _assignments->size(), DEFAULT.assignmentsSize, saveDefaultValues);
	unsigned short i = 0;
	for (Assignment* let : *_assignments->list()) {
		let->saveInstance(fields, i, saveDefaultValues);
		i++;
	}
}

bool Assign::_check(std::string& errorMessage) {
	bool resultAll = true;
	_createEditableDataDefinitions();
	int i = 0;
	for (Assignment* let : *_assignments->list()) {
		if (let->getDestination().empty()) {
			errorMessage += "Assignment destination cannot be empty. ";
			resultAll = false;
			continue;
		}

		const std::string baseDestination = _destinationBaseName(let->getDestination());
		const std::string destinationType = let->isAttributeNotVariable() ? Util::TypeOf<Attribute>() : Util::TypeOf<Variable>();
		ModelDataDefinition* data = _parentModel->getDataManager()->getDataDefinition(destinationType, baseDestination);
		if (data == nullptr) {
			errorMessage += destinationType + " \"" + baseDestination + "\" for assignment destination is not in the model. ";
			resultAll = false;
		} else {
			_optionalEditableDataDefinitionInsert("Assignment" + Util::StrIndex(i), data);
		}

		resultAll &= _parentModel->checkExpression(let->getExpression(), "assignment", errorMessage);
		i++;
	}
	return resultAll;
}

// void Assign::_createAttachedAttributes() { }

std::string Assign::_destinationBaseName(const std::string& destination) {
	const std::string::size_type bracket = destination.find('[');
	if (bracket == std::string::npos) {
		return _trimCopy(destination);
	}
	return _trimCopy(destination.substr(0, bracket));
}

std::string Assign::_destinationIndex(const std::string& destination) {
	const std::string::size_type bracket = destination.find('[');
	if (bracket == std::string::npos) {
		return ""; // no index
	}
	const std::string::size_type closeBracket = destination.find(']', bracket + 1);
	const std::string::size_type indexStart = bracket + 1;
	const std::string::size_type indexLength = closeBracket == std::string::npos
			? std::string::npos
			: closeBracket - indexStart;
	return _trimCopy(destination.substr(indexStart, indexLength));
}

void Assign::_prepareAssignment(Assignment* assignment) {
	if (assignment == nullptr) {
		return;
	}
	assignment->ensureSimulationControls(_parentModel);
	assignment->setChangeCallback([this](Assignment&) {
		this->_createEditableDataDefinitions();
	});
}

// void Assign::_createInternalStatisticReporters() { }

void Assign::_createEditableDataDefinitions() {
	_optionalEditableDataDefinitionsClear();
	ModelDataManager* elems = _parentModel->getDataManager();
	for (Assignment* ass : *_assignments->list()) {
		_prepareAssignment(ass);
		ModelDataDefinition* elem = nullptr;
		std::string name;
		const std::string baseDestination = _destinationBaseName(ass->getDestination());
		if (baseDestination.empty()) {
			continue;
		}
		if (ass->isAttributeNotVariable()) {
			name = Util::TypeOf<Attribute>();
			elem = elems->getDataDefinition(Util::TypeOf<Attribute>(), baseDestination);
			if (elem == nullptr) {
				elem = new Attribute(_parentModel, baseDestination);
				elems->insert(Util::TypeOf<Attribute>(), elem);
			}
		} else {
			name = Util::TypeOf<Variable>();
			elem = elems->getDataDefinition(Util::TypeOf<Variable>(), baseDestination);
			if (elem == nullptr) {
				elem = new Variable(_parentModel, baseDestination);
				elems->insert(Util::TypeOf<Variable>(), elem);
			}
		}
		//assert elem != nullptr
		if (elem != nullptr) {
			this->_optionalEditableDataDefinitionInsert(name + "_" + baseDestination, elem);
		}
	}
}
