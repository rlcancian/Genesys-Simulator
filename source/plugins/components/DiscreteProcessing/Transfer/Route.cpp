/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   Route.cpp
 * Author: rlcancian
 *
 * Created on 03 de Junho de 2019, 15:15
 */

#include <cassert>
#include "plugins/components/DiscreteProcessing/Transfer/Route.h"
#include "../../../../kernel/simulator/model/Model.h"
#include "../../../../kernel/simulator/essentialPlugins/Attribute.h"
#include "kernel/simulator/Simulator.h"
#include "../../../data/DiscreteProcessing/Transfer/Sequence.h"
#include "../../../data/DiscreteProcessing/Transfer/LabelDefinition.h"

using namespace GenesysKernel;

using namespace Plugins;

#ifdef PLUGINCONNECT_DYNAMIC

extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &Route::GetPluginInformation;
}
#endif

ModelDataDefinition* Route::NewInstance(Model* model, std::string name) {
	return new Route(model, name);
}

std::string Route::convertEnumToStr(DestinationType type) {
	switch (static_cast<int> (type)) {
		case 0: return "Station";
		case 1: return "Sequence";
		case 2: return "Label";
	}
	return "Unknown";
}

Route::Route(Model* model, std::string name) : ModelComponent(model, Util::TypeOf<Route>(), name) {
	SimulationControlGenericClass<Station*, Model*, Station>* propStation = new SimulationControlGenericClass<Station*, Model*, Station>(
									_parentModel,
									std::bind(&Route::getStation, this), std::bind(&Route::setStation, this, std::placeholders::_1),
									Util::TypeOf<Route>(), getName(), "Station", "", false, true, false, nullptr, false, false, nullptr, nullptr, nullptr, true);
	propStation->setDynamicEnabled([this]() -> bool { return this->getRouteDestinationType()==DestinationType::Station; } );
	SimulationControlGeneric<std::string>* propStationExpression = new SimulationControlGeneric<std::string>(
									std::bind(&Route::getStationExpression, this), std::bind(&Route::setStationExpression, this, std::placeholders::_1),
									Util::TypeOf<Route>(), getName(), "StationExpression", "");								
	propStationExpression->setPreferredEditorHint(SimulationControlEditorHint::ParserExpression);
	// SimulationControlGeneric<std::string>* propTimeExpression = new SimulationControlGeneric<std::string>(
	// 								std::bind(&Route::getRouteTimeExpression, this), std::bind(&Route::setRouteTimeExpression, this, std::placeholders::_1),
	// 								Util::TypeOf<Route>(), getName(), "RouteTimeExpression", "");									
    SimulationControlGenericEnum<Util::TimeUnit, Util>* propTimeTimeUnit = new SimulationControlGenericEnum<Util::TimeUnit, Util>(
									std::bind(&Route::getRouteTimeTimeUnit, this), std::bind(&Route::setRouteTimeTimeUnit, this, std::placeholders::_1),
									Util::TypeOf<Route>(), getName(), "RouteTimeTimeUnit", "");								
    SimulationControlGenericEnum<Route::DestinationType, Route>* propDestinationType = new SimulationControlGenericEnum<Route::DestinationType, Route>(
                                    std::bind(&Route::getRouteDestinationType, this), std::bind(&Route::setRouteDestinationType, this, std::placeholders::_1),
                                    Util::TypeOf<Route>(), getName(), "RouteDestinationType", "");
	SimulationControlGenericClass<LabelDefinition*, Model*, LabelDefinition>* propLabel = new SimulationControlGenericClass<LabelDefinition*, Model*, LabelDefinition>(
									_parentModel,
									std::bind(&Route::getLabel, this), std::bind(&Route::setLabel, this, std::placeholders::_1),
									Util::TypeOf<Route>(), getName(), "LabelDefinition", "", false, true, false, nullptr, false, false, nullptr, nullptr, nullptr, true);
	propLabel->setDynamicEnabled([this]() -> bool { return this->getRouteDestinationType()==DestinationType::Label; } );

	_parentModel->getControls()->insert(propStation);
	_parentModel->getControls()->insert(propStationExpression);
	// _parentModel->getControls()->insert(propTimeExpression);
	_parentModel->getControls()->insert(propTimeTimeUnit);
    _parentModel->getControls()->insert(propDestinationType);
	_parentModel->getControls()->insert(propLabel);

	// setting properties
	_addSimulationControl(propStation);
	_addSimulationControl(propStationExpression);
	// _addSimulationControl(propTimeExpression);
	_addSimulationControl(propTimeTimeUnit);
    _addSimulationControl(propDestinationType);
	_addSimulationControl(propLabel);
}

