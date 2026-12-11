/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   DiffEquations.h
 * Author: Prof. Rafael Luiz Cancian, Dr. Eng.
 *
 * Created on
 */

#pragma once

#include "../../../kernel/simulator/model/ModelComponent.h"
#include "../../../kernel/util/List.h"
#include "../../data/ExternalIntegration/CppCompiler.h"

//extern "C" typedef void (*initBetweenReplications_t)(Model* model);
extern "C" typedef void (*diffEquationsOnDispatchEvent_t)(double* stateVars, int n, double t0, double tTarget, double step);

/*!
 This component ...
 */
class DiffEquations : public ModelComponent {
public: //! constructors
	DiffEquations(Model* model, std::string name = "");
	virtual ~DiffEquations() override;

public: //! new public user methods for this component
	CppCompiler* getCppCompiler() const;
	GenesysKernel::List<std::string> *getEquations() const; //!< equations should be in terms of state variable names and t
	GenesysKernel::List<std::string> *getStateVariableNames() const;
	double getprecision() const;
	void setPrecision(double newPrecision);
	double getmaxSteps() const;
	void setMaxSteps(double newMaxSteps);
	double getfinalTime() const;
	void setFinalTime(double newFinalTime);
	GenesysKernel::List<double> *getvaluesOnFinalTime() const;

public: //! virtual public methods
	virtual std::string show() override;

public: //! static public methods that must have implementations (Load and New just the same. GetInformation must provide specific infos for the new component
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelComponent* LoadInstance(Model* model, GenesysKernel::PersistenceRecord *fields);
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");

protected: //! virtual protected method that must be overriden
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord *fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord *fields, bool saveDefaultValues) override;
	virtual void _onDispatchEvent(Entity* entity, unsigned int inputPortNumber) override; //!< This method is only for ModelComponents, not ModelDataElements


protected: //! virtual protected methods that could be overriden by derived classes, if needed
	/*! This method is called by ModelChecker during model check. The component should check itself to verify if user parameters are ok (ex: correct syntax for the parser) and everithing in its parameters allow the model too run without errors in this component */
	virtual bool _check(std::string& errorMessage) override;
	/*! This method returns all changes in the parser that are needed by plugins of this ModelDatas. When connecting a new plugin, ParserChangesInformation are used to change parser source code, whch is after compiled and dinamically linked to to simulator kernel to reflect the changes */
	// virtual ParserChangesInformation* _getParserChangesInformation();
	/*! This method is called by ModelSimulation when initianting the replication. The model should set all value for a new replication (Ex: setting back to 0 any internal counter, clearing lists, etc. */
	//virtual void _initBetweenReplications();
	/*! This method is not used yet. It should be usefull for new UIs */
	// virtual void _addSimulationControl(GenesysKernel::SimulationControl* property);
protected:
	// virtual void _createInternalStatisticReporters() override;
	// virtual void _createNonEditableDataDefinitions() override;
	virtual void _createEditableDataDefinitions() override;
	// virtual void _createAttachedAttributes() override;

protected:

private: //! new private user methods
	DiffEquations(Model* model, std::string name, bool createOwnedCompiler);
	GenesysKernel::List<std::string> *_equations = new GenesysKernel::List<std::string>();
	GenesysKernel::List<std::string> *_stateVariableNames = new GenesysKernel::List<std::string>();
	GenesysKernel::List<double> *_valuesOnFinalTime = new GenesysKernel::List<double>();
	// pointers to functions on a shared libraty
	diffEquationsOnDispatchEvent_t dispatchEvent_SharedLibHandler;
	//initBetweenReplications_t initBetweenReplications_SharedLibHandler;
	// ...


private: //! Attributes that should be loaded or saved with this component (Persistent Fields)

	// Default values for the attributes. Used on initing, loading and saving
	const struct DEFAULT_VALUES {
		const double precision = 1e-6;
		const double maxSteps = 1e3;
		const double finalTime = 1.0;
	} DEFAULT;
	double _precision = DEFAULT.precision;
	double _maxSteps = DEFAULT.maxSteps;
	double _finalTime = DEFAULT.finalTime;

private: //! internal DataElements (Composition)
	CppCompiler *_cppCompiler = nullptr;

private: //! attached DataElements (Agrregation)
};
