/*
 * Click nbfs://nbhost/SystemFileSystem/Templates/Licenses/license-default.txt to change this license
 * Click nbfs://nbhost/SystemFileSystem/Templates/cppFiles/class.h to edit this template
 */

/*
 * File:   SignalData.h
 * Author: rlcancian
 *
 * Created on 25 de maio de 2022, 14:37
 */

#ifndef SIGNALDATA_H
#define SIGNALDATA_H

#include "../../../../kernel/simulator/model/ModelDataDefinition.h"
#include "../../../../kernel/simulator/model/ModelComponent.h"
#include "kernel/util/List.h"

class SignalData : public ModelDataDefinition {
public:
	typedef std::function<unsigned int(SignalData*) > SignalDataEventHandler; //< Returns the total number of freed entities.
	typedef std::pair<SignalDataEventHandler, ModelComponent*> PairSignalDataEventHandler;
	template<typename Class>
	static SignalDataEventHandler SetSignalDataEventHandler(unsigned int (Class::*function)(SignalData*), Class * object) {
		return std::bind(function, object, std::placeholders::_1);
	}
public:
	SignalData(Model* model, std::string name = "");
	virtual ~SignalData() override;
public: // static
	static ModelDataDefinition* LoadInstance(Model* model, GenesysKernel::PersistenceRecord *fields);
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");
public: //virtual
	virtual std::string show() override;
public:
	unsigned int generateSignal(double signalValue, unsigned int limit);
	void addSignalDataEventHandler(SignalDataEventHandler eventHandler, ModelComponent* component);
	void removeSignalDataEventHandler(ModelComponent* component);
	bool hasSignalDataEventHandler(ModelComponent* component) const;
	unsigned int remainsToLimit() const;
	void decreaseRemainLimit();

protected: // must be overriden
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord *fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord *fields, bool saveDefaultValues) override;
protected: // could be overriden .
	virtual bool _check(std::string& errorMessage) override;
	virtual void _initBetweenReplications() override;
	//virtual void _createInternalAndAttachedData();
	//virtual ParserChangesInformation* _getParserChangesInformation();

protected:
	// virtual void _createInternalStatisticReporters() override;
	// virtual void _createNonEditableDataDefinitions() override;
	// virtual void _createEditableDataDefinitions() override;
	// virtual void _createAttachedAttributes() override;

private: // methods
	unsigned int  _notifySignalDataEventHandlers(); //!< Notify observer classes that some of the resource capacity has been released. It is useful for allocation components (such as Seize) to know when an entity waiting into a queue can try to seize the resource again
private: //1::1
	unsigned int _remainsToLimit = 0;
private: //1::n
	GenesysKernel::List<PairSignalDataEventHandler*>* _signalDataEventHandlers = new GenesysKernel::List<PairSignalDataEventHandler*>();
};

#endif /* SIGNALDATA_H */
