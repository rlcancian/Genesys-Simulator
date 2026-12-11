/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   Variable.cpp
 * Author: rafael.luiz.cancian
 *
 * Created on 4 de Setembro de 2018, 18:28
 */

#include "plugins/data/DiscreteProcessing/Logic/Variable.h"
#include "../../../../kernel/simulator/model/Model.h"

#include <exception>

using namespace GenesysKernel;

#ifdef PLUGINCONNECT_DYNAMIC

extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &Variable::GetPluginInformation;
}
#endif

ModelDataDefinition* Variable::NewInstance(Model* model, std::string name) {
	return new Variable(model, name);
}

Variable::Variable(Model* model, std::string name)
		: Plugins::Attribute(model, name, Util::TypeOf<Variable>()) {
	// This control is specific to Variable and keeps the global runtime values.
	SimulationControlGenericClass<ModelDataDefinition*, Model*, ModelDataDefinition>* propScope =
			new SimulationControlGenericClass<ModelDataDefinition*, Model*, ModelDataDefinition>(
					_parentModel,
					std::bind(&Variable::get_scope, this),
					std::bind(&Variable::set_scope, this, std::placeholders::_1),
					Util::TypeOf<Variable>(), getName(), "Scope", "");
	_parentModel->getControls()->insert(propScope);
	_addSimulationControl(propScope);
}

Variable::~Variable() {
	delete _values;
	_values = nullptr;
}

std::string Variable::show() {
	return Plugins::Attribute::show() + ", values:" + this->_values->showValues();
}

GenesysKernel::PluginInformation* Variable::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<Variable>(), &Variable::LoadInstance, &Variable::NewInstance);
	info->setCategory("Arena/Logic");
	return info;
}

double Variable::getValue(std::string index) {
	return _values->value(index);
}

void Variable::setValue(double value, std::string index) {
	_values->setValue(value, index);
}

void Variable::copyValuesFrom(const Variable& source) {
	_values->copyFrom(*source._values);
}

std::string Variable::getInitialValuesText() const {
	return Plugins::Attribute::getInitialValuesText();
}

void Variable::setInitialValuesText(std::string valuesText) {
	Plugins::Attribute::setInitialValuesText(valuesText);
	if (isInitialValuesTextValid()) {
		*this->_values = *getInitialValueStore();
	}
}

void Variable::insertDimentionSize(unsigned int size) {
	// Dimension metadata applies both to initial values and runtime values.
	Plugins::Attribute::insertDimentionSize(size);
	_values->insertDimensionSize(size);
}

ModelDataDefinition* Variable::LoadInstance(Model* model, PersistenceRecord *fields) {
	Variable* newElement = new Variable(model);
	try {
		newElement->_loadInstance(fields);
	} catch (const std::exception& e) {
		newElement->traceError("Failed to load Variable instance: " + std::string(e.what()));
	}
	return newElement;
}

bool Variable::_loadInstance(PersistenceRecord *fields) {
	bool res = Plugins::Attribute::_loadInstance(fields);
	if (res) {
		// Preserve the legacy runtime copy while reusing the attribute initial-values store.
		*this->_values = *getInitialValueStore();
	}
	return res;
}

void Variable::_saveInstance(PersistenceRecord *fields, bool saveDefaultValues) {
	Plugins::Attribute::_saveInstance(fields, saveDefaultValues);
}

bool Variable::_check(std::string& errorMessage) {
	return Plugins::Attribute::_check(errorMessage);
}

void Variable::_initBetweenReplications() {
	*this->_values = *getInitialValueStore();
}

ModelDataDefinition* Variable::get_scope() {
	return scope;
}

void Variable::set_scope(ModelDataDefinition* const scope) {
	this->scope = scope;
}

std::map<std::string, double> *Variable::getValues() const {
	return _values->values();
}

GenesysKernel::SparseValueStore* Variable::getValueStore() {
	return _values;
}

// void Variable::_createInternalStatisticReporters() { }

// void Variable::_createEditableDataDefinitions() { }

// void Variable::_createAttachedAttributes() { }
