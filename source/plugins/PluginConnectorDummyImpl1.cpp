/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   PluginConnectorDummyImpl1.cpp
 * Author: rlcancian
 *
 * Created on 9 de Setembro de 2019, 19:24
 */

#include "PluginConnectorDummyImpl1.h"
#include "kernel/simulator/Plugin.h"

using namespace GenesysKernel;

// Model Components

#include "plugins/components/WholeCellModeling/CellDivisionEvent.h"
#include "plugins/components/WholeCellModeling/CellCycleCheckpointComponent.h"
#include "plugins/components/WholeCellModeling/CellFateDecisionComponent.h"
#include "plugins/components/WholeCellModeling/CellGrowthComponent.h"
#include "plugins/components/WholeCellModeling/CompartmentExchangeComponent.h"
#include "plugins/components/WholeCellModeling/EukaryoticCellCycleComponent.h"
#include "plugins/components/WholeCellModeling/PathwayStressResponseComponent.h"
#include "plugins/components/WholeCellModeling/BioStateProjectionComponent.h"
#include "plugins/components/WholeCellModeling/MetabolicStateProjectionComponent.h"
#include "plugins/components/WholeCellModeling/FtsZPolymerizationComponent.h"
#include "plugins/components/WholeCellModeling/MetabolicSubmodelComponent.h"
#include "plugins/components/WholeCellModeling/ResourceAllocationComponent.h"
#include "plugins/components/WholeCellModeling/StochasticReactionComponent.h"
#include "plugins/components/BiochemicalSimulation/BioSimulate.h"
#include "plugins/components/BiochemicalSimulation/MetabolicFluxBalance.h"
#include "plugins/components/WholeCellModeling/StochasticTranscription.h"
#include "plugins/components/WholeCellModeling/StochasticTranslation.h"
#include "plugins/components/DiscreteProcessing/Transportation/Access.h"
#include "plugins/components/DiscreteProcessing/Logic/Assign.h"
#include "plugins/components/DiscreteProcessing/Grouping/Batch.h"
#include "plugins/components/DiscreteProcessing/Synchronization/Buffer.h"
#include "plugins/components/ModalModel/CellularAutomataComp.h"
#include "plugins/components/DiscreteProcessing/Synchronization/Clone.h"
#include "plugins/components/ExternalIntegration/CppForG.h"
#include "plugins/components/ExternalIntegration/PythonForG.h"
#include "plugins/components/AI/AIAssistant.h"
#include "plugins/components/DiscreteProcessing/SourceSink/Create.h"
#include "plugins/components/DiscreteProcessing/Logic/Decide.h"
#include "plugins/components/ModalModel/ModalModel.h"
#include "plugins/components/DiscreteProcessing/Allocation/Delay.h"
#include "plugins/components/Continuous/DiffEquations.h"
#include "plugins/components/DiscreteProcessing/SourceSink/Dispose.h"
#include "plugins/components/DiscreteProcessing/Decisions/DropOff.h"
#include "plugins/components/Template/TemplateComponent.h"
#include "plugins/components/DiscreteProcessing/Transfer/Enter.h"
#include "plugins/components/DiscreteProcessing/Transfer/Exit.h"
#include "plugins/components/DiscreteProcessing/Transfer/Leave.h"
#include "plugins/components/DiscreteProcessing/Transfer/Label.h"
#include "plugins/components/DiscreteProcessing/Transfer/Goto.h"
#include "plugins/components/DiscreteProcessing/Transfer/Gosub.h"
#include "plugins/components/DiscreteProcessing/Transfer/Return.h"
#include "plugins/components/DiscreteProcessing/Transfer/Move.h"
#include "plugins/components/DiscreteProcessing/Synchronization/Match.h"
#include "plugins/components/AnalyticalModeling/MarkovChain.h"
//#include "../../plugins/components/Octave.h"
#include "plugins/components/DiscreteProcessing/Transfer/PickStation.h"
#include "plugins/components/DiscreteProcessing/Decisions/PickUp.h"
#include "plugins/components/DiscreteProcessing/Allocation/Seize.h"
#include "plugins/components/DiscreteProcessing/Logic/Read.h"
#include "plugins/components/DiscreteProcessing/Allocation/Release.h"
#include "plugins/components/DiscreteProcessing/Decisions/Remove.h"
#include "plugins/components/DiscreteProcessing/Allocation/Process.h"
#include "plugins/components/DiscreteProcessing/Logic/Record.h"
#include "plugins/components/DiscreteProcessing/Transfer/Route.h"
#include "plugins/components/ExternalIntegration/RSimulator.h"
#include "plugins/components/DiscreteProcessing/Transportation/Start.h"
#include "plugins/components/DiscreteProcessing/Decisions/Search.h"
#include "plugins/components/DiscreteProcessing/Synchronization/Signal.h"
#include "plugins/components/ElectronicsSimulation/SPICECircuit.h"
#include "plugins/components/ElectronicsSimulation/SPICENode.h"
#include "plugins/components/DiscreteProcessing/Transportation/Stop.h"
#include "plugins/components/DiscreteProcessing/Transfer/Store.h"
#include "plugins/components/DiscreteProcessing/Grouping/Separate.h"
#include "plugins/components/DiscreteProcessing/Logic/Submodel.h"
#include "plugins/components/DiscreteProcessing/Transfer/Unstore.h"
#include "plugins/components/DiscreteProcessing/Synchronization/Wait.h"
#include "plugins/components/DiscreteProcessing/Logic/Write.h"
#include "plugins/components/Continuous/LSODE.h"
#include "plugins/components/Continuous/ContinuousSystemComponent.h"
#include "plugins/components/Continuous/OLD_ODEelement.h"
#include "components/BiochemicalSimulation/BacteriaColony.h"
#include "plugins/components/ModalModel/DefaultNode.h"
#include "plugins/components/ModalModel/PetriPlace.h"


