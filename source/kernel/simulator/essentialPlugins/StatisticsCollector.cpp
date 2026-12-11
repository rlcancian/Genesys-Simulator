/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   StatisticsCollector.cpp
 * Author: Prof. Rafael Luiz Cancian, Dr. Eng.
 *
 * Created on 30 de Agosto de 2018, 17:24
 */

#include "StatisticsCollector.h"

using namespace Plugins;
#include "../../TraitsKernel.h"

using namespace GenesysKernel;

typedef GenesysKernel::TraitsKernel<GenesysKernel::Model>::StatisticsCollector_StatisticsImplementation StatisticsClass;

#ifdef PLUGINCONNECT_DYNAMIC
extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &StatisticsCollector::GetPluginInformation;
}
#endif


StatisticsCollector::StatisticsCollector(Model* model, std::string name, ModelDataDefinition* parent, bool insertIntoModel)
	: ModelDataDefinition(model, Util::TypeOf<StatisticsCollector>(), name, insertIntoModel) {
	_parent = parent;
	_initStaticsAndCollector();
	StatisticsClass* statThis = static_cast<StatisticsClass*>(this->_statistics);
	std::string classname = Util::TypeOf<StatisticsClass>();
	_addOwnedResponse(new SimulationResponseDouble(
				 std::bind(&StatisticsClass::average, statThis),
				 classname, getName(), "Average"));
	_addOwnedResponse(new SimulationResponseDouble(
				 std::bind(&StatisticsClass::min, statThis),
				 classname, getName(), "Minimum"));
	_addOwnedResponse(new SimulationResponseDouble(
				 std::bind(&StatisticsClass::max, statThis),
				 classname, getName(), "Maximum"));
	_addOwnedResponse(new SimulationResponseDouble(
				 std::bind(&StatisticsClass::numElements, statThis),
				 classname, getName(), "NumberOfElements"));
	_addOwnedResponse(new SimulationResponseDouble(
				 std::bind(&StatisticsClass::halfWidthConfidenceInterval, statThis),
				 classname, getName(), "HalfWidthConfidenceInterval"));
}

StatisticsCollector::~StatisticsCollector() {
	for (GenesysKernel::SimulationResponse* response : _ownedResponses) {
		if (response == nullptr) {
			continue;
		}
		_parentModel->getResponses()->remove(response);
		delete response;
	}
	_ownedResponses.clear();

	Collector_if* collector = _statistics != nullptr ? _statistics->getCollector() : nullptr;
	delete _statistics;
	_statistics = nullptr;
	delete collector;
}

void StatisticsCollector::_addOwnedResponse(GenesysKernel::SimulationResponse* response) {
	if (response == nullptr) {
		return;
	}
	_ownedResponses.push_back(response);
	_parentModel->getResponses()->insert(response);
}

void StatisticsCollector::_initStaticsAndCollector() {
	Collector_if* collector = new GenesysKernel::TraitsKernel<GenesysKernel::Model>::StatisticsCollector_CollectorImplementation();
	_statistics = new StatisticsClass(collector);
}

std::string StatisticsCollector::show() {
	std::string parentStr = "";
	if (_parent != nullptr) {
		try {
			parentStr = _parent->getName();
		} catch (...) { // if parent changed or deleted, can cause seg fault
			parentStr = "<<INCONSISTENT>>"; /* @ToDo: (importante): ++ */
		}
	}
	return ModelDataDefinition::show() +
			",parent=\"" + parentStr + "\"" +
			",numElements=" + std::to_string(_statistics->numElements());
}

ModelDataDefinition* StatisticsCollector::getParent() const {
	return _parent;
}

Statistics_if* StatisticsCollector::getStatistics() const {
	return _statistics;
}

ModelDataDefinition* StatisticsCollector::NewInstance(Model* model, std::string name) {
	return new StatisticsCollector(model, name);
}

GenesysKernel::PluginInformation* StatisticsCollector::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<StatisticsCollector>(), &StatisticsCollector::LoadInstance, &StatisticsCollector::NewInstance);
	info->setGenerateReport(true);
	info->setDescriptionHelp("The StatisticsCollector is the ModelDataDefinition responsible for collecting data from the model (using the Collector) and simultaneouly keeping statistics updated (using the Statistics)");
	info->setCategory("Essential");
	return info;
}

ModelDataDefinition* StatisticsCollector::LoadInstance(Model* model, PersistenceRecord *fields) {
	StatisticsCollector* newElement = new StatisticsCollector(model);
	try {
		newElement->_loadInstance(fields);
	} catch (const std::exception& e) {

	}
	return newElement;
}

bool StatisticsCollector::_loadInstance(PersistenceRecord *fields) {
	bool res = ModelDataDefinition::_loadInstance(fields);
	if (res) {
	}
	return res;
}

void StatisticsCollector::_saveInstance(PersistenceRecord *fields, bool saveDefaultValues) {
	ModelDataDefinition::_saveInstance(fields, saveDefaultValues);
	std::string parentId = "", parentTypename = "";
	if (this->_parent != nullptr) {
		parentId = std::to_string(_parent->getId());
		parentTypename = _parent->getClassname();
	}
	fields->saveField("parentTypename", parentTypename);
	fields->saveField("parentId", parentId);
}

bool StatisticsCollector::_check(std::string& errorMessage) {
	// @ToDo: (importante): To implement!
	errorMessage += "";
	return true;
}
