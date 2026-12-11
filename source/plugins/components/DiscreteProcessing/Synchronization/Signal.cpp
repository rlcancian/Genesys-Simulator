/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   Signal.cpp
 * Author: rlcancian
 *
 * Created on 03 de Junho de 2019, 15:20
 */

#include "Signal.h"

#include "../../../../kernel/simulator/model/Model.h"
#include "kernel/simulator/Simulator.h"
#include "kernel/simulator/SimulationControlAndResponse.h"

using namespace GenesysKernel;

#ifdef PLUGINCONNECT_DYNAMIC

extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &Signal::GetPluginInformation;
}
#endif

// constructor

ModelDataDefinition* Signal::NewInstance(Model* model, std::string name) {
	return new Signal(model, name);
}

Signal::Signal(Model* model, std::string name) : ModelComponent(model, Util::TypeOf<Signal>(), name) {
	SimulationControlGenericClass<SignalData*, Model*, SignalData>* propSignalData = new SimulationControlGenericClass<SignalData*, Model*, SignalData>(
									_parentModel,
									std::bind(&Signal::getSignalData, this), std::bind(&Signal::setSignalData, this, std::placeholders::_1),
									Util::TypeOf<Signal>(), getName(), "SignalData", "", false, true, false, nullptr, false, false, nullptr, nullptr, nullptr, true);
	SimulationControlGeneric<std::string>* propExpression = new SimulationControlGeneric<std::string>(
									std::bind(&Signal::limitExpression, this), std::bind(&Signal::setLimitExpression, this, std::placeholders::_1),
									Util::TypeOf<Signal>(), getName(), "LimitExpression", "");
	propExpression->setPreferredEditorHint(SimulationControlEditorHint::ParserExpression);

	_parentModel->getControls()->insert(propSignalData);
	_parentModel->getControls()->insert(propExpression);

	// setting properties
	_addSimulationControl(propSignalData);
	_addSimulationControl(propExpression);
}

// public virtual

std::string Signal::show() {
	return ModelComponent::show() + "";
}

//public

void Signal::setSignalData(SignalData* signal) {
	_signalData = signal;
}

SignalData* Signal::getSignalData() const {
	return _signalData;
}

// public static

ModelComponent* Signal::LoadInstance(Model* model, PersistenceRecord *fields) {
	Signal* newComponent = new Signal(model);
	try {
		newComponent->_loadInstance(fields);
	} catch (const std::exception& e) {
		newComponent->traceError("Failed to load Signal instance: " + std::string(e.what()));
	}
	return newComponent;
}

GenesysKernel::PluginInformation* Signal::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<Signal>(), &Signal::LoadInstance, &Signal::NewInstance);
	info->setCategory("Arena/Synchronization");
	// ...
	return info;
}

// protected must override

void Signal::_onDispatchEvent(Entity* entity, unsigned int inputPortNumber) {
	traceSimulation(this, "Signal triggers its configured SignalData", TraceManager::Level::L7_internal);
	if (_signalData == nullptr) {
		traceError("Signal cannot execute without a SignalData reference");
		return;
	}
	unsigned int limit = _parentModel->parseExpression(_limitExpression);
	traceSimulation(this, "Triggering signal \""+_signalData->getName()+"\" with limit \""+_limitExpression+"\"="+std::to_string(limit), TraceManager::Level::L8_detailed);
	unsigned int freed = _signalData->generateSignal(_signalData->getId(),limit);
	this->_parentModel->sendEntityToComponent(entity, this->getConnectionManager()->getFrontConnection());
}

bool Signal::_loadInstance(PersistenceRecord *fields) {
	bool res = ModelComponent::_loadInstance(fields);
	if (res) {
		this->_limitExpression = fields->loadField("limitExpression", DEFAULT.limitExpression);
		std::string signalDataName = fields->loadField("signalData", "");
		if (signalDataName != "") {
			// Persisted coupling is restored by name to keep Wait/Signal sharing the same SignalData.
			_signalData = dynamic_cast<SignalData*>(_parentModel->getDataManager()->getDataDefinition(Util::TypeOf<SignalData>(), signalDataName));
		}
	}
	return res;
}

void Signal::_saveInstance(PersistenceRecord *fields, bool saveDefaultValues) {
	ModelComponent::_saveInstance(fields, saveDefaultValues);
	fields->saveField("limitExpression", _limitExpression, DEFAULT.limitExpression);
	if (_signalData != nullptr) {
		// Save associated SignalData name so load can reconnect shared state with Wait components.
		fields->saveField("signalData", _signalData->getName(), "", saveDefaultValues);
	}
}

// protected should override

bool Signal::_check(std::string& errorMessage) {
	bool resultAll = true;
	if (!_parentModel->checkExpression(_limitExpression, "LimitExpression", errorMessage)) {
		resultAll = false;
	}
	// Current operational contract requires Signal to reference shared SignalData.
	if (_signalData == nullptr) {
		errorMessage += "SignalData is null in Signal \"" + this->getName() + "\"";
		resultAll = false;
	} else {
		SignalData* signalDataByName = dynamic_cast<SignalData*>(_parentModel->getDataManager()->getDataDefinition(Util::TypeOf<SignalData>(), _signalData->getName()));
		if (signalDataByName == nullptr) {
			errorMessage += "SignalData \"" + _signalData->getName() + "\" was not found in model data manager for Signal \"" + this->getName() + "\"";
			resultAll = false;
		} else if (signalDataByName != _signalData) {
			errorMessage += "SignalData \"" + _signalData->getName() + "\" reference mismatch in Signal \"" + this->getName() + "\"";
			resultAll = false;
		}
	}
	return resultAll;
}

//void Signal::_createAttachedAttributes() {}

const std::string&Signal::limitExpression() const
{
	return _limitExpression;
}

void Signal::setLimitExpression(const std::string&newLimitExpression)
{
	_limitExpression = newLimitExpression;
}

void Signal::_initBetweenReplications() {

}

// void Signal::_createInternalStatisticReporters() { }

void Signal::_createEditableDataDefinitions() {
	if (_signalData != nullptr) {
		_optionalEditableDataDefinitionInsert("SignalData", _signalData);
	} else {
		_optionalEditableDataDefinitionRemove("SignalData");
	}
}
