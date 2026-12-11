/*
 * File:   OptimizerDefaultImpl1.h
 * Author: Genesys Team
 *
 * Created on 12 de Abril de 2026
 */

#ifndef OPTIMIZERDEFAULTIMPL1_H
#define OPTIMIZERDEFAULTIMPL1_H

#include "Optimizer_if.h"
#include <string>

/**
 * @brief Initial concrete scaffold for an OptQuest-like optimizer.
 *
 * @details
 * This class intentionally provides only the public API declaration for the
 * first default implementation.
 *
 * Current status:
 * - interface contract declared;
 * - behavior/algorithm implementation intentionally deferred.
 *
 * Planned behavior:
 * - discover controls/responses from an associated model,
 * - evaluate objective and constraint expressions through parser context,
 * - execute iterative search preserving top feasible solutions.
 */
class OptimizerDefaultImpl1 : public Optimizer_if {
public:
	OptimizerDefaultImpl1();
	virtual ~OptimizerDefaultImpl1();

	OptimizerDefaultImpl1(const OptimizerDefaultImpl1&) = delete;
	OptimizerDefaultImpl1& operator=(const OptimizerDefaultImpl1&) = delete;
	OptimizerDefaultImpl1(OptimizerDefaultImpl1&&) = delete;
	OptimizerDefaultImpl1& operator=(OptimizerDefaultImpl1&&) = delete;

public:
	virtual void setModel(GenesysKernel::Model* model) override;
	virtual bool setModelFilename(const std::string& filename) override;
	virtual GenesysKernel::Model* getModel() const override;
	virtual std::string getModelFilename() const override;

	virtual GenesysKernel::List<GenesysKernel::SimulationControl*>* getAvailableControls() const override;
	virtual GenesysKernel::List<GenesysKernel::SimulationResponse*>* getAvailableResponses() const override;
	virtual void setSelectedControls(GenesysKernel::List<GenesysKernel::SimulationControl*>* controls) override;
	virtual void setSelectedResponses(GenesysKernel::List<GenesysKernel::SimulationResponse*>* responses) override;
	virtual GenesysKernel::List<GenesysKernel::SimulationControl*>* getSelectedControls() const override;
	virtual GenesysKernel::List<GenesysKernel::SimulationResponse*>* getSelectedResponses() const override;

	virtual void addObjective(const ObjectiveDefinition& objective) override;
	virtual void clearObjectives() override;
	virtual GenesysKernel::List<ObjectiveDefinition>* getObjectives() const override;

	virtual void addConstraint(const ConstraintDefinition& constraint) override;
	virtual void clearConstraints() override;
	virtual GenesysKernel::List<ConstraintDefinition>* getConstraints() const override;

	virtual void setSettings(const OptimizationSettings& settings) override;
	virtual OptimizationSettings getSettings() const override;
	virtual bool checkReady(std::string* message = nullptr) const override;

	virtual bool start() override;
	virtual bool step() override;
	virtual bool pause() override;
	virtual bool resume() override;
	virtual bool stop() override;

	virtual ExecutionState getExecutionState() const override;
	virtual unsigned int getCurrentIteration() const override;
	virtual unsigned int getTotalSimulations() const override;
	virtual GenesysKernel::List<SolutionSummary>* getBestSolutions() const override;
	virtual const SolutionSummary* getCurrentBestSolution() const override;
	virtual void resetResults() override;

private:
	void _clearRuntimeState();
	void _refreshAvailableElementsFromModel();
	void _copyControlList(GenesysKernel::List<GenesysKernel::SimulationControl*>* source, GenesysKernel::List<GenesysKernel::SimulationControl*>* target);
	void _copyResponseList(GenesysKernel::List<GenesysKernel::SimulationResponse*>* source, GenesysKernel::List<GenesysKernel::SimulationResponse*>* target);
	bool _hasEnabledObjective() const;
	void _updateReadyState();

private:
	GenesysKernel::Model* _model = nullptr;
	std::string _modelFilename;
	GenesysKernel::List<GenesysKernel::SimulationControl*>* _availableControls = nullptr;
	GenesysKernel::List<GenesysKernel::SimulationResponse*>* _availableResponses = nullptr;
	GenesysKernel::List<GenesysKernel::SimulationControl*>* _selectedControls = nullptr;
	GenesysKernel::List<GenesysKernel::SimulationResponse*>* _selectedResponses = nullptr;
	GenesysKernel::List<ObjectiveDefinition>* _objectives = nullptr;
	GenesysKernel::List<ConstraintDefinition>* _constraints = nullptr;
	GenesysKernel::List<SolutionSummary>* _bestSolutions = nullptr;
	OptimizationSettings _settings;
	ExecutionState _executionState = ExecutionState::NOT_READY;
	unsigned int _currentIteration = 0;
	unsigned int _totalSimulations = 0;
	std::string _lastErrorMessage;
	const SolutionSummary* _currentBestSolution = nullptr;
};

#endif /* OPTIMIZERDEFAULTIMPL1_H */