// Model data definitions
#include "plugins/data/WholeCellModeling/BioCompartment.h"
#include "plugins/data/WholeCellModeling/MolecularSpecies.h"
#include "plugins/data/WholeCellModeling/StochasticReactionRule.h"
#include "plugins/data/WholeCellModeling/WholeCellState.h"
#include "plugins/data/BiochemicalSimulation/BioSimulatorRunner.h"
#include "plugins/data/BiochemicalSimulation/BioNetwork.h"
#include "plugins/data/BiochemicalSimulation/BioParameter.h"
#include "plugins/data/BiochemicalSimulation/BioReaction.h"
#include "plugins/data/BiochemicalSimulation/BioSpecies.h"
#include "plugins/data/BiochemicalSimulation/MetabolicNetwork.h"
#include "plugins/data/BiochemicalSimulation/MetabolicReaction.h"
#include "plugins/data/ExternalIntegration/CppCompiler.h"
#include "plugins/data/ExternalIntegration/PythonRuntime.h"
#include "plugins/data/AI/AISupport.h"
#include "plugins/data/Continuous/ODESolver.h"
#include "plugins/data/Template/TemplateDataDefinition.h"
#include "plugins/data/DiscreteProcessing/Grouping/EntityGroup.h"
#include "plugins/data/ModalModel/DefaultNetwork.h"
#include "plugins/data/ModalModel/EFSMNetwork.h"
#include "plugins/data/ModalModel/GraphNode.h"
#include "plugins/data/ModalModel/GraphEdge.h"
#include "plugins/data/ModalModel/GraphNetwork.h"
#include "plugins/data/ModalModel/DirectedGraphNetwork.h"
#include "plugins/data/ModalModel/DirectedAcyclicGraphNetwork.h"
#include "plugins/data/ModalModel/MarkovState.h"
#include "plugins/data/ModalModel/MarkovChainNetwork.h"
#include "plugins/data/ModalModel/CPNTransition.h"
#include "plugins/data/ModalModel/CPNArc.h"
#include "plugins/data/ModalModel/ColoredPetriNetNetwork.h"
#include "plugins/data/Agents/AgentNode.h"
#include "plugins/data/Agents/AgentChannel.h"
#include "plugins/data/Agents/AgentNetwork.h"
#include "plugins/data/Agents/RuleBehavior.h"
#include "plugins/data/Agents/RuleWorldModel.h"
#include "plugins/data/Agents/RuleEnvironment.h"
#include "plugins/data/Agents/LLMBehavior.h"
#include "plugins/data/Agents/LLMWorldModel.h"
#include "plugins/data/Agents/PublicConsultationEnvironment.h"
#include "plugins/data/DiscreteProcessing/Allocation/Failure.h"
#include "plugins/data/DiscreteProcessing/Logic/File.h"
#include "data/DiscreteProcessing/Logic/Formula.h"
#include "plugins/data/BiochemicalSimulation/GroProgram.h"
#include "plugins/data/BiochemicalSimulation/BacteriaSignalGrid.h"
#include "data/DiscreteProcessing/Transfer/LabelDefinition.h"
#include "plugins/data/DiscreteProcessing/Schedule.h"
#include "plugins/data/DiscreteProcessing/Transportation/Distance.h"
#include "plugins/data/DiscreteProcessing/Transportation/Conveyor.h"
#include "plugins/data/DiscreteProcessing/Transfer/Sequence.h"
#include "plugins/data/DiscreteProcessing/Transportation/Segment.h"
#include "data/DiscreteProcessing/Logic/Set.h"
#include "plugins/data/DiscreteProcessing/Synchronization/SignalData.h"
#include "data/ExternalIntegration/SPICERunner.h"
#include "plugins/data/ExternalIntegration/RSimulatorRunner.h"
#include "plugins/data/ExternalIntegration/OctaveRunner.h"
#include "plugins/data/DiscreteProcessing/Transfer/Station.h"
#include "plugins/data/DiscreteProcessing/Transfer/Storage.h"
#include "plugins/data/DiscreteProcessing/Transportation/Transporter.h"
#include "data/DiscreteProcessing/Logic/Variable.h"
//#include "../../plugins/data/Expression.h"
//#include "../../plugins/data/Conveyor.h"
//#include "../../plugins/data/Segment.h"

