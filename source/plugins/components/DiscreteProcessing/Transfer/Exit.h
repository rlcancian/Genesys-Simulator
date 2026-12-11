/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   Exit.h
 * Author: rlcancian
 *
 * Created on 11 de Setembro de 2019, 13:15
 */

#ifndef EXIT_H
#define EXIT_H

#include "../../../../kernel/simulator/model/ModelComponent.h"
#include "../../../data/DiscreteProcessing/Transportation/Conveyor.h"

/*!
Exit module
DESCRIPTION
The Exit module releases the entity’s cells on the specified conveyor. If another entity
is waiting in queue for the conveyor at the same station when the cells are released, it
will then access the conveyor.
TYPICAL USES
* Cases exit a conveyor for packing
* Bad parts are removed from the conveyor and disposed
* Passengers remove luggage from the baggage claim conveyor
PROMPTS
Prompt Description
Name Unique name of the module that will be displayed in the
flowchart.
Conveyor Name Name of the conveyor on which the entity will exit. If left blank,
the previously accessed conveyor is assumed.
# of Cells Number of contiguous conveyor cells the entity will relinquish.
 */
class Exit : public ModelComponent {
public: // constructors
	Exit(Model* model, std::string name = "");
	virtual ~Exit() = default;
public: // virtual
	virtual std::string show() override;
public: // static
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelComponent* LoadInstance(Model* model, GenesysKernel::PersistenceRecord *fields);
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");
public:
	void setConveyor(Conveyor* conveyor);
	Conveyor* getConveyor() const;
	void setQuantityExpression(std::string quantityExpression);
	std::string getQuantityExpression() const;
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
	std::string _quantityExpression = "1";
private: // attributes 1:n
};


#endif /* EXIT_H */
