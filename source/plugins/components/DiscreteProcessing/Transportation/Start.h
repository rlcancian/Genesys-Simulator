/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   Start.h
 * Author: rlcancian
 *
 * Created on 11 de Setembro de 2019, 13:15
 */

#ifndef START_H
#define START_H

#include "../../../../kernel/simulator/model/ModelComponent.h"
#include "../../../data/DiscreteProcessing/Transportation/Conveyor.h"

/*!
Start module
DESCRIPTION
The Start module changes the status of a conveyor from inactive to active. The
conveyor may have been deactivated from either the Stop module or by initially
being set to inactive at the start of the simulation. The velocity of the conveyor may
be changed permanently when the conveyor is started.
TYPICAL USES
* Start a bottling conveyor after scheduled maintenance
* Start a baggage claim conveyor when bags have arrived
PROMPTS
Prompt Description
Name Unique name of the module that will be displayed in the
flowchart.
Conveyor Name Name of the conveyor to start.
Velocity Speed of the conveyor once it begins to operate. This value will
change the speed of the conveyor permanently, until it is changed
in another module.
Units Velocity time units.
 */
class Start : public ModelComponent {
public: // constructors
	Start(Model* model, std::string name = "");
	virtual ~Start() = default;
public: // virtual
	virtual std::string show() override;
public: // static
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelComponent* LoadInstance(Model* model, GenesysKernel::PersistenceRecord *fields);
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");
public:
	void setConveyor(Conveyor* conveyor);
	Conveyor* getConveyor() const;
	void setVelocityExpression(std::string velocityExpression);
	std::string getVelocityExpression() const;
protected: // virtual
	virtual void _onDispatchEvent(Entity* entity, unsigned int inputPortNumber) override;
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord *fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord *fields, bool saveDefaultValues) override;
protected: // virtual
	//virtual void _initBetweenReplications();
	// virtual void _createInternalStatisticReporters() override;
	// virtual void _createNonEditableDataDefinitions() override;
	// virtual void _createEditableDataDefinitions() override;
	// virtual void _createAttachedAttributes() override;
	virtual bool _check(std::string& errorMessage) override;

protected:

private: // methods
private: // attributes 1:1
	Conveyor* _conveyor = nullptr;
	std::string _velocityExpression = "";
private: // attributes 1:n
};


#endif /* START_H */
