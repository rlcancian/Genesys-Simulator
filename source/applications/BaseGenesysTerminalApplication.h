/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   BaseGenesysTerminalApplication.h
 * Author: rlcancian
 *
 * Created on 3 de Setembro de 2019, 16:25
 */

#ifndef BaseGenesysTerminalApplication_H
#define BaseGenesysTerminalApplication_H

#include "GenesysApplication_if.h"
#include "kernel/simulator/TraceManager.h"
#include "kernel/simulator/OnEventManager.h"
#include "kernel/simulator/PluginManager.h"
#include "../kernel/simulator/model/Model.h"

#include <thread>

class BaseGenesysTerminalApplication : public GenesysApplication_if {
public:
	BaseGenesysTerminalApplication();
	virtual ~BaseGenesysTerminalApplication() = default;
public:
	virtual int main(int argc, char** argv) override;
	virtual void Simulate(Simulator* genesys, Model* model, GenesysKernel::PluginManager *plugins);
public:
	void setDefaultTraceHandlers(GenesysKernel::TraceManager* tm);
	void setDefaultEventHandlers(GenesysKernel::OnEventManager* oem); /*!< Add default method to handle simulator events so information is plotted to output screen */
protected:
	// default Trace Handlers
	virtual void traceHandler(GenesysKernel::TraceEvent e);
	virtual void traceErrorHandler(GenesysKernel::TraceErrorEvent e);
	virtual void traceReportHandler(GenesysKernel::TraceEvent e);
	virtual void traceSimulationHandler(GenesysKernel::TraceSimulationEvent e);
	// default Event Handlers
	virtual void onAfterProcessEventHandler(GenesysKernel::SimulationEvent* re);
	virtual void onBreakpointHandler(GenesysKernel::SimulationEvent* re);
	virtual void onEntityCreateHandler(GenesysKernel::SimulationEvent* re);
	virtual void onEntityMoveHandler(GenesysKernel::SimulationEvent* re);
	virtual void onSimulationStartHandler(GenesysKernel::SimulationEvent* re);
	virtual void onReplicationStepHandler(GenesysKernel::SimulationEvent* re);
	virtual void onReplicationStartHandler(GenesysKernel::SimulationEvent* re);
	virtual void onProcessEventHandler(GenesysKernel::SimulationEvent* re);
	virtual void onReplicationEndHandler(GenesysKernel::SimulationEvent* re);
	virtual void onSimulationEndHandler(GenesysKernel::SimulationEvent* re);
	virtual void onSimulationPausedHandler(GenesysKernel::SimulationEvent* re);
	virtual void onSimulationResumeHandler(GenesysKernel::SimulationEvent* re);
	virtual void onEntityRemoveHandler(GenesysKernel::SimulationEvent* re);
private:

};

#endif /* BaseGenesysTerminalApplication_H */

