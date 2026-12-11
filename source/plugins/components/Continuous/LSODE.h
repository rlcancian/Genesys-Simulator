/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   LSODE.h
 * Author: rlcancian
 *
 * Created on 22 de Outubro de 2019, 22:28
 */

#ifndef LSODE_H
#define LSODE_H

#include "../../../kernel/simulator/model/ModelComponent.h"
#include "../../../kernel/util/List.h"
#include "../../data/DiscreteProcessing/Logic/Formula.h"
#include "../../data/DiscreteProcessing/Logic/Variable.h"

/*!
 This component ...
 */
class LSODE : public ModelComponent {
public: // constructors
	LSODE(Model* model, std::string name = "");
	virtual ~LSODE() override;
public: // virtual
	virtual std::string show() override;
public: // static
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelComponent* LoadInstance(Model* model, GenesysKernel::PersistenceRecord *fields);
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");
public: // g&s
	void setTimeVariable(Variable* _timeVariable);
	Variable* getTimeVariable() const;
	void setStep(double _step);
	double getStep() const;
	void setVariable(Variable* _variables);
	Variable* getVariable() const;
	GenesysKernel::List<std::string>* getDiffEquations() const;
	void addDiffEquation(std::string newDiffEquation);
    void removeDiffEquation(std::string diffEquation);
	void setFilename(std::string filename);
	std::string getFileName() const;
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
	//virtual void _createInternalAndAttachedData();

protected:

private: // methods
	bool _doStep();
private: // attributes 1:1

	const struct DEFAULT_VALUES {
		const std::string filename = "";
		const double step = 0.0;
	} DEFAULT;
	GenesysKernel::List<std::string>* _diffEquations = new GenesysKernel::List<std::string>();
	Variable* _variable = nullptr;
	Variable* _timeVariable = nullptr;
	std::string _filename = DEFAULT.filename;
	double _step = DEFAULT.step;
private: // attributes 1:n
};

#endif /* LSODE_H */
