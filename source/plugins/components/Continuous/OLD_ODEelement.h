/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   ODE.h
 * Author: rlcancian
 *
 * Created on 13 de Junho de 2019, 19:12
 */

#ifndef OLD_ODEELEMENT_H
#define OLD_ODEELEMENT_H

#include "../../../kernel/simulator/model/ModelDataDefinition.h"
#include "kernel/simulator/model/ModelDataManager.h"
#include "kernel/simulator/Plugin.h"
#include "../../../kernel/util/List.h"

class ODEfunction {
public:
    ODEfunction(std::string expression, double initialPoint, double initialValue) {
        this->expression = expression;
        this->initialPoint = initialPoint;
        this->initialValue = initialValue;
    }
    std::string expression;
    double initialPoint;
    double initialValue;
};

class OLD_ODEelement : public ModelDataDefinition {
public:
    OLD_ODEelement(Model* model, std::string name = "");
    virtual ~OLD_ODEelement() = default;
public:
    virtual std::string show() override;
public:
    static GenesysKernel::PluginInformation* GetPluginInformation();
    static ModelDataDefinition* LoadInstance(Model* model, GenesysKernel::PersistenceRecord *fields);
    static ModelDataDefinition* NewInstance(Model* model, std::string name = "");
public:
    double solve();
    void setStepH(double _h);
    double getStepH() const;
    void setEndTime(double _endTime);
    double getEndTime() const;
    GenesysKernel::List<ODEfunction*>* getODEfunctions() const;
    void addODEfunction(ODEfunction* newFunction);
    void removeODEfunction(ODEfunction* function);
protected: // must be overriden
    virtual bool _loadInstance(GenesysKernel::PersistenceRecord *fields) override;
    virtual void _saveInstance(GenesysKernel::PersistenceRecord *fields, bool saveDefaultValues) override;
    virtual bool _check(std::string& errorMessage) override;

protected:
	// virtual void _createInternalStatisticReporters() override;
	// virtual void _createNonEditableDataDefinitions() override;
	// virtual void _createEditableDataDefinitions() override;
	// virtual void _createAttachedAttributes() override;

private:

private:
    GenesysKernel::List<ODEfunction*>* _ODEfunctions = new GenesysKernel::List<ODEfunction*>();
    double _stepH = 0.1;
    double _endTime;
};

#endif /* OLD_ODEELEMENT_H */