std::string Route::show() {
	std::string msg = ModelComponent::show() +
			",destinationType=" + std::to_string(static_cast<int> (this->_routeDestinationType)) +
			",timeExpression=" + this->_routeTimeExpression + " " + Util::StrTimeUnitShort(this->_routeTimeTimeUnit);
	if (_station != nullptr)
		msg += ",station=" + this->_station->getName();
	return msg;
}

ModelComponent* Route::LoadInstance(Model* model, PersistenceRecord *fields) {
	Route* newComponent = new Route(model);
	try {
		newComponent->_loadInstance(fields);
	} catch (const std::exception& e) {
		newComponent->traceError("Failed to load Route instance: " + std::string(e.what()));
	}
	return newComponent;
}

void Route::setStation(Station* _station) {
	this->_station = _station;
}

void Route::setStationName(std::string stationName) {
	ModelDataDefinition* data = _parentModel->getDataManager()->getDataDefinition(Util::TypeOf<Station>(), stationName);
	_station = dynamic_cast<Station*> (data);
}

Station* Route::getStation() const {
	return _station;
}

void Route::setRouteTimeExpression(std::string _routeTimeExpression) {
	this->_routeTimeExpression = _routeTimeExpression;
}

void Route::setRouteTimeExpression(std::string _routeTimeExpression, Util::TimeUnit _routeTimeTimeUnit) {
	this->_routeTimeExpression = _routeTimeExpression;
	this->_routeTimeTimeUnit = _routeTimeTimeUnit;
}

std::string Route::getRouteTimeExpression() const {
	return _routeTimeExpression;
}

void Route::setRouteTimeTimeUnit(Util::TimeUnit _routeTimeTimeUnit) {
	this->_routeTimeTimeUnit = _routeTimeTimeUnit;
}

Util::TimeUnit Route::getRouteTimeTimeUnit() const {
	return _routeTimeTimeUnit;
}

void Route::setRouteDestinationType(DestinationType _routeDestinationType) {
	this->_routeDestinationType = _routeDestinationType;
}

Route::DestinationType Route::getRouteDestinationType() const {
	return _routeDestinationType;
}

void Route::setLabel(LabelDefinition* _label) {
	this->_label = _label;
}

LabelDefinition* Route::getLabel() const {
	return _label;
}

void Route::setStationExpression(std::string _stationExpression) {
	this->_stationExpression = _stationExpression;
}

std::string Route::getStationExpression() const {
	return _stationExpression;
}

