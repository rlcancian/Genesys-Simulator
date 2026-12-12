/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   StatisticsCollector.h
 * Author: rafael.luiz.cancian
 *
 * Created on 30 de Agosto de 2018, 17:24
 */

#ifndef STATISTICSCOLLECTOR_H
#define STATISTICSCOLLECTOR_H

#include "../model/ModelDataDefinition.h"
#include "../../statistics/Statistics_if.h"
#include "../model/ModelDataManager.h"
#include "../Plugin.h"

#include <vector>

namespace Plugins {

/*!
 The StatisticsCollector is the ModelDataDefinition responsible for collecting data from the model (using the Collector) and simultaneouly keeping statistics updated (using the Statistics)
 */
class StatisticsCollector : public ModelDataDefinition {//, public Statistics_if {
public:
	StatisticsCollector(Model* model, std::string name = "", ModelDataDefinition* parent = nullptr, bool insertIntoModel = true);
	virtual ~StatisticsCollector() override;
public:
	virtual std::string show() override;
public:
	/*!
	 * \brief getParent
	 * \return
	 */
	ModelDataDefinition* getParent() const;
	/*!
	 * \brief getStatistics
	 * \return
	 */
	GenesysKernel::Statistics_if* getStatistics() const;

public:
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelDataDefinition* LoadInstance(Model* model, GenesysKernel::PersistenceRecord *fields);
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");

protected:
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord *fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord *fields, bool saveDefaultValues) override;
protected:
	virtual bool _check(std::string& errorMessage) override;

private:
	void _initStaticsAndCollector();
	void _addOwnedResponse(GenesysKernel::SimulationResponse* response);
private:
	ModelDataDefinition* _parent;
	GenesysKernel::Statistics_if* _statistics = nullptr;
	std::vector<GenesysKernel::SimulationResponse*> _ownedResponses;
};

} // namespace Plugins

#endif /* STATISTICSCOLLECTOR_H */
