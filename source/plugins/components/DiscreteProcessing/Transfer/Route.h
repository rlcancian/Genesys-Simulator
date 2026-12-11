/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   Route.h
 * Author: rlcancian
 *
 * Created on 03 de Junho de 2019, 15:15
 */

#ifndef ROUTE_H
#define ROUTE_H

#include "../../../../kernel/simulator/model/ModelComponent.h"
#include "../../../../kernel/simulator/essentialPlugins/Counter.h"
#include "../../../data/DiscreteProcessing/Transfer/Station.h"
#include "../../../data/DiscreteProcessing/Transfer/Sequence.h"
#include "../../../data/DiscreteProcessing/Transfer/LabelDefinition.h"
#include "../../../../kernel/util/Util.h"

/*!
Route module
DESCRIPTION
The Route module transfers an entity to a specified station or the next station in the
station visitation sequence defined for the entity. A delay time to transfer to the next
station may be defined. 
When an entity enters the Route module, its Station attribute (Entity.Station) is set to
the destination station. The entity is then sent to the destination station, using the
route time specified.
If the station destination is entered as By Sequence, the next station is determined by
the entity’s sequence and step within the set (defined by special-purpose attributes
Entity.Sequence and Entity.Jobstep, respectively).
TYPICAL USES
 * Send a part to its next processing station based on its routing slip
 * Send an account balance call to an account agent
 * Send restaurant customers to a specific table
PROMPTS
Prompt Description
Name Unique name of the module that will be displayed in the
flowchart.
Route Time Travel time from the entity’s current location to the destination
station.
Units Time units for route-time parameters.
Destination Type Method for determining the entity destination location. Selection
of By Sequence requires that the entity has been assigned a
sequence name and that the sequence itself has been defined.
Station Name Name of the individual destination station.
Attribute Name Name of the attribute that stores the station name to which
entities will route.
Expression Expression that is evaluated to the station name where entities
will route.
 */
class Route : public ModelComponent {
public:

	enum class DestinationType : int {
		Station = 0, Sequence = 1, Label = 2, num_elements = 3
	};
public:
	static std::string convertEnumToStr(DestinationType type);
public:
	Route(Model* model, std::string name = "");
	virtual ~Route() = default;
public:
	virtual std::string show() override;
public:
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelComponent* LoadInstance(Model* model, GenesysKernel::PersistenceRecord *fields);
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");
public:
	void setStationName(std::string stationName);
	void setStation(Station* _station);
	Station* getStation() const;
	void setStationExpression(std::string _stationExpression);
	std::string getStationExpression() const;
	void setRouteTimeExpression(std::string _routeTimeExpression);
	void setRouteTimeExpression(std::string _routeTimeExpression, GenesysKernel::Util::TimeUnit _routeTimeTimeUnit);
	std::string getRouteTimeExpression() const;
	void setRouteTimeTimeUnit(GenesysKernel::Util::TimeUnit _routeTimeTimeUnit);
	GenesysKernel::Util::TimeUnit getRouteTimeTimeUnit() const;
	void setRouteDestinationType(DestinationType _routeDestinationType);
	Route::DestinationType getRouteDestinationType() const;
	void setLabel(LabelDefinition* _label);
	LabelDefinition* getLabel() const;
protected:
	virtual void _onDispatchEvent(Entity* entity, unsigned int inputPortNumber) override;
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord *fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord *fields, bool saveDefaultValues) override;
protected:
	//virtual void _initBetweenReplications();
	virtual bool _check(std::string& errorMessage) override;

protected:
	 virtual void _createInternalStatisticReporters() override;
	// virtual void _createNonEditableDataDefinitions() override;
	 virtual void _createEditableDataDefinitions() override;
	 virtual void _createAttachedAttributes() override;
	// virtual void _createInternalAndAttachedData() override;

protected:

private:

	const struct DEFAULT_VALUES {
		const std::string routeTimeExpression = "0.0";
		const std::string stationExpression = "";
		const GenesysKernel::Util::TimeUnit routeTimeTimeUnit = GenesysKernel::Util::TimeUnit::second;
		const Route::DestinationType routeDestinationType = DestinationType::Station;
	} DEFAULT;
	std::string _routeTimeExpression = DEFAULT.routeTimeExpression;
	std::string _stationExpression = DEFAULT.stationExpression;
	GenesysKernel::Util::TimeUnit _routeTimeTimeUnit = DEFAULT.routeTimeTimeUnit;
	Route::DestinationType _routeDestinationType = DEFAULT.routeDestinationType;
private: // association
	Station* _station = nullptr;
	LabelDefinition* _label = nullptr;
private: // internal elements
        Plugins::Counter* _numberIn = nullptr;
};

#endif /* ROUTE_H */