void Route::_onDispatchEvent(Entity* entity, unsigned int inputPortNumber) {
	Station* destinyStation = _station;
	LabelDefinition* destinyLabel = _label;
	if (_routeDestinationType == Route::DestinationType::Sequence) {
		unsigned int sequenceId = static_cast<unsigned int> (entity->getAttributeValue("Entity.Sequence"));
		unsigned int step = static_cast<unsigned int> (entity->getAttributeValue("Entity.SequenceStep"));
		Sequence* sequence = static_cast<Sequence*> (_parentModel->getDataManager()->getDataDefinition(Util::TypeOf<Sequence>(), sequenceId));
		if (sequence == nullptr) {
			traceError("Route \"" + getName() + "\" could not resolve Entity.Sequence");
			return;
		}
		SequenceStep* seqStep = sequence->getSteps()->getAtRank(step);
		if (seqStep == nullptr) {
			step = 0;
			seqStep = sequence->getSteps()->getAtRank(step);
			if (seqStep == nullptr) {
				traceError("Route \"" + getName() + "\" resolved an empty Sequence");
				return;
			}
		}
		destinyStation = seqStep->getStation(); // one of two is nullptr
		destinyLabel = seqStep->getLabel();
		for (Assignment* assignment : *seqStep->getAssignments()) {
			_parentModel->parseExpression(assignment->getDestination() + "=" + assignment->getExpression());
		}
		entity->setAttributeValue("Entity.SequenceStep", step + 1.0);
	} else if (_routeDestinationType == Route::DestinationType::Station && _stationExpression != "") {
		Util::identification stationID = _parentModel->parseExpression(_stationExpression);
		destinyStation = dynamic_cast<Station*> (_parentModel->getDataManager()->getDataDefinition(Util::TypeOf<Station>(), stationID));
		if (destinyStation != nullptr) {
			if (destinyStation->getEnterIntoStationComponent() == nullptr) {
				traceSimulation(this, "Evaluation of StationExpression \"" + _stationExpression + "\"= " + std::to_string(stationID) + " is Station \"" + destinyStation->getName() + "\", which has no Enter component to it. Impossible to route.", TraceManager::Level::L1_errorFatal);
			}
		} else {
			traceSimulation(this, "Evaluation of StationExpression \"" + _stationExpression + "\"= " + std::to_string(stationID) + " is not a Station Id. Impossible to route.", TraceManager::Level::L1_errorFatal);
		}
	}
	ModelComponent* destinationComponent = nullptr;
	if (destinyStation != nullptr) {
		destinationComponent = destinyStation->getEnterIntoStationComponent();
		if (destinationComponent == nullptr) {
			traceError("Route \"" + getName() + "\" destination Station has no Enter component");
			return;
		}
	} else if (destinyLabel != nullptr) {
		destinationComponent = destinyLabel->getEnterIntoLabelComponent();
		if (destinationComponent == nullptr) {
			traceError("Route \"" + getName() + "\" destination LabelDefinition has no Label component");
			return;
		}
	} else {
		traceError("Route \"" + getName() + "\" has no destination configured");
		return;
	}
	if (_reportStatistics)
		_numberIn->incCountValue();
	// adds the route time to the TransferTime statistics / attribute related to the Entitys
	double routeTime = _parentModel->parseExpression(_routeTimeExpression) * Util::TimeUnitConvert(_routeTimeTimeUnit, _parentModel->getSimulation()->getReplicationBaseTimeUnit());
	traceSimulation(this, _parentModel->getSimulation()->getSimulatedTime(), entity, this,
	                "Route time expression produced " + std::to_string(routeTime), TraceManager::Level::L9_mostDetailed);
	if (entity->getEntityType()->isReportStatistics()) {
		std::string attribIndex="";
		entity->getEntityType()->addGetStatisticsCollector(entity->getEntityTypeName() + ".TransferTime")->getStatistics()->getCollector()->addValue(routeTime);
		entity->setAttributeValue("Entity.TotalTransferTime", entity->getAttributeValue("Entity.TotalTransferTime") + routeTime, attribIndex, true);
	}
	if (routeTime > 0.0) {
		// calculates when this Entity will reach the end of this route and schedule this Event
		double routeEndTime = _parentModel->getSimulation()->getSimulatedTime() + routeTime;
		Event* newEvent;
		newEvent = new Event(routeEndTime, entity, destinationComponent);
		traceSimulation(this, "End of route of " + entity->getName() + " to the component \"" + destinationComponent->getName() + "\" was scheduled to time " + std::to_string(routeEndTime), TraceManager::Level::L7_internal);
		_parentModel->getFutureEvents()->insert(newEvent);
	} else {
		// send without delay
		_parentModel->sendEntityToComponent(entity, destinationComponent, 0.0);
	}
}

//void Route::_initBetweenReplications() {}

bool Route::_loadInstance(PersistenceRecord *fields) {
	bool res = ModelComponent::_loadInstance(fields);
	if (res) {
		this->_routeTimeExpression = fields->loadField("routeTimeExpression", DEFAULT.routeTimeExpression);
		this->_stationExpression = fields->loadField("stationExpression", DEFAULT.stationExpression);
		this->_routeTimeTimeUnit = fields->loadField("routeTimeTimeUnit", DEFAULT.routeTimeTimeUnit);
		this->_routeDestinationType = static_cast<Route::DestinationType> (fields->loadField("destinationType", static_cast<int> (DEFAULT.routeDestinationType)));
		if (_routeDestinationType == DestinationType::Station) {
			std::string stationName = fields->loadField("station", "");
			Station* station = dynamic_cast<Station*> (_parentModel->getDataManager()->getDataDefinition(Util::TypeOf<Station>(), stationName));
			this->_station = station;
			if (station == nullptr && !stationName.empty()) {
				// Dangling reference: the named Station is missing from the file being loaded.
				// Report it instead of silently leaving _station null, which would otherwise
				// surface later as an unexplained crash/misbehavior at check or simulation time.
				this->traceError("Route could not resolve referenced Station named '" + stationName + "' on loading");
				res = false;
			}
		}
		if (_routeDestinationType == DestinationType::Label) {
			std::string labelName = fields->loadField("label", "");
			LabelDefinition* label = dynamic_cast<LabelDefinition*> (_parentModel->getDataManager()->getDataDefinition(Util::TypeOf<LabelDefinition>(), labelName));
			this->_label = label;
			if (label == nullptr && !labelName.empty()) {
				this->traceError("Route could not resolve referenced LabelDefinition named '" + labelName + "' on loading");
				res = false;
			}
		}
	}
	return res;
}