#include "kernel/util/Util.h"
#include "plugins/components/ModalModel/FSMState.h"

//namespace GenesysKernel {

PluginConnectorDummyImpl1::PluginConnectorDummyImpl1() {
}

Plugin* PluginConnectorDummyImpl1::check(const std::string dynamicLibraryFilename) {
	// Dummy check creates metadata from the built-in plugin table without connecting a library.
	return connect(dynamicLibraryFilename);
}

bool PluginConnectorDummyImpl1::disconnect(const std::string dynamicLibraryFilename) {
	// @TODO: To implement!
	//dynamicLibraryFilename = ""; // just to use ut
	return true;
}

bool PluginConnectorDummyImpl1::disconnect(Plugin* plugin) {
	// @TODO: To implement!
	return true;
}

List<std::string>* PluginConnectorDummyImpl1::find() {
    List<std::string>* filenames = new List<std::string>();
	    filenames->insert("celldivisionevent.so");
	    filenames->insert("cellcyclecheckpointcomponent.so");
	    filenames->insert("cellfatedecisioncomponent.so");
	    filenames->insert("cellgrowthcomponent.so");
    filenames->insert("compartmentexchangecomponent.so");
    filenames->insert("eukaryoticcellcyclecomponent.so");
    filenames->insert("pathwaystressresponsecomponent.so");
    filenames->insert("biostateprojectioncomponent.so");
    filenames->insert("metabolicstateprojectioncomponent.so");
    filenames->insert("biosimulate.so");
    filenames->insert("metabolicfluxbalance.so");
    filenames->insert("ftszpolymerizationcomponent.so");
    filenames->insert("metabolicsubmodelcomponent.so");
    filenames->insert("resourceallocationcomponent.so");
    filenames->insert("biocompartment.so");
    filenames->insert("molecularspecies.so");
    filenames->insert("stochasticreactioncomponent.so");
    filenames->insert("stochasticreactionrule.so");
    filenames->insert("stochastictranscription.so");
    filenames->insert("stochastictranslation.so");
    filenames->insert("wholecellstate.so");
    filenames->insert("aiassistant.so");
    filenames->insert("aisupport.so");
    filenames->insert("assign.so");
    filenames->insert("buffer.so");
    filenames->insert("create.so");
    filenames->insert("dispose.so");
	    filenames->insert("templatecomponent.so");
	    filenames->insert("templatedatadefinition.so");
    filenames->insert("entitygroup.so");
    filenames->insert("failure.so");
    filenames->insert("defaultnetwork.so");
    filenames->insert("efsmnetwork.so");
    filenames->insert("graphnode.so");
    filenames->insert("graphedge.so");
    filenames->insert("graphnetwork.so");
    filenames->insert("directedgraphnetwork.so");
    filenames->insert("directedacyclicgraphnetwork.so");
    filenames->insert("markovstate.so");
    filenames->insert("markovchainnetwork.so");
    filenames->insert("cpntransition.so");
    filenames->insert("cpnarc.so");
    filenames->insert("coloredpetrinetnetwork.so");
    filenames->insert("agentnode.so");
    filenames->insert("agentchannel.so");
    filenames->insert("agentnetwork.so");
    filenames->insert("rulebehavior.so");
    filenames->insert("ruleworldmodel.so");
    filenames->insert("ruleenvironment.so");
    filenames->insert("llmbehavior.so");
    filenames->insert("llmworldmodel.so");
    filenames->insert("publicconsultationenvironment.so");
    filenames->insert("formula.so");
    filenames->insert("groprogram.so");
    filenames->insert("bacteriasignalgrid.so");
    filenames->insert("labeldefinition.so");
    filenames->insert("label.so");
    filenames->insert("goto.so");
    filenames->insert("gosub.so");
    filenames->insert("return.so");
    filenames->insert("queue.so");
    filenames->insert("resource.so");
    filenames->insert("variable.so");
    filenames->insert("batch.so");
    filenames->insert("bacteriacolony.so");
    filenames->insert("bionetwork.so");
    filenames->insert("bioparameter.so");
    filenames->insert("bioreaction.so");
    filenames->insert("biospecies.so");
    filenames->insert("metabolicnetwork.so");
    filenames->insert("metabolicreaction.so");
    filenames->insert("biosimulatorrunner.so");
    filenames->insert("cellularautomata.so");
    filenames->insert("clone.so");
	    filenames->insert("ModalModel.so");
    filenames->insert("decide.so");
    filenames->insert("delay.so");
    filenames->insert("dropoff.so");
    filenames->insert("hold.so");
    filenames->insert("match.so");
    filenames->insert("process.so");
    filenames->insert("pickup.so");
    filenames->insert("remove.so");
    filenames->insert("record.so");
    filenames->insert("release.so");
    filenames->insert("storage.so");
    filenames->insert("separate.so");
    filenames->insert("submodel.so");
    filenames->insert("seize.so");
    filenames->insert("search.so");
    filenames->insert("signal.so");
    filenames->insert("store.so");
    filenames->insert("unstore.so");
    filenames->insert("storage.so");
    filenames->insert("set.so");
    filenames->insert("schedule.so");
    filenames->insert("signaldata.so");
    filenames->insert("diffequations.so");
    filenames->insert("lsode.so");
    filenames->insert("continuoussystemcomponent.so");
    //filenames->insert("finiteelement.so");
    filenames->insert("old_odeelement.so");
    filenames->insert("fsmstate.so");
    //filenames->insert("finitevolume.so");
    filenames->insert("cppcompiler.so");
    filenames->insert("odesolver.so");
    filenames->insert("cppforg.so");
    filenames->insert("pythonruntime.so");
    filenames->insert("pythonforg.so");
    filenames->insert("spicecircuit.so");
    filenames->insert("spicenode.so");
    filenames->insert("spicerunner.so");
    filenames->insert("rsimulatorrunner.so");
    filenames->insert("octave.so");
    filenames->insert("file.so");
    filenames->insert("read.so");
    filenames->insert("write.so");
    filenames->insert("access.so");
    filenames->insert("conveyor.so");
    filenames->insert("defaultnode.so");
    filenames->insert("distance.so");
    filenames->insert("enter.so");
    filenames->insert("exit.so");
    filenames->insert("leave.so");
    filenames->insert("move.so");
    filenames->insert("pickstation.so");
    filenames->insert("petriplace.so");
    filenames->insert("route.so");
    filenames->insert("rsimulator.so");
    filenames->insert("segment.so");
    filenames->insert("start.so");
    filenames->insert("stop.so");
    filenames->insert("station.so");
    filenames->insert("transporter.so");
    filenames->insert("sequence.so");
    /*
    filenames->insert("efsmData.so");
    filenames->insert("efsm.so");
    filenames->insert("fsm_state.so");
    filenames->insert("fsm_transition.so");
    filenames->insert("fsm_modalmodel.so");
    */
    filenames->insert("markovchain.so");
    filenames->insert("resistor.so");
    filenames->insert("vsource.so");
    filenames->insert("vpulse.so");
    filenames->insert("vsine.so");
    filenames->insert("capacitor.so");
    filenames->insert("diode.so");
    filenames->insert("pmos.so");
    filenames->insert("nmos.so");
    filenames->insert("not.so");
    filenames->insert("nor.so");
    filenames->insert("nand.so");
    filenames->insert("and.so");
    filenames->insert("or.so");
    filenames->insert("xor.so");
    filenames->insert("xnor.so");
    return filenames;
}


