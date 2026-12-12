/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   Remove.h
 * Author: rlcancian
 *
 * Created on 03 de Junho de 2019, 15:20
 */

#ifndef REMOVE_H
#define REMOVE_H

#include "../../../../kernel/simulator/model/ModelComponent.h"

/*!
 * \brief Removes one or more entities at a given rank (or rank range) from
 * a Queue or an EntityGroup and forwards them.
 *
 * Arena correspondence: the "Remove module" (Rockwell Automation, *Getting
 * Started with Arena*, "The Advanced Process Panel", p. 61), which removes
 * a single entity at one rank from a queue.
 *
 * Known difference from Arena (broader, not narrower): `RemoveFromType`
 * (`QUEUE/ENTITYGROUP`) also supports removing from an EntityGroup, and
 * `_removeStartRank`/`_removeEndRank` support a rank *range* rather than
 * Arena's single-rank-only removal. PickUp (in this same directory) reuses
 * this class for Arena's "Pickup module".
 */
class Remove : public ModelComponent {
public:

	enum class RemoveFromType : int {
		QUEUE = 0, ENTITYGROUP = 1, num_elements = 2
	};
public:
	static std::string convertEnumToStr(RemoveFromType type);
public: // constructors
	Remove(Model* model, std::string name = "");
	virtual ~Remove() = default;
public: // virtual
	virtual std::string show() override;
public:
	void setRemoveStartRank(std::string _removeFromRank);
	std::string getRemoveStartRank() const;
    void setRemoveEndRank(std::string _removeEndRank);
    std::string getRemoveEndRank() const;	
	void setRemoveFromType(Remove::RemoveFromType _removeFromType);
	Remove::RemoveFromType getRemoveFromType() const;
	void setRemoveFrom(ModelDataDefinition* _removeFrom);
	ModelDataDefinition* getRemoveFrom() const;

public: // static
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelComponent* LoadInstance(Model* model, GenesysKernel::PersistenceRecord *fields);
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");
protected:
	Remove(Model* model, std::string name, std::string pluginTypeName);
protected: // must be overriden 
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord *fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord *fields, bool saveDefaultValues) override;
	virtual void _onDispatchEvent(Entity* entity, unsigned int inputPortNumber) override;
protected: // could be overriden by derived classes
	virtual bool _check(std::string& errorMessage) override;
	/*! This method returns all changes in the parser that are needed by plugins of this ModelDatas. When connecting a new plugin, ParserChangesInformation are used to change parser source code, whch is after compiled and dinamically linked to to simulator kernel to reflect the changes */
	//virtual ParserChangesInformation* _getParserChangesInformation();
	//virtual void _initBetweenReplications();
protected:
	// virtual void _createInternalStatisticReporters() override;
	// virtual void _createNonEditableDataDefinitions() override;
	virtual void _createEditableDataDefinitions() override;
	// virtual void _createAttachedAttributes() override;
	/*! This method is necessary only for those components that instantiate internal elements that must exist before simulation starts and even before model checking. That's the case of components that have internal StatisticsCollectors, since others components may refer to them as expressions (as in "TVAG(ThisCSTAT)") and therefore the modeldatum must exist before checking such expression */
	// virtual void _createInternalAndAttachedData() override;
	//virtual void _addSimulationControl(GenesysKernel::SimulationControl* property);

protected:

private: // methods
private: // attributes 1:1

	const struct DEFAULT_VALUES {
		const Remove::RemoveFromType removeFromType = Remove::RemoveFromType::QUEUE;
		const std::string removeStartRank = "";
		const std::string removeEndRank = "";
	} DEFAULT;
	ModelDataDefinition* _removeFrom = nullptr;
	Remove::RemoveFromType _removeFromType = DEFAULT.removeFromType;
	std::string _removeStartRank = DEFAULT.removeStartRank;
	std::string _removeEndRank = DEFAULT.removeStartRank;
	//std::string _removeFromRank = DEFAULT.removeFromRank;

private: // attributes 1:n
};


#endif /* REMOVE_H */
