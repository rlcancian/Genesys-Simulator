/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   Leave.cpp
 * Author: rlcancian
 * 
 * Created on 03 de Junho de 2019, 15:14
 */

#include "plugins/components/DiscreteProcessing/Transfer/Leave.h"
#include "../../../../kernel/simulator/model/Model.h"
#include "kernel/simulator/Simulator.h"

using namespace GenesysKernel;

using namespace Plugins;

#ifdef PLUGINCONNECT_DYNAMIC

extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &Leave::GetPluginInformation;
}
#endif

ModelDataDefinition* Leave::NewInstance(Model* model, std::string name) {
	return new Leave(model, name);
}

Leave::Leave(Model* model, std::string name) : ModelComponent(model, Util::TypeOf<Leave>(), name) {
	SimulationControlGenericClass<Station*, Model*, Station>* propStation = new SimulationControlGenericClass<Station*, Model*, Station>(
									_parentModel,
									std::bind(&Leave::getStation, this), std::bind(&Leave::setStation, this, std::placeholders::_1),
									Util::TypeOf<Leave>(), getName(), "Station", "", false, true, false, nullptr, false, false, nullptr, nullptr, nullptr, true);

	_parentModel->getControls()->insert(propStation);

	// setting properties
	_addSimulationControl(propStation);
}

std::string Leave::show() {
	return ModelComponent::show() + ",station=" + (_station != nullptr ? _station->getName() : "");
}

ModelComponent* Leave::LoadInstance(Model* model, PersistenceRecord *fields) {
	Leave* newComponent = new Leave(model);
	try {
		newComponent->_loadInstance(fields);
	} catch (const std::exception& e) {
		newComponent->traceError("Failed to load Leave instance: " + std::string(e.what()));
	}
	return newComponent;
}

void Leave::setStation(Station* _station) {
	this->_station = _station;
}

void Leave::setStationName(std::string stationName) {
	ModelDataDefinition* data = _parentModel->getDataManager()->getDataDefinition(Util::TypeOf<Station>(), stationName);
	_station = dynamic_cast<Station*> (data);
}

Station* Leave::getStation() const {
	return _station;
}

void Leave::_onDispatchEvent(Entity* entity, unsigned int inputPortNumber) {
	if (_station == nullptr) {
		traceError("Leave \"" + getName() + "\" has no Station configured");
		return;
	}
	if (_reportStatistics)
		_numberIn->incCountValue();
	_station->leave(entity);
	traceSimulation(this, "Entity left Station \"" + _station->getName() + "\"", TraceManager::Level::L7_internal);
	_parentModel->sendEntityToComponent(entity, this->getConnectionManager()->getFrontConnection());
}

//void Leave::_initBetweenReplications() {}

bool Leave::_loadInstance(PersistenceRecord *fields) {
	bool res = ModelComponent::_loadInstance(fields);
	if (res) {
		std::string stationName = fields->loadField("station", "");
		Station* station = dynamic_cast<Station*> (_parentModel->getDataManager()->getDataDefinition(Util::TypeOf<Station>(), stationName));
		this->_station = station;
		if (station == nullptr && !stationName.empty()) {
			// Dangling reference: the named Station is missing from the file being loaded.
			this->traceError("Leave could not resolve referenced Station named '" + stationName + "' on loading");
			res = false;
		}
	}
	return res;
}

void Leave::_saveInstance(PersistenceRecord *fields, bool saveDefaultValues) {
	ModelComponent::_saveInstance(fields, saveDefaultValues);
	std::string text = "";
	if (_station != nullptr) {
		text = _station->getName();
	}
	fields->saveField("station", text, "", saveDefaultValues);
}

GenesysKernel::PluginInformation* Leave::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<Leave>(), &Leave::LoadInstance, &Leave::NewInstance);
	info->insertDynamicLibFileDependence("station.so");
	info->setCategory("Arena/Transfer");
	return info;
}

//void Leave::_createAttachedAttributes() {}

bool Leave::_check(std::string& errorMessage) {
	bool resultAll = true;
	resultAll &= _parentModel->getDataManager()->check(Util::TypeOf<Station>(), _station, "Station", errorMessage);
	return resultAll;
}

void Leave::_createInternalStatisticReporters() {
	if (_reportStatistics) {
		if (_numberIn == nullptr) {
			_numberIn = new Counter(_parentModel, getName() + "." + "CountNumberIn", this);
		}
		if (_numberIn != nullptr) {
			_statisticReporterInsert("CountNumberIn", _numberIn);
		}
	} else {
		_statisticReportersClear();
	}
}

void Leave::_createEditableDataDefinitions() {
	if (_station != nullptr) {
		_optionalEditableDataDefinitionInsert("Station", _station);
	} else {
		_optionalEditableDataDefinitionRemove("Station");
	}
}