Plugin* PluginConnectorDummyImpl1::connect(const std::string dynamicLibraryFilename) {
	std::string fn = Util::FilenameFromFullFilename(dynamicLibraryFilename);
	StaticGetPluginInformation GetInfo = nullptr;
    // @TODO: Dummy connections basically does nothing but give access to GenesysKernel::PluginInformation already compiled

	    if (fn == "celldivisionevent.so")
	        GetInfo = &CellDivisionEvent::GetPluginInformation;
	    else if (fn == "cellcyclecheckpointcomponent.so")
	        GetInfo = &CellCycleCheckpointComponent::GetPluginInformation;
	    else if (fn == "cellfatedecisioncomponent.so")
	        GetInfo = &CellFateDecisionComponent::GetPluginInformation;
	    else if (fn == "cellgrowthcomponent.so")
        GetInfo = &CellGrowthComponent::GetPluginInformation;
    else if (fn == "compartmentexchangecomponent.so")
        GetInfo = &CompartmentExchangeComponent::GetPluginInformation;
    else if (fn == "eukaryoticcellcyclecomponent.so")
        GetInfo = &EukaryoticCellCycleComponent::GetPluginInformation;
    else if (fn == "pathwaystressresponsecomponent.so")
        GetInfo = &PathwayStressResponseComponent::GetPluginInformation;
    else if (fn == "biostateprojectioncomponent.so")
        GetInfo = &BioStateProjectionComponent::GetPluginInformation;
    else if (fn == "metabolicstateprojectioncomponent.so")
        GetInfo = &MetabolicStateProjectionComponent::GetPluginInformation;
    else if (fn == "biosimulate.so")
        GetInfo = &BioSimulate::GetPluginInformation;
    else if (fn == "metabolicfluxbalance.so")
        GetInfo = &MetabolicFluxBalance::GetPluginInformation;
    else if (fn == "ftszpolymerizationcomponent.so")
        GetInfo = &FtsZPolymerizationComponent::GetPluginInformation;
    else if (fn == "metabolicsubmodelcomponent.so")
        GetInfo = &MetabolicSubmodelComponent::GetPluginInformation;
    else if (fn == "resourceallocationcomponent.so")
        GetInfo = &ResourceAllocationComponent::GetPluginInformation;
    else if (fn == "biocompartment.so")
        GetInfo = &BioCompartment::GetPluginInformation;
    else if (fn == "molecularspecies.so")
        GetInfo = &MolecularSpecies::GetPluginInformation;
    else if (fn == "stochasticreactioncomponent.so")
        GetInfo = &StochasticReactionComponent::GetPluginInformation;
    else if (fn == "stochasticreactionrule.so")
        GetInfo = &StochasticReactionRule::GetPluginInformation;
    else if (fn == "stochastictranscription.so")
        GetInfo = &StochasticTranscription::GetPluginInformation;
    else if (fn == "stochastictranslation.so")
        GetInfo = &StochasticTranslation::GetPluginInformation;
    else if (fn == "wholecellstate.so")
        GetInfo = &WholeCellState::GetPluginInformation;
    else if (fn == "aiassistant.so")
        GetInfo = &AIAssistant::GetPluginInformation;
    else if (fn == "aisupport.so")
        GetInfo = &AISupport::GetPluginInformation;
    else if (fn == "assign.so")
        GetInfo = &Assign::GetPluginInformation;
    else if (fn == "buffer.so")
        GetInfo = &Buffer::GetPluginInformation;
    else if (fn == "create.so")
        GetInfo = &Create::GetPluginInformation;
    else if (fn == "dispose.so")
        GetInfo = &Dispose::GetPluginInformation;
	else if (fn == "templatecomponent.so" || fn == "dummy.so")
        GetInfo = &TemplateComponent::GetPluginInformation;
	else if (fn == "templatedatadefinition.so" || fn == "dummyelement.so")
        GetInfo = &TemplateDataDefinition::GetPluginInformation;
    else if (fn == "entitygroup.so")
        GetInfo = &EntityGroup::GetPluginInformation;
    else if (fn == "failure.so")
        GetInfo = &Failure::GetPluginInformation;
    else if (fn == "defaultnetwork.so")
        GetInfo = &DefaultNetwork::GetPluginInformation;
    else if (fn == "efsmnetwork.so")
        GetInfo = &EFSMNetwork::GetPluginInformation;
    else if (fn == "graphnode.so")
        GetInfo = &GraphNode::GetPluginInformation;
    else if (fn == "graphedge.so")
        GetInfo = &GraphEdge::GetPluginInformation;
    else if (fn == "graphnetwork.so")
        GetInfo = &GraphNetwork::GetPluginInformation;
    else if (fn == "directedgraphnetwork.so")
        GetInfo = &DirectedGraphNetwork::GetPluginInformation;
    else if (fn == "directedacyclicgraphnetwork.so")
        GetInfo = &DirectedAcyclicGraphNetwork::GetPluginInformation;
    else if (fn == "markovstate.so")
        GetInfo = &MarkovState::GetPluginInformation;
    else if (fn == "markovchainnetwork.so")
        GetInfo = &MarkovChainNetwork::GetPluginInformation;
    else if (fn == "cpntransition.so")
        GetInfo = &CPNTransition::GetPluginInformation;
    else if (fn == "cpnarc.so")
        GetInfo = &CPNArc::GetPluginInformation;
    else if (fn == "coloredpetrinetnetwork.so")
        GetInfo = &ColoredPetriNetNetwork::GetPluginInformation;
    else if (fn == "agentnode.so")
        GetInfo = &AgentNode::GetPluginInformation;
    else if (fn == "agentchannel.so")
        GetInfo = &AgentChannel::GetPluginInformation;
    else if (fn == "agentnetwork.so")
        GetInfo = &AgentNetwork::GetPluginInformation;
    else if (fn == "rulebehavior.so")
        GetInfo = &RuleBehavior::GetPluginInformation;
    else if (fn == "ruleworldmodel.so")
        GetInfo = &RuleWorldModel::GetPluginInformation;
    else if (fn == "ruleenvironment.so")
        GetInfo = &RuleEnvironment::GetPluginInformation;
    else if (fn == "llmbehavior.so")
        GetInfo = &LLMBehavior::GetPluginInformation;
    else if (fn == "llmworldmodel.so")
        GetInfo = &LLMWorldModel::GetPluginInformation;
    else if (fn == "publicconsultationenvironment.so")
        GetInfo = &PublicConsultationEnvironment::GetPluginInformation;
    else if (fn == "formula.so")
        GetInfo = &Formula::GetPluginInformation;
    else if (fn == "groprogram.so")
        GetInfo = &GroProgram::GetPluginInformation;
    else if (fn == "bacteriasignalgrid.so")
        GetInfo = &BacteriaSignalGrid::GetPluginInformation;
    else if (fn == "labeldefinition.so")
        GetInfo = &LabelDefinition::GetPluginInformation;
    else if (fn == "label.so")
        GetInfo = &Label::GetPluginInformation;
    else if (fn == "goto.so")
        GetInfo = &Goto::GetPluginInformation;
    else if (fn == "gosub.so")
        GetInfo = &Gosub::GetPluginInformation;
    else if (fn == "return.so")
        GetInfo = &Return::GetPluginInformation;
    else if (fn == "queue.so")
        GetInfo = &Queue::GetPluginInformation;
    else if (fn == "resource.so")
        GetInfo = &Resource::GetPluginInformation;
    else if (fn == "variable.so")
        GetInfo = &Variable::GetPluginInformation;
    else if (fn == "batch.so")
        GetInfo = &Batch::GetPluginInformation;
    else if (fn == "bacteriacolony.so")
        GetInfo = &BacteriaColony::GetPluginInformation;
    else if (fn == "bionetwork.so")
        GetInfo = &BioNetwork::GetPluginInformation;
    else if (fn == "bioparameter.so")
        GetInfo = &BioParameter::GetPluginInformation;
    else if (fn == "bioreaction.so")
        GetInfo = &BioReaction::GetPluginInformation;
    else if (fn == "biospecies.so")
        GetInfo = &BioSpecies::GetPluginInformation;
    else if (fn == "metabolicnetwork.so")
        GetInfo = &MetabolicNetwork::GetPluginInformation;
    else if (fn == "metabolicreaction.so")
        GetInfo = &MetabolicReaction::GetPluginInformation;
    else if (fn == "biosimulatorrunner.so")
        GetInfo = &BioSimulatorRunner::GetPluginInformation;
    else if (fn == "cellularautomata.so")
        GetInfo = &CellularAutomataComp::GetPluginInformation;
    else if (fn == "clone.so")
        GetInfo = &Clone::GetPluginInformation;
	else if (fn == "ModalModel.so" || fn == "ModalModelDefault.so")
	    GetInfo = &ModalModel::GetPluginInformation;
    else if (fn == "decide.so")
        GetInfo = &Decide::GetPluginInformation;
    else if (fn == "delay.so")
        GetInfo = &Delay::GetPluginInformation;
    else if (fn == "dropoff.so")
        GetInfo = &DropOff::GetPluginInformation;
    else if (fn == "hold.so")
        GetInfo = &Wait::GetPluginInformation;
    else if (fn == "match.so")
        GetInfo = &Match::GetPluginInformation;
    else if (fn == "process.so")
        GetInfo = &Process::GetPluginInformation;
    else if (fn == "pickup.so")
        GetInfo = &PickUp::GetPluginInformation;
    else if (fn == "remove.so")
        GetInfo = &Remove::GetPluginInformation;
    else if (fn == "record.so")
        GetInfo = &Record::GetPluginInformation;
    else if (fn == "release.so")
        GetInfo = &Release::GetPluginInformation;
    else if (fn == "storage.so")
        GetInfo = &Storage::GetPluginInformation;
    else if (fn == "separate.so")
        GetInfo = &Separate::GetPluginInformation;
    else if (fn == "submodel.so")
        GetInfo = &Submodel::GetPluginInformation;
    else if (fn == "seize.so")
        GetInfo = &Seize::GetPluginInformation;
    else if (fn == "search.so")
        GetInfo = &Search::GetPluginInformation;
    else if (fn == "signal.so")
        GetInfo = &Signal::GetPluginInformation;
    else if (fn == "store.so")
        GetInfo = &Store::GetPluginInformation;
    else if (fn == "unstore.so")
        GetInfo = &Unstore::GetPluginInformation;
    else if (fn == "storage.so")
        GetInfo = &Storage::GetPluginInformation;
    else if (fn == "set.so")
        GetInfo = &Set::GetPluginInformation;
    else if (fn == "schedule.so")
        GetInfo = &Schedule::GetPluginInformation;
    else if (fn == "signaldata.so")
        GetInfo = &SignalData::GetPluginInformation;
    else if (fn == "diffequations.so")
        GetInfo = &DiffEquations::GetPluginInformation;
    else if (fn == "lsode.so")
        GetInfo = &LSODE::GetPluginInformation;
    else if (fn == "continuoussystemcomponent.so")
        GetInfo = &ContinuousSystemComponent::GetPluginInformation;
    //else if (fn == "finiteelement.so")
    else if (fn == "old_odeelement.so")
        GetInfo = &OLD_ODEelement::GetPluginInformation;
    else if (fn == "fsmstate.so")
        GetInfo = &FSMState::GetPluginInformation;
    //    GetInfo = &LSODE::GetPluginInformation;
    //else if (fn == "finitevolume.so")
    //    GetInfo = &LSODE::GetPluginInformation;
    else if (fn == "cppcompiler.so")
        GetInfo = &CppCompiler::GetPluginInformation;
    else if (fn == "odesolver.so")
        GetInfo = &ODESolver::GetPluginInformation;
    else if (fn == "cppforg.so")
        GetInfo = &CppForG::GetPluginInformation;
    else if (fn == "pythonruntime.so")
        GetInfo = &PythonRuntime::GetPluginInformation;
    else if (fn == "pythonforg.so")
        GetInfo = &PythonForG::GetPluginInformation;
    else if (fn == "spicecircuit.so")
        GetInfo = &SPICECircuit::GetPluginInformation;
    else if (fn == "spicenode.so")
        GetInfo = &SPICENode::GetPluginInformation;
    else if (fn == "spicerunner.so")
        GetInfo = &SPICERunner::GetPluginInformation;
    else if (fn == "rsimulatorrunner.so")
        GetInfo = &RSimulatorRunner::GetPluginInformation;
    else if (fn == "octave.so")
    	GetInfo = &OctaveRunner::GetPluginInformation;
    else if (fn == "file.so")
        GetInfo = &File::GetPluginInformation;
    else if (fn == "read.so")
        GetInfo = &Read::GetPluginInformation;
    else if (fn == "write.so")
        GetInfo = &Write::GetPluginInformation;
    else if (fn == "access.so")
        GetInfo = &Access::GetPluginInformation;
    else if (fn == "conveyor.so")
        GetInfo = &Conveyor::GetPluginInformation;
    else if (fn == "defaultnode.so")
        GetInfo = &DefaultNode::GetPluginInformation;
    else if (fn == "distance.so")
        GetInfo = &Distance::GetPluginInformation;
    else if (fn == "enter.so")
        GetInfo = &Enter::GetPluginInformation;
    else if (fn == "exit.so")
        GetInfo = &Exit::GetPluginInformation;
    else if (fn == "leave.so")
        GetInfo = &Leave::GetPluginInformation;
    else if (fn == "move.so")
        GetInfo = &Move::GetPluginInformation;
    else if (fn == "pickstation.so")
        GetInfo = &PickStation::GetPluginInformation;
    else if (fn == "petriplace.so")
        GetInfo = &PetriPlace::GetPluginInformation;
    else if (fn == "route.so")
        GetInfo = &Route::GetPluginInformation;
    else if (fn == "rsimulator.so")
        GetInfo = &RSimulator::GetPluginInformation;
    else if (fn == "segment.so")
        GetInfo = &Segment::GetPluginInformation;
    else if (fn == "start.so")
        GetInfo = &Start::GetPluginInformation;
    else if (fn == "stop.so")
        GetInfo = &Stop::GetPluginInformation;
    else if (fn == "station.so")
        GetInfo = &Station::GetPluginInformation;
    else if (fn == "transporter.so")
        GetInfo = &Transporter::GetPluginInformation;
    else if (fn == "sequence.so")
        GetInfo = &Sequence::GetPluginInformation;
    /*
    if (fn == "cellularautomata.so")
        GetInfo = &CellularAutomataComp::GetPluginInformation;
    else if (fn == "efsmData.so")
        GetInfo = &ExtendedFSM::GetPluginInformation;
    else if (fn == "efsm.so")
        GetInfo = &OLD_FiniteStateMachine::GetPluginInformation;
    else if (fn == "fsm_state.so")
        GetInfo = &FSM_State::GetPluginInformation;
    else if (fn == "fsm_transition.so")
        GetInfo = &FSM_Transition::GetPluginInformation;
    else if (fn == "fsm_modalmodel.so")
        GetInfo = &FSM_ModalModel::GetPluginInformation;
    else
    */
    else if (fn == "markovchain.so")
        GetInfo = &MarkovChain::GetPluginInformation;
    else if (fn == "resistor.so")
        GetInfo = &Resistor::GetPluginInformation;
    else if (fn == "vsource.so")
        GetInfo = &Vsource::GetPluginInformation;
    else if (fn == "vpulse.so")
        GetInfo = &Vpulse::GetPluginInformation;
    else if (fn == "vsine.so")
        GetInfo = &Vsine::GetPluginInformation;
    else if (fn == "capacitor.so")
        GetInfo = &Capacitor::GetPluginInformation;
    else if (fn == "diode.so")
        GetInfo = &Diode::GetPluginInformation;
    else if (fn == "pmos.so")
        GetInfo = &PMOS::GetPluginInformation;
    else if (fn == "nmos.so")
        GetInfo = &NMOS::GetPluginInformation;
    else if (fn == "not.so")
        GetInfo = &NOT::GetPluginInformation;
    else if (fn == "nor.so")
        GetInfo = &NOR::GetPluginInformation;
    else if (fn == "nand.so")
        GetInfo = &NAND::GetPluginInformation;
    else if (fn == "and.so")
        GetInfo = &AND::GetPluginInformation;
    else if (fn == "or.so")
        GetInfo = &OR::GetPluginInformation;
    else if (fn == "xor.so")
        GetInfo = &XOR::GetPluginInformation;
    else if (fn == "xnor.so")
        GetInfo = &XNOR::GetPluginInformation;


    Plugin* pluginResult = nullptr;
    if (GetInfo != nullptr) {
		pluginResult = new Plugin(GetInfo);
    }
	return pluginResult;
}



//namespace\\}