void Route::_saveInstance(PersistenceRecord *fields, bool saveDefaultValues) {
	ModelComponent::_saveInstance(fields, saveDefaultValues);
	fields->saveField("destinationType", static_cast<int> (_routeDestinationType), static_cast<int> (DEFAULT.routeDestinationType), saveDefaultValues);
	if (_routeDestinationType == DestinationType::Station && _station != nullptr) {
		fields->saveField("station", _station->getName());
	}
	if (_routeDestinationType == DestinationType::Label && _label != nullptr) {
		fields->saveField("label", _label->getName());
	}
	fields->saveField("routeTimeExpression", _routeTimeExpression, DEFAULT.routeTimeExpression, saveDefaultValues);
	fields->saveField("stationExpression", _stationExpression, DEFAULT.stationExpression, saveDefaultValues);
	fields->saveField("routeTimeTimeUnit", _routeTimeTimeUnit, DEFAULT.routeTimeTimeUnit, saveDefaultValues);
}

GenesysKernel::PluginInformation* Route::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<Route>(), &Route::LoadInstance, &Route::NewInstance);
	info->setSendTransfer(true);
	info->setCategory("Arena/Transfer");
	info->insertDynamicLibFileDependence("station.so");
	info->insertDynamicLibFileDependence("sequence.so");
	info->insertDynamicLibFileDependence("labeldefinition.so");
	std::string help = "The Route module transfers an entity to a specified station or the next station in the station visitation sequence defined for the entity.";
	help += " A delay time to transfer to the next station may be defined.";
	help += " When an entity enters the Route module, its Station attribute (Entity.Station) is set to the destination station.";
	help += " The entity is then sent to the destination station, using the route time specified.";
	help += " If the station destination is entered as By Sequence, the next station is determined by the entity’s sequence and step within the set (defined by special-purpose attributes Entity.Sequence and Entity.Jobstep, respectively).";
	help += " TYPICAL USES: (1) Send a part to its next processing station based on its routing slip;";
	help += " (2) Send an account balance call to an account agent; (3) Send restaurant customers to a specific table";
	info->setDescriptionHelp(help);
	return info;
}

void Route::_createAttachedAttributes() {
	_attachedAttributesInsert({"Entity.TotalTransferTime", "Entity.Station", "Entity.Sequence", "Entity.SequenceStep"});
}

bool Route::_check(std::string& errorMessage) {
	// include StatisticsCollector needed in EntityType
	std::list<ModelDataDefinition*>* enttypes = _parentModel->getDataManager()->getDataDefinitionList(Util::TypeOf<EntityType>())->list();
	for (ModelDataDefinition* modeldatum : *enttypes) {
		if (modeldatum->isReportStatistics())
			static_cast<EntityType*> (modeldatum)->addGetStatisticsCollector(modeldatum->getName() + ".TransferTime"); // force create this CStat before simulation starts
	}
	bool resultAll = true;
	resultAll &= _parentModel->checkExpression(_routeTimeExpression, "Route time expression", errorMessage);
	if (this->_routeDestinationType == Route::DestinationType::Station) {
		if (this->_stationExpression != "") {
			resultAll &= _parentModel->checkExpression(_stationExpression, "Station Expression", errorMessage);
		} else {
			resultAll &= _parentModel->getDataManager()->check(Util::TypeOf<Station>(), _station, "Station", errorMessage);
			if (resultAll) {
				resultAll &= _station->getEnterIntoStationComponent() != nullptr;
				if (!resultAll) {
                    errorMessage.append("Station has no component to enter into it");
				}
			}
		}
	}
	if (this->_routeDestinationType == Route::DestinationType::Label) {
		resultAll &= _parentModel->getDataManager()->check(Util::TypeOf<LabelDefinition>(), _label, "LabelDefinition", errorMessage);
		if (resultAll) {
			resultAll &= _label->getEnterIntoLabelComponent() != nullptr;
			if (!resultAll) {
                errorMessage.append("LabelDefinition has no component to enter into it");
			}
		}
	}
	return resultAll;
}

void Route::_createInternalStatisticReporters() {
	if (_reportStatistics) {
		if (_numberIn == nullptr) {
			_numberIn = new Counter(_parentModel, getName() + "." + "CountNumberIn", this);
		}
		if (_numberIn != nullptr) {
			_statisticReporterInsert("CountNumberIn", _numberIn);
		}
	} else {
		_statisticReportersClear();
		_numberIn = nullptr;
	}
}

void Route::_createEditableDataDefinitions() {
	if (_station != nullptr) {
		_optionalEditableDataDefinitionInsert("Station", _station);
	} else {
		_optionalEditableDataDefinitionRemove("Station");
	}
	if (_label != nullptr) {
		_optionalEditableDataDefinitionInsert("LabelDefinition", _label);
	} else {
		_optionalEditableDataDefinitionRemove("LabelDefinition");
	}

}
