/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   Storage.cpp
 * Author: rlcancian
 *
 * Created on 20 de Storageembro de 2019, 20:06
 */

#include "Storage.h"
#include "../../../../kernel/simulator/model/Model.h"

using namespace GenesysKernel;

#ifdef PLUGINCONNECT_DYNAMIC

extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &Storage::GetPluginInformation;
}
#endif

ModelDataDefinition* Storage::NewInstance(Model* model, std::string name) {
	return new Storage(model, name);
}

Storage::Storage(Model* model, std::string name) : ModelDataDefinition(model, Util::TypeOf<Storage>(), name) {
	//controls
	SimulationControlDouble* propCapacity = new SimulationControlDouble(
					 std::bind(&Storage::getCapacity, this),
					 std::bind(&Storage::setCapacity, this, std::placeholders::_1),
					 Util::TypeOf<Storage>(), getName(), "Capacity");
	SimulationControlDouble* propTotalArea = new SimulationControlDouble(
					 std::bind(&Storage::getTotalArea, this),
					 std::bind(&Storage::setTotalArea, this, std::placeholders::_1),
					 Util::TypeOf<Storage>(), getName(), "TotalArea");
	SimulationControlDouble* propUnitsPerArea = new SimulationControlDouble(
					 std::bind(&Storage::getUnitsPerArea, this),
					 std::bind(&Storage::setUnitsPerArea, this, std::placeholders::_1),
					 Util::TypeOf<Storage>(), getName(), "UnitsPerArea");
	_parentModel->getControls()->insert(propCapacity);
	_parentModel->getControls()->insert(propTotalArea);
	_parentModel->getControls()->insert(propUnitsPerArea);
	_addSimulationControl(propCapacity);
	_addSimulationControl(propTotalArea);
	_addSimulationControl(propUnitsPerArea);
}

std::string Storage::show() {
	return ModelDataDefinition::show() +
			", capacity=" + std::to_string(_capacity) +
			", totalArea=" + Util::StrTruncIfInt(std::to_string(_totalArea)) +
			", unitsPerArea=" + Util::StrTruncIfInt(std::to_string(_unitsPerArea)) +
            ", currentOccupation=" + std::to_string(_currentOccupation);
}

void Storage::setTotalArea(double _totalArea) {
	this->_totalArea = _totalArea;
}

double Storage::getTotalArea() const {
	return _totalArea;
}

void Storage::setCapacity(unsigned int _capacity) {
	this->_capacity = _capacity;
}

unsigned int Storage::getCapacity() const {
	return _capacity;
}

void Storage::setUnitsPerArea(double _unitsPerArea) {
	this->_unitsPerArea = _unitsPerArea;
}

double Storage::getUnitsPerArea() const {
	return _unitsPerArea;
}

unsigned int Storage::getCurrentOccupation() const {
	return _currentOccupation;
}

bool Storage::store(unsigned int quantity) {
	if (_currentOccupation + quantity > _capacity) {
		return false;
	}
	_currentOccupation += quantity;
	return true;
}

bool Storage::unstore(unsigned int quantity) {
	if (quantity > _currentOccupation) {
		return false;
	}
	_currentOccupation -= quantity;
	return true;
}

GenesysKernel::PluginInformation* Storage::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<Storage>(), &Storage::LoadInstance, &Storage::NewInstance);
	info->setCategory("Arena/Transfer");
	return info;
}

ModelDataDefinition* Storage::LoadInstance(Model* model, PersistenceRecord *fields) {
	Storage* newElement = new Storage(model);
	try {
		newElement->_loadInstance(fields);
	} catch (const std::exception& e) {
		newElement->traceError("Failed to load Storage instance: " + std::string(e.what()));
	}
	return newElement;
}

bool Storage::_loadInstance(PersistenceRecord *fields) {
	bool res = ModelDataDefinition::_loadInstance(fields);
	if (res) {
		try {
			this->_capacity = fields->loadField("capacity", DEFAULT.capacity);
			this->_totalArea = fields->loadField("totalArea", DEFAULT.totalArea);
			this->_unitsPerArea = fields->loadField("unitPerArea", DEFAULT.unitsPerArea);
		} catch (...) {
		}
	}
	return res;
}

void Storage::_saveInstance(PersistenceRecord *fields, bool saveDefaultValues) {
	ModelDataDefinition::_saveInstance(fields, saveDefaultValues);
	/*!
	 * \brief Persist Storage parameters using symmetric keys from _loadInstance.
	 */
	fields->saveField("capacity", _capacity, DEFAULT.capacity, saveDefaultValues);
	fields->saveField("totalArea", _totalArea, DEFAULT.totalArea, saveDefaultValues);
	fields->saveField("unitPerArea", _unitsPerArea, DEFAULT.unitsPerArea, saveDefaultValues);
}

bool Storage::_check(std::string& errorMessage) {
	if (_capacity <= 0) {
		errorMessage += "Capacity must be greater than zero. ";
	}
	if (_totalArea <= 0.0) {
		errorMessage += "TotalArea must be greater than zero. ";
	}
	if (_unitsPerArea <= 0.0) {
		errorMessage += "UnitsPerArea must be greater than zero. ";
	}
	return errorMessage.empty();
}

ParserChangesInformation* Storage::_getParserChangesInformation() {
	ParserChangesInformation* changes = new ParserChangesInformation();
	//changes->getProductionToAdd()->insert(...);
	//changes->getTokensToAdd()->insert(...);
	return changes;
}

void Storage::_initBetweenReplications() {
	ModelDataDefinition::_initBetweenReplications();
	_currentOccupation = 0;
}

// void Storage::_createInternalStatisticReporters() { }

// void Storage::_createEditableDataDefinitions() { }

// void Storage::_createAttachedAttributes() { }
