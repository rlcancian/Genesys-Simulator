/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   Submodel.cpp
 * Author: rlcancian
 * 
 * Created on 11 de Setembro de 2019, 13:04
 */

#include "plugins/components/DiscreteProcessing/Logic/Submodel.h"

#include "../../../../kernel/simulator/model/Model.h"

using namespace GenesysKernel;

#ifdef PLUGINCONNECT_DYNAMIC 

extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &Submodel::GetPluginInformation;
}
#endif

ModelDataDefinition* Submodel::NewInstance(Model* model, std::string name) {
	return new Submodel(model, name);
}

Submodel::Submodel(Model* model, std::string name) : ModelComponent(model, Util::TypeOf<Submodel>(), name) {
}

std::string Submodel::show() {
	return ModelComponent::show() + "";
}

ModelComponent* Submodel::LoadInstance(Model* model, PersistenceRecord *fields) {
	Submodel* newComponent = new Submodel(model);
	try {
		newComponent->_loadInstance(fields);
	} catch (const std::exception& e) {
		newComponent->traceError("Failed to load Submodel instance: " + std::string(e.what()));
	}
	return newComponent;
}

void Submodel::_onDispatchEvent(Entity* entity, unsigned int inputPortNumber) {
	traceSimulation(this, "Submodel forwards entity through its nested model boundary", TraceManager::Level::L7_internal);
	this->_parentModel->sendEntityToComponent(entity, this->getConnectionManager()->getFrontConnection());
}

bool Submodel::_loadInstance(PersistenceRecord *fields) {
	bool res = ModelComponent::_loadInstance(fields);
	if (res) {
		// @TODO: not implemented yet
	}
	return res;
}

void Submodel::_saveInstance(PersistenceRecord *fields, bool saveDefaultValues) {
	ModelComponent::_saveInstance(fields, saveDefaultValues);
	// @TODO: not implemented yet
}

bool Submodel::_check(std::string& errorMessage) {
	bool resultAll = true;
	// @TODO: not implemented yet
	errorMessage += "";
	return resultAll;
}

GenesysKernel::PluginInformation* Submodel::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<Submodel>(), &Submodel::LoadInstance, &Submodel::NewInstance);
	info->setCategory("Arena/Logic");
	// ...
	return info;
}



// void Submodel::_createInternalStatisticReporters() { }

// void Submodel::_createEditableDataDefinitions() { }

// void Submodel::_createAttachedAttributes() { }
