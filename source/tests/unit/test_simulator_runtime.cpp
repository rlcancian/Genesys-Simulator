#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#include "kernel/simulator/Simulator.h"
#include "../../kernel/simulator/model/Model.h"
#include "../../kernel/simulator/model/ModelDataDefinition.h"
#include "../../kernel/simulator/essentialPlugins/Entity.h"
#include "../../kernel/simulator/essentialPlugins/Attribute.h"
#include "kernel/simulator/Event.h"
#include "kernel/simulator/TraceManager.h"
#include "kernel/simulator/SimulationControlAndResponse.h"
#include "kernel/simulator/GenesysPropertyIntrospection.h"
#include "kernel/simulator/Persistence.h"
#include "kernel/simulator/Plugin.h"
#include "plugins/PluginConnectorDummyImpl1.h"
#include "plugins/data/DiscreteProcessing/Queue.h"
#include "../../plugins/data/DiscreteProcessing/Logic/Variable.h"
#include "plugins/data/DiscreteProcessing/Allocation/Resource.h"
#include "plugins/components/DiscreteProcessing/Allocation/Release.h"
#include "plugins/components/DiscreteProcessing/Allocation/Seize.h"
#include "plugins/components/DiscreteProcessing/auxiliar/ResourceSetSelection.h"
#include "plugins/data/DiscreteProcessing/Allocation/Failure.h"
#include "plugins/data/DiscreteProcessing/Logic/Formula.h"
#include "plugins/data/DiscreteProcessing/Schedule.h"
#include "plugins/data/DiscreteProcessing/Transportation/Conveyor.h"
#include "plugins/data/DiscreteProcessing/Transportation/Distance.h"
#include "plugins/data/DiscreteProcessing/Transfer/Sequence.h"

using namespace Plugins;
#include "plugins/data/DiscreteProcessing/Transportation/Segment.h"
#include "plugins/data/DiscreteProcessing/Transportation/Transporter.h"
#include "../../plugins/data/DiscreteProcessing/Synchronization/SignalData.h"
#include "../../plugins/data/DiscreteProcessing/Transfer/Station.h"
#include "../../plugins/data/DiscreteProcessing/Logic/Set.h"
#include "plugins/data/DiscreteProcessing/Transfer/LabelDefinition.h"
#include "plugins/components/DiscreteProcessing/Transfer/Label.h"
#include "../../plugins/data/DiscreteProcessing/Transfer/Storage.h"
#include "../../plugins/data/DiscreteProcessing/Logic/File.h"
#include "../../plugins/data/ExternalIntegration/CppCompiler.h"
#include "../../plugins/data/ExternalIntegration/PythonRuntime.h"
#include "../../plugins/data/ExternalIntegration/SPICERunner.h"
#include "plugins/data/BiochemicalSimulation/BioSimulatorRunner.h"
#include "plugins/data/BiochemicalSimulation/BioNetwork.h"
#include "plugins/data/BiochemicalSimulation/BioParameter.h"
#include "plugins/data/BiochemicalSimulation/BioReaction.h"
#include "plugins/data/BiochemicalSimulation/BioSpecies.h"
#include "plugins/data/BiochemicalSimulation/GroProgram.h"
#include "plugins/data/BiochemicalSimulation/GeneticCircuitPart.h"
#include "plugins/data/BiochemicalSimulation/GeneticCircuit.h"
#include "plugins/data/BiochemicalSimulation/GeneticRegulation.h"
#include "plugins/data/BiochemicalSimulation/MetabolicReaction.h"
#include "plugins/data/BiochemicalSimulation/MetabolicNetwork.h"
#include "plugins/components/BiochemicalSimulation/BioSimulate.h"
#include "plugins/components/WholeCellModeling/BioStateProjectionComponent.h"
#include "plugins/components/BiochemicalSimulation/BioSteadyState.h"
#include "plugins/components/BiochemicalSimulation/BioRunnerCommand.h"
#include "plugins/components/BiochemicalSimulation/GeneticExpressionStep.h"
#include "plugins/components/BiochemicalSimulation/GeneticCircuitSimulate.h"
#include "plugins/components/BiochemicalSimulation/MetabolicFluxBalance.h"
#include "plugins/components/WholeCellModeling/MetabolicStateProjectionComponent.h"
#include "plugins/data/ExternalIntegration/RSimulatorRunner.h"
#include "../../plugins/data/DiscreteProcessing/Logic/AssignmentItem.h"
#include "plugins/data/Template/TemplateDataDefinition.h"
#include "kernel/util/Util.h"
#include "tools/Biochemical/MassActionOdeSystem.h"
#include "tools/Continuous/RungeKutta4OdeSolver.h"
#include "tools/Statistics/SimulationResultsDataset.h"
#include "plugins/data/WholeCellModeling/BioCompartment.h"
#include "plugins/data/WholeCellModeling/WholeCellState.h"
#include "plugins/components/WholeCellModeling/CellCycleCheckpointComponent.h"
#include "plugins/components/WholeCellModeling/CellFateDecisionComponent.h"
#include "plugins/components/WholeCellModeling/CompartmentExchangeComponent.h"
#include "plugins/components/WholeCellModeling/EukaryoticCellCycleComponent.h"
#include "plugins/components/WholeCellModeling/PathwayStressResponseComponent.h"
#include "plugins/components/WholeCellModeling/ResourceAllocationComponent.h"
#include "plugins/components/WholeCellModeling/CellGrowthComponent.h"
#include "plugins/components/WholeCellModeling/CellDivisionEvent.h"
#include "plugins/components/WholeCellModeling/StochasticTranscription.h"
#include "plugins/components/WholeCellModeling/StochasticTranslation.h"
#define private public
#define protected public
#include "../../plugins/data/DiscreteProcessing/Grouping/EntityGroup.h"
#undef protected
#undef private
#include "plugins/components/DiscreteProcessing/Allocation/Delay.h"
#include "../../plugins/components/DiscreteProcessing/Decisions/DropOff.h"
#include "../../plugins/components/DiscreteProcessing/SourceSink/Dispose.h"
#include "plugins/components/DiscreteProcessing/Grouping/Batch.h"
#include "plugins/components/DiscreteProcessing/Grouping/Separate.h"
#include "plugins/components/DiscreteProcessing/Synchronization/Match.h"
#include "plugins/components/DiscreteProcessing/Decisions/Search.h"
#include "plugins/components/DiscreteProcessing/Logic/Decide.h"
#include "plugins/components/DiscreteProcessing/Decisions/Remove.h"
#include "../../plugins/components/DiscreteProcessing/Logic/Assign.h"
#include "plugins/components/DiscreteProcessing/Logic/Record.h"
#include "plugins/components/DiscreteProcessing/Logic/Write.h"
#include "../../plugins/components/DiscreteProcessing/Transportation/Access.h"
#include "../../plugins/components/DiscreteProcessing/Transfer/Exit.h"
#include "../../plugins/components/DiscreteProcessing/Transfer/Move.h"
#include "../../plugins/components/DiscreteProcessing/Transportation/Start.h"
#include "../../plugins/components/DiscreteProcessing/Transfer/Store.h"
#include "../../plugins/components/DiscreteProcessing/Transportation/Stop.h"
#include "../../plugins/components/DiscreteProcessing/Transfer/Unstore.h"
#include "plugins/components/ExternalIntegration/RSimulator.h"
#include "plugins/components/ExternalIntegration/PythonForG.h"
#include "plugins/components/AnalyticalModeling/MarkovChain.h"
#define private public
#define protected public
#include "plugins/components/DiscreteProcessing/Synchronization/Buffer.h"
#include "../../plugins/components/DiscreteProcessing/Transfer/Enter.h"
#include "../../plugins/components/DiscreteProcessing/Transfer/PickStation.h"
#include "../../plugins/components/DiscreteProcessing/Transfer/Route.h"
#undef protected
#undef private
#define private public
#define protected public
#include "plugins/components/DiscreteProcessing/SourceSink/Create.h"
#undef protected
#undef private
#define private public
#define protected public
#include "plugins/components/DiscreteProcessing/Allocation/Process.h"
#undef protected
#undef private
#define private public
#define protected public
#include "../../plugins/components/DiscreteProcessing/Synchronization/Wait.h"
#include "../../plugins/components/DiscreteProcessing/Synchronization/Signal.h"

using namespace GenesysKernel;

#undef protected
#undef private

#ifndef GENESYS_HAS_PYTHON_INTEGRATION
#define GENESYS_HAS_PYTHON_INTEGRATION 0
#endif

class DelayProbe : public Delay {
public:
    DelayProbe(Model* model, const std::string& name = "") : Delay(model, name) {}

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    StatisticsCollector* WaitTimeStatisticsCollectorProbe() const {
        return _cstatWaitTime;
    }

    void AddWaitTimeValueProbe(double waitTime) {
        _cstatWaitTime->getStatistics()->getCollector()->addValue(waitTime);
    }

    bool HasAttachedDataProbe(const std::string& key) const {
        return getAttachedData()->find(key) != getAttachedData()->end();
    }
};

class ResourceTestProbe {
public:
    static bool HasStatisticsInternals(const Resource& resource) {
        return resource._cstatTimeSeized != nullptr &&
               resource._cstatTimeFailed != nullptr &&
               resource._cstatProportionSeized != nullptr &&
               resource._cstatCapacityUtilization != nullptr &&
               resource._counterTotalTimeSeized != nullptr &&
               resource._counterTotalTimeFailed != nullptr &&
               resource._counterNumSeizes != nullptr &&
               resource._counterNumReleases != nullptr &&
               resource._counterTotalCostPerUse != nullptr &&
               resource._counterTotalCostBusy != nullptr &&
               resource._counterTotalCostIdle != nullptr;
    }

    static bool HasFailure(const Resource& resource, const Failure* failure) {
        return std::find(resource._failures->list()->begin(), resource._failures->list()->end(), failure) != resource._failures->list()->end();
    }

    static size_t FailureCount(const Resource& resource) {
        return resource._failures->size();
    }
};

class StationTestProbe : public Station {
public:
    StationTestProbe(Model* model, const std::string& name = "") : Station(model, name) {}

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }

    StatisticsCollector* NumberInStationCollectorProbe() const {
        return _cstatNumberInStation;
    }

    StatisticsCollector* TimeInStationCollectorProbe() const {
        return _cstatTimeInStation;
    }

    unsigned int NumberInStationProbe() const {
        return _numberInStation;
    }
};

namespace {
struct SimulationStartObserver {
    bool called = false;
    bool running = false;
    bool paused = true;
    unsigned int replication = 0;

    void OnSimulationStart(SimulationEvent* event) {
        called = true;
        running = event->isRunning();
        paused = event->isPaused();
        replication = event->getCurrentReplicationNumber();
    }
};

// Exposes protected attached-data hooks so unit tests can verify non-owning attachment semantics directly.
class AttachedDataAccessProbe : public ModelDataDefinition {
public:
    AttachedDataAccessProbe(Model* model, const std::string& name)
        : ModelDataDefinition(model, "AttachedDataAccessProbe", name, true) {}

    void Attach(std::string key, ModelDataDefinition* data) {
        _attachedDataInsert(key, data);
    }

    void Detach(std::string key) {
        _attachedDataRemove(key);
    }
};

// Exposes Record::_check so the test can assert that validation does not destroy output datasets.
class RecordCheckProbe : public Record {
public:
    RecordCheckProbe(Model* model, const std::string& name)
        : Record(model, name) {}

    bool Check(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void CreateInternalStatisticReporters() {
        _createInternalStatisticReporters();
    }
};

class SnapshotDataDefinitionProbe : public ModelDataDefinition {
public:
    SnapshotDataDefinitionProbe(Model* model, const std::string& name)
        : ModelDataDefinition(model, "SnapshotDataDefinitionProbe", name, true) {}
};

static unsigned int g_countingControlProbeDestructorCount = 0;
static unsigned int g_countingChildProbeDestructorCount = 0;
static unsigned int g_countingWaitingProbeDestructorCount = 0;
static unsigned int g_countingSequenceStepProbeDestructorCount = 0;

// Tracks owned-property deletion through ModelDataDefinition teardown.
class CountingSimulationControlProbe : public GenesysKernel::SimulationControl {
public:
    CountingSimulationControlProbe(const std::string& elementName, const std::string& propertyName)
        : GenesysKernel::SimulationControl("CountingSimulationControlProbe", elementName, propertyName, "") {}

    ~CountingSimulationControlProbe() override {
        ++g_countingControlProbeDestructorCount;
    }

    std::string getValue() const override {
        return "fixed-value";
    }

    void setValue(std::string value, bool remove = false) override {
        (void)value;
        (void)remove;
    }
};

// Exposes protected lifecycle APIs to build focused ownership/teardown tests.
class LifecycleModelDataDefinitionProbe : public ModelDataDefinition {
public:
    LifecycleModelDataDefinitionProbe(Model* model, const std::string& name)
        : ModelDataDefinition(model, "LifecycleModelDataDefinitionProbe", name, true) {}

    void AttachInternalData(const std::string& key, ModelDataDefinition* child) {
        _internalDataInsert(key, child);
    }

    void AttachOwnedProperty(GenesysKernel::SimulationControl* property) {
        _addSimulationControl(property);
    }

    void AttachData(const std::string& key, ModelDataDefinition* data) {
        _attachedDataInsert(key, data);
    }
};

// Tracks owned-internal-data deletion triggered by owner destruction.
class CountingChildDataDefinitionProbe : public ModelDataDefinition {
public:
    CountingChildDataDefinitionProbe(Model* model, const std::string& name)
        : ModelDataDefinition(model, "CountingChildDataDefinitionProbe", name, true) {}

    ~CountingChildDataDefinitionProbe() override {
        ++g_countingChildProbeDestructorCount;
    }
};

class QueueLifecycleProbe : public Queue {
public:
    QueueLifecycleProbe(Model* model, const std::string& name = "") : Queue(model, name) {}

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }
};

class QueueValidationProbe : public Queue {
public:
    QueueValidationProbe(Model* model, const std::string& name = "") : Queue(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }
};

class VariableLifecycleProbe : public Variable {
public:
    VariableLifecycleProbe(Model* model, const std::string& name = "") : Variable(model, name) {}

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }
};

class AttributeLifecycleProbe : public Attribute {
public:
    AttributeLifecycleProbe(Model* model, const std::string& name = "") : Attribute(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }
};

class TemplateDataDefinitionProbe : public TemplateDataDefinition {
public:
    TemplateDataDefinitionProbe(Model* model, const std::string& name = "") : TemplateDataDefinition(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }
};

class ResourceProbe : public Resource {
public:
    ResourceProbe(Model* model, const std::string& name = "") : Resource(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }
};

class SequenceProbe : public Sequence {
public:
    SequenceProbe(Model* model, const std::string& name = "") : Sequence(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void AttachDataProbe(const std::string& key, ModelDataDefinition* data) {
        _attachedDataInsert(key, data);
    }
};

class DistanceProbe : public Distance {
public:
    DistanceProbe(Model* model, const std::string& name = "") : Distance(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }
};

class SegmentProbe : public Segment {
public:
    SegmentProbe(Model* model, const std::string& name = "") : Segment(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }
};

class ConveyorProbe : public Conveyor {
public:
    ConveyorProbe(Model* model, const std::string& name = "") : Conveyor(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }
};

class TransporterProbe : public Transporter {
public:
    TransporterProbe(Model* model, const std::string& name = "") : Transporter(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }
};

class SignalDataProbe : public SignalData {
public:
    SignalDataProbe(Model* model, const std::string& name = "") : SignalData(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }
};

class WaitProbe : public Wait {
public:
    WaitProbe(Model* model, const std::string& name = "") : Wait(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    void EnqueueEntityProbe(Entity* entity, ModelComponent* sourceComponent, double timeStartedWaiting = 0.0) {
        getQueue()->insertElement(new Waiting(entity, timeStartedWaiting, sourceComponent));
    }

    bool IsScanConditionHandlerRegisteredProbe() const {
        return _isScanConditionHandlerRegistered;
    }

    unsigned int CountReleasesWithCurrentBoundaryProbe(unsigned int queuedEntities, unsigned int globalSignalLimit, unsigned int localWaitLimit) const {
        unsigned int freed = 0;
        while (queuedEntities > 0 && globalSignalLimit > 0 && freed < localWaitLimit) {
            --queuedEntities;
            --globalSignalLimit;
            ++freed;
        }
        return freed;
    }

    unsigned int TriggerSignalHandlerProbe(SignalData* signalData) {
        return _handlerForSignalDataEvent(signalData);
    }

    void TriggerAfterProcessHandlerProbe(SimulationEvent* event) {
        _handlerForAfterProcessEventEvent(event);
    }
};

class SignalProbe : public Signal {
public:
    SignalProbe(Model* model, const std::string& name = "") : Signal(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    SignalData* SignalDataPtrProbe() const {
        return _signalData;
    }
};

class ProcessProbe : public Process {
public:
    ProcessProbe(Model* model, const std::string& name = "") : Process(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    Seize* SeizePtrProbe() const { return _seize; }
    Delay* DelayPtrProbe() const { return _delay; }
    Release* ReleasePtrProbe() const { return _release; }
};

class WriteProbe : public Write {
public:
    WriteProbe(Model* model, const std::string& name = "") : Write(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }
};

class BufferProbe : public Buffer {
public:
    BufferProbe(Model* model, const std::string& name = "") : Buffer(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }

    Queue* RawBufferProbe() const {
        return getQueue();
    }
};

class PickStationProbe : public PickStation {
public:
    PickStationProbe(Model* model, const std::string& name = "") : PickStation(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class RouteProbe : public Route {
public:
    RouteProbe(Model* model, const std::string& name = "") : Route(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }
};

class EnterProbe : public Enter {
public:
    EnterProbe(Model* model, const std::string& name = "") : Enter(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }
};

class MarkovChainProbe : public MarkovChain {
public:
    MarkovChainProbe(Model* model, const std::string& name = "") : MarkovChain(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class CollectorSinkComponentProbe : public ModelComponent {
public:
    CollectorSinkComponentProbe(Model* model, const std::string& name = "")
        : ModelComponent(model, "CollectorSinkComponentProbe", name) {}

    const std::vector<Entity*>& ReceivedEntities() const {
        return _received;
    }

protected:
    void _onDispatchEvent(Entity* entity, unsigned int inputPortNumber) override {
        (void)inputPortNumber;
        _received.push_back(entity);
    }

    bool _loadInstance(GenesysKernel::PersistenceRecord* fields) override {
        return ModelComponent::_loadInstance(fields);
    }

    void _saveInstance(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues) override {
        ModelComponent::_saveInstance(fields, saveDefaultValues);
    }

private:
    std::vector<Entity*> _received;
};

class BatchProbe : public Batch {
public:
    BatchProbe(Model* model, const std::string& name = "") : Batch(model, name) {}

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class SeparateProbe : public Separate {
public:
    SeparateProbe(Model* model, const std::string& name = "") : Separate(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class EntityGroupProbe : public EntityGroup {
public:
    EntityGroupProbe(Model* model, const std::string& name = "") : EntityGroup(model, name) {}

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    StatisticsCollector* NumberInGroupCollectorProbe() const {
        return _cstatNumberInGroup;
    }
};

class MatchProbe : public Match {
public:
    MatchProbe(Model* model, const std::string& name = "") : Match(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }
};

class SearchProbe : public Search {
public:
    SearchProbe(Model* model, const std::string& name = "") : Search(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }
};

class RemoveProbe : public Remove {
public:
    RemoveProbe(Model* model, const std::string& name = "") : Remove(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }
};

class AssignProbe : public Assign {
public:
    AssignProbe(Model* model, const std::string& name = "") : Assign(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    void AttachEditableDataDefinitionProbe(const std::string& key, ModelDataDefinition* data) {
        _extraEditableDataKey = key;
        _extraEditableData = data;
        _optionalEditableDataDefinitionInsert(key, data);
    }

protected:
    virtual void _createEditableDataDefinitions() override {
        Assign::_createEditableDataDefinitions();
        if (_extraEditableData != nullptr) {
            _optionalEditableDataDefinitionInsert(_extraEditableDataKey, _extraEditableData);
        }
    }

private:
    std::string _extraEditableDataKey;
    ModelDataDefinition* _extraEditableData = nullptr;
};

class CreateProbe : public Create {
public:
    CreateProbe(Model* model, const std::string& name = "") : Create(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }

    Counter* NumberOutProbe() const {
        return _numberOut;
    }
};

static void DrainFutureEvents(Model* model) {
    while (!model->getFutureEvents()->empty()) {
        Event* event = model->getFutureEvents()->front();
        model->getFutureEvents()->pop_front();
        if (auto* internalEvent = dynamic_cast<InternalEvent*>(event); internalEvent != nullptr) {
            internalEvent->dispatchEvent();
        } else {
            ModelComponent::DispatchEvent(event);
        }
        delete event;
    }
}

TEST(SimulatorRuntimeTest, CreateHonorsMaxCreationsForInitialAndPartialArrivalBatches) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);
    EntityType entityType(model, "CreateLimitEntity");
    CreateProbe create(model, "CreateLimit");
    CollectorSinkComponentProbe sink(model, "CreateLimitSink");
    create.setEntityType(&entityType);
    create.setReportStatistics(false);
    create.setEntitiesPerCreation(3);
    create.setMaxCreations(10);
    create.setTimeBetweenCreationsExpression("1");
    create.connectTo(&sink);

    create.InitBetweenReplicationsProbe();
    ASSERT_EQ(model->getFutureEvents()->size(), 3u);
    DrainFutureEvents(model);

    EXPECT_EQ(create.getEntitiesCreated(), 10u);
    EXPECT_EQ(sink.ReceivedEntities().size(), 10u);
    EXPECT_TRUE(model->getFutureEvents()->empty());
}

TEST(SimulatorRuntimeTest, CreateSchedulesFiniteZeroIntervalArrivalsAndResetsForNextReplication) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);
    EntityType entityType(model, "CreateZeroIntervalEntity");
    CreateProbe create(model, "CreateZeroInterval");
    CollectorSinkComponentProbe sink(model, "CreateZeroIntervalSink");
    create.setEntityType(&entityType);
    create.setReportStatistics(false);
    create.setEntitiesPerCreation(1);
    create.setMaxCreations(4);
    create.setTimeBetweenCreationsExpression("0");
    create.connectTo(&sink);

    create.InitBetweenReplicationsProbe();
    DrainFutureEvents(model);
    EXPECT_EQ(create.getEntitiesCreated(), 4u);
    EXPECT_EQ(sink.ReceivedEntities().size(), 4u);
    EXPECT_TRUE(model->getFutureEvents()->empty());

    create.InitBetweenReplicationsProbe();
    DrainFutureEvents(model);
    EXPECT_EQ(create.getEntitiesCreated(), 4u);
    EXPECT_EQ(sink.ReceivedEntities().size(), 8u);
    EXPECT_TRUE(model->getFutureEvents()->empty());
}

static std::string JoinTraceErrors(Model* model) {
    std::ostringstream errors;
    for (const std::string& error : *model->getTracer()->errorMessages()->list()) {
        errors << error << '\n';
    }
    return errors.str();
}

class FailureProbe : public Failure {
public:
    FailureProbe(Model* model, const std::string& name = "") : Failure(model, name) {}

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }
};

class ScheduleProbe : public Schedule {
public:
    ScheduleProbe(Model* model, const std::string& name = "") : Schedule(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }

    void InternalEventNoopProbe(void* parameter) {
        (void) parameter;
    }
};

class SetProbe : public Set {
public:
    SetProbe(Model* model, const std::string& name = "") : Set(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }
};

class LabelProbe : public LabelDefinition {
public:
    LabelProbe(Model* model, const std::string& name = "") : LabelDefinition(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }
};

class StorageProbe : public Storage {
public:
    StorageProbe(Model* model, const std::string& name = "") : Storage(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }
};

class StoreProbe : public Store {
public:
    StoreProbe(Model* model, const std::string& name = "") : Store(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }
};

class UnstoreProbe : public Unstore {
public:
    UnstoreProbe(Model* model, const std::string& name = "") : Unstore(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }
};

class DropOffProbe : public DropOff {
public:
    DropOffProbe(Model* model, const std::string& name = "") : DropOff(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class AccessProbe : public Access {
public:
    AccessProbe(Model* model, const std::string& name = "") : Access(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class ExitProbe : public Exit {
public:
    ExitProbe(Model* model, const std::string& name = "") : Exit(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class StartProbe : public Start {
public:
    StartProbe(Model* model, const std::string& name = "") : Start(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class StopProbe : public Stop {
public:
    StopProbe(Model* model, const std::string& name = "") : Stop(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class MoveProbe : public Move {
public:
    MoveProbe(Model* model, const std::string& name = "") : Move(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }
};

class FileProbe : public File {
public:
    FileProbe(Model* model, const std::string& name = "") : File(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }
};

class CppCompilerProbe : public CppCompiler {
public:
    CppCompilerProbe(Model* model, const std::string& name = "") : CppCompiler(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    CompilationResult InvokeCompilerProbe(const std::vector<std::string>& arguments,
                                          const std::string& outputPath) {
        return _invokeCompiler(arguments, outputPath);
    }
};

class PythonRuntimeProbe : public PythonRuntime {
public:
    PythonRuntimeProbe(Model* model, const std::string& name = "") : PythonRuntime(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }
};

class SPICERunnerProbe : public SPICERunner {
public:
    SPICERunnerProbe(Model* model, const std::string& name = "") : SPICERunner(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }
};

class BioSimulatorRunnerProbe : public BioSimulatorRunner {
public:
    BioSimulatorRunnerProbe(Model* model, const std::string& name = "") : BioSimulatorRunner(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }
};

class BioSpeciesProbe : public BioSpecies {
public:
    BioSpeciesProbe(Model* model, const std::string& name = "") : BioSpecies(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }
};

class BioReactionProbe : public BioReaction {
public:
    BioReactionProbe(Model* model, const std::string& name = "") : BioReaction(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }
};

class BioNetworkProbe : public BioNetwork {
public:
    BioNetworkProbe(Model* model, const std::string& name = "") : BioNetwork(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }
};

class GeneticCircuitPartProbe : public GeneticCircuitPart {
public:
    GeneticCircuitPartProbe(Model* model, const std::string& name = "") : GeneticCircuitPart(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }
};

class GeneticCircuitProbe : public GeneticCircuit {
public:
    GeneticCircuitProbe(Model* model, const std::string& name = "") : GeneticCircuit(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }
};

class GeneticRegulationProbe : public GeneticRegulation {
public:
    GeneticRegulationProbe(Model* model, const std::string& name = "") : GeneticRegulation(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }
};

class MetabolicReactionProbe : public MetabolicReaction {
public:
    MetabolicReactionProbe(Model* model, const std::string& name = "") : MetabolicReaction(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }
};

class MetabolicNetworkProbe : public MetabolicNetwork {
public:
    MetabolicNetworkProbe(Model* model, const std::string& name = "") : MetabolicNetwork(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }
};

class BioSimulateProbe : public BioSimulate {
public:
    BioSimulateProbe(Model* model, const std::string& name = "") : BioSimulate(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class BioSteadyStateProbe : public BioSteadyState {
public:
    BioSteadyStateProbe(Model* model, const std::string& name = "") : BioSteadyState(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class BioRunnerCommandProbe : public BioRunnerCommand {
public:
    BioRunnerCommandProbe(Model* model, const std::string& name = "") : BioRunnerCommand(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class GeneticExpressionStepProbe : public GeneticExpressionStep {
public:
    GeneticExpressionStepProbe(Model* model, const std::string& name = "") : GeneticExpressionStep(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class GeneticCircuitSimulateProbe : public GeneticCircuitSimulate {
public:
    GeneticCircuitSimulateProbe(Model* model, const std::string& name = "") : GeneticCircuitSimulate(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class MetabolicFluxBalanceProbe : public MetabolicFluxBalance {
public:
    MetabolicFluxBalanceProbe(Model* model, const std::string& name = "") : MetabolicFluxBalance(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }
};

class RSimulatorRunnerProbe : public RSimulatorRunner {
public:
    RSimulatorRunnerProbe(Model* model, const std::string& name = "") : RSimulatorRunner(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }
};

class RSimulatorProbe : public RSimulator {
public:
    RSimulatorProbe(Model* model, const std::string& name = "") : RSimulator(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }
};

class PythonForGProbe : public PythonForG {
public:
    PythonForGProbe(Model* model, const std::string& name = "") : PythonForG(model, name) {}

    bool CheckProbe(std::string& errorMessage) {
        return _check(errorMessage);
    }

    bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) {
        return _loadInstance(fields);
    }

    void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = false) {
        _saveInstance(fields, saveDefaultValues);
    }

    void DispatchEventProbe(Entity* entity, unsigned int inputPortNumber = 0) {
        _onDispatchEvent(entity, inputPortNumber);
    }

    void InitBetweenReplicationsProbe() {
        _initBetweenReplications();
    }

    void CreateInternalAndAttachedDataProbe() {
        _createInternalAndAttachedData();
    }
};

struct ReplicationStartEventInjector {
    Model* model = nullptr;
    ScheduleProbe* owner = nullptr;
    bool inserted = false;
    double eventTime = 0.0;
    std::string description;

    void OnReplicationStart(SimulationEvent*) {
        if (inserted || model == nullptr || owner == nullptr) {
            return;
        }
        auto* event = new InternalEvent(eventTime, description);
        event->setEventHandler(owner, &ScheduleProbe::InternalEventNoopProbe, nullptr);
        model->getFutureEvents()->insert(event);
        inserted = true;
    }
};

class CountingSequenceStepProbe : public SequenceStep {
public:
    CountingSequenceStepProbe(Station* station, std::list<Assignment*>* assignments = nullptr)
        : SequenceStep(station, assignments) {}

    ~CountingSequenceStepProbe() override {
        ++g_countingSequenceStepProbeDestructorCount;
    }
};

class FakeModelPersistenceRuntime : public GenesysKernel::Persistence_if {
public:
    bool save(std::string) override { return false; }
    bool load(std::string) override { return false; }
    bool hasChanged() override { return false; }
    void setHasChanged(bool) override {}
    bool getOption(GenesysKernel::Persistence_if::Options) override { return false; }
    void setOption(GenesysKernel::Persistence_if::Options, bool) override {}
    std::string getFormatedField(GenesysKernel::PersistenceRecord*) override { return ""; }
};

class CountingWaitingProbe final : public Waiting {
public:
    CountingWaitingProbe(Entity* entity, double timeStartedWaiting, ModelComponent* thisComponent, unsigned int thisComponentOutputPort = 0)
        : Waiting(entity, timeStartedWaiting, thisComponent, thisComponentOutputPort) {}

    ~CountingWaitingProbe() override {
        ++g_countingWaitingProbeDestructorCount;
    }
};

std::vector<std::string> DelayAllocationAttributeNames() {
    return {
        "Entity.TotalValueAddedTime",
        "Entity.TotalNonValueAddedTime",
        "Entity.TotalTransferTime",
        "Entity.TotalWaitTime",
        "Entity.TotalOthersTime"
    };
}

std::string DelayAllocationAttributeName(Util::AllocationType allocation) {
    return "Entity.Total" + Util::StrAllocation(allocation) + "Time";
}

size_t CountAttachedDelayAllocationAttributes(const DelayProbe& delay) {
    size_t count = 0;
    for (const std::string& attributeName : DelayAllocationAttributeNames()) {
        if (delay.HasAttachedDataProbe(attributeName)) {
            ++count;
        }
    }
    return count;
}
}

TEST(SimulatorRuntimeTest, CanConstructSimulatorAndAccessManagers) {
    Simulator simulator;

    EXPECT_NE(simulator.getPluginManager(), nullptr);
    EXPECT_NE(simulator.getModelManager(), nullptr);
    EXPECT_NE(simulator.getTraceManager(), nullptr);
    EXPECT_NE(simulator.getParserManager(), nullptr);
    EXPECT_NE(simulator.getExperimentManager(), nullptr);
}

TEST(SimulatorRuntimeTest, VersionAndNameAreAvailable) {
    Simulator simulator;

    EXPECT_FALSE(simulator.getName().empty());
    EXPECT_FALSE(simulator.getVersion().empty());
    EXPECT_GT(simulator.getVersionNumber(), 0u);
}

TEST(SimulatorRuntimeTest, ConstructAndDestroySimulatorRepeatedly) {
    for (int i = 0; i < 5; ++i) {
        auto simulator = std::make_unique<Simulator>();
        ASSERT_NE(simulator->getLicenceManager(), nullptr);
        ASSERT_NE(simulator->getPluginManager(), nullptr);
        ASSERT_NE(simulator->getModelManager(), nullptr);
        ASSERT_NE(simulator->getTraceManager(), nullptr);
        ASSERT_NE(simulator->getParserManager(), nullptr);
        ASSERT_NE(simulator->getExperimentManager(), nullptr);
    }
}


TEST(SimulatorRuntimeTest, ModelHasChangedReflectsNestedSubsystemUpdates) {
    Simulator simulator;

    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    EXPECT_FALSE(model->hasChanged());

    model->getInfos()->setName("ChangedName");

    EXPECT_TRUE(model->hasChanged());
}

TEST(SimulatorRuntimeTest, SimulationStartHandlerReceivesInitializedStateSnapshot) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SimulationStartObserver observer;
    model->getOnEventManager()->addOnSimulationStartHandler(&observer, &SimulationStartObserver::OnSimulationStart);

    model->getSimulation()->start();

    EXPECT_TRUE(observer.called);
    EXPECT_TRUE(observer.running);
    EXPECT_FALSE(observer.paused);
    EXPECT_EQ(observer.replication, 1u);
}

TEST(SimulatorRuntimeTest, RecordWritesEnrichedDatasetReadableByParser) {
    const std::string filename = "/tmp/genesys_record_dataset_runtime_test_" + std::to_string(::getpid()) + ".txt";
    ::unlink(filename.c_str());

    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "RecordEntity");
    auto* create = new Create(model, "RecordDatasetCreate");
    auto* record = new Record(model, "RecordDatasetWriter");
    auto* dispose = new Dispose(model, "RecordDatasetDispose");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(record, nullptr);
    ASSERT_NE(dispose, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("1");
    create->setMaxCreations(3);
    create->connectTo(record);

    record->setFilename(filename);
    record->setExpression("TNOW");
    record->setExpressionName("SimulationTimeLegacy");
    record->setDatasetName("Simulation Time Dataset");
    record->setRandomVariableName("SimulationTime");
    record->setVariableType("Continuous numeric");
    record->setDatasetDescription("Simulation time values written by Record.");
    record->setTimeDependent(true);
    record->connectTo(dispose);

    model->getSimulation()->setReplicationLength(3.0);
    model->getSimulation()->setNumberOfReplications(2);
    model->getSimulation()->start();

    SimulationResultsDataset dataset;
    std::string errorMessage;
    ASSERT_TRUE(SimulationResultsDatasetParser::loadFromTextFile(filename, &dataset, &errorMessage)) << errorMessage;
    ::unlink(filename.c_str());

    EXPECT_EQ(dataset.formatKind, SimulationResultsDatasetFormat::RecordEnriched);
    EXPECT_TRUE(dataset.recordFile);
    EXPECT_EQ(dataset.formatVersion, "1");
    EXPECT_EQ(dataset.datasetName, "Simulation Time Dataset");
    EXPECT_EQ(dataset.randomVariableName, "SimulationTime");
    EXPECT_EQ(dataset.variableType, "Continuous numeric");
    EXPECT_EQ(dataset.description, "Simulation time values written by Record.");
    EXPECT_EQ(dataset.source, "Genesys Record");
    EXPECT_EQ(dataset.expression, "TNOW");
    EXPECT_EQ(dataset.expressionName, "SimulationTimeLegacy");
    EXPECT_TRUE(dataset.timeDependent);
    EXPECT_EQ(dataset.replications().size(), 2u);
    ASSERT_FALSE(dataset.observations.empty());
    EXPECT_TRUE(dataset.observations.front().hasTime);
    EXPECT_DOUBLE_EQ(dataset.observations.front().time, dataset.observations.front().value);
}

TEST(SimulatorRuntimeTest, RecordCheckDoesNotDeleteExistingOutputFile) {
    const std::string filename = "/tmp/genesys_record_check_preserve_test_" + std::to_string(::getpid()) + ".txt";
    {
        std::ofstream file(filename);
        file << "preserve-this-content\n";
    }

    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* record = new RecordCheckProbe(model, "RecordCheckPreservesFile");
    ASSERT_NE(record, nullptr);
    record->setFilename(filename);
    record->setExpression("1");

    std::string errorMessage;
    EXPECT_TRUE(record->Check(errorMessage)) << errorMessage;

    std::ifstream file(filename);
    ASSERT_TRUE(file.is_open());
    std::stringstream contents;
    contents << file.rdbuf();
    EXPECT_EQ(contents.str(), "preserve-this-content\n");
    ::unlink(filename.c_str());
}

TEST(SimulatorRuntimeTest, RecordExpressionNameChangeRekeysStatisticReporterOwnership) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* record = new RecordCheckProbe(model, "RecordStatisticReporterRekey");
    ASSERT_NE(record, nullptr);

    record->CreateInternalStatisticReporters();
    StatisticsCollector* initialReporter = record->getCstatExpression();
    ASSERT_NE(initialReporter, nullptr);
    EXPECT_EQ(record->getInternalData(""), initialReporter);

    record->setExpressionName("Cell Division Time");
    EXPECT_EQ(record->getCstatExpression(), nullptr);
    EXPECT_EQ(record->getInternalData(""), nullptr);

    record->CreateInternalStatisticReporters();
    StatisticsCollector* renamedReporter = record->getCstatExpression();
    ASSERT_NE(renamedReporter, nullptr);
    EXPECT_EQ(record->getInternalData("Cell Division Time"), renamedReporter);
    EXPECT_EQ(record->getInternalData(""), nullptr);
}

// Ensures creating a new current model repeatedly keeps runtime usable and updates current() consistently.
TEST(SimulatorRuntimeTest, NewModelCanBeCalledMultipleTimesAndUpdatesCurrentModel) {
    Simulator simulator;

    Model* first = simulator.getModelManager()->newModel();
    ASSERT_NE(first, nullptr);

    Model* second = simulator.getModelManager()->newModel();
    ASSERT_NE(second, nullptr);

    EXPECT_EQ(simulator.getModelManager()->current(), second);
    EXPECT_NO_THROW(second->getSimulation()->start());
}

TEST(SimulatorRuntimeTest, ModelClearPreservesBaseSimulationControlsCount) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);
    // Capture the baseline controls created by ModelSimulation and ensure clear() keeps them available.
    const unsigned int controlsBefore = model->getControls()->size();
    ASSERT_GT(controlsBefore, 0u);

    model->clear();

    EXPECT_EQ(model->getControls()->size(), controlsBefore);
}

TEST(SimulatorRuntimeTest, ModelClearIsIdempotentAndKeepsRuntimeUsable) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    // Captures the runtime control baseline and validates clear() can run repeatedly without breaking infrastructure.
    const unsigned int controlsBefore = model->getControls()->size();
    ASSERT_GT(controlsBefore, 0u);

    model->clear();
    model->clear();

    EXPECT_EQ(model->getControls()->size(), controlsBefore);
    EXPECT_NE(model->getSimulation(), nullptr);
    EXPECT_NE(model->getDataManager(), nullptr);
    EXPECT_NE(model->getComponentManager(), nullptr);
}

TEST(SimulatorRuntimeTest, ModelAccessorsExposeStableRuntimeReferencesAndFlags) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    EXPECT_EQ(model->getParentSimulator(), &simulator);
    EXPECT_EQ(model->getTracer(), simulator.getTraceManager());
    EXPECT_NE(model->getPersistence(), nullptr);
    EXPECT_EQ(model->getLevel(), 0u);
}

TEST(SimulatorRuntimeTest, ModelSetTracerRebindsTracerPointer) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    TraceManager alternateTracer(&simulator);
    model->setTracer(&alternateTracer);

    EXPECT_EQ(model->getTracer(), &alternateTracer);
    EXPECT_NE(model->getTracer(), simulator.getTraceManager());
}

TEST(SimulatorRuntimeTest, DataDefinitionClassnamesSnapshotIsReturnedByValue) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* first = new SnapshotDataDefinitionProbe(model, "First");
    auto* second = new SnapshotDataDefinitionProbe(model, "Second");

    // Takes two independent snapshots and verifies local mutations never affect manager state or another snapshot instance.
    auto names1 = model->getDataManager()->getDataDefinitionClassnames();
    auto names2 = model->getDataManager()->getDataDefinitionClassnames();

    const std::string expectedType = "SnapshotDataDefinitionProbe";
    EXPECT_NE(std::find(names1.begin(), names1.end(), expectedType), names1.end());
    EXPECT_NE(std::find(names2.begin(), names2.end(), expectedType), names2.end());

    names1.clear();
    EXPECT_TRUE(names1.empty());
    EXPECT_NE(std::find(names2.begin(), names2.end(), expectedType), names2.end());

    const auto namesFromManager = model->getDataManager()->getDataDefinitionClassnames();
    EXPECT_NE(std::find(namesFromManager.begin(), namesFromManager.end(), expectedType), namesFromManager.end());

    delete first;
    delete second;
}

TEST(SimulatorRuntimeTest, AttachedDataRemoveOnlyDetachesRegistryEntry) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    // Creates two managed model data objects and links one as a non-owning attachment of the other.
    auto* owner = new AttachedDataAccessProbe(model, "Owner");
    auto* attached = new AttachedDataAccessProbe(model, "Attached");
    owner->Attach("Ref", attached);

    // Detaches only the attachment mapping and verifies the attached object remains registered in the manager.
    owner->Detach("Ref");
    EXPECT_NE(model->getDataManager()->getDataDefinition("AttachedDataAccessProbe", "Attached"), nullptr);

    delete owner;
    delete attached;
}

TEST(SimulatorRuntimeTest, ModelDataManagerSupportsLookupByNameIdAndRank) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* alpha = new SnapshotDataDefinitionProbe(model, "Alpha");
    auto* beta = new SnapshotDataDefinitionProbe(model, "Beta");
    auto* manager = model->getDataManager();
    const std::string typeName = "SnapshotDataDefinitionProbe";

    EXPECT_EQ(manager->getNumberOfDataDefinitions(typeName), 2u);
    EXPECT_GE(manager->getNumberOfDataDefinitions(), 2u);
    EXPECT_EQ(manager->getDataDefinition(typeName, "Alpha"), alpha);
    EXPECT_EQ(manager->getDataDefinition(typeName, beta->getId()), beta);
    EXPECT_EQ(manager->getRankOf(typeName, "Alpha"), 0);
    EXPECT_EQ(manager->getRankOf(typeName, "Beta"), 1);
    EXPECT_EQ(manager->getRankOf(typeName, "Missing"), -1);

    delete alpha;
    delete beta;
}

TEST(SimulatorRuntimeTest, ModelDataManagerHasChangedCanBeToggledAndRecomputed) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* manager = model->getDataManager();
    auto* data = new SnapshotDataDefinitionProbe(model, "ChangeProbe");
    ASSERT_NE(data, nullptr);

    EXPECT_TRUE(manager->hasChanged());

    manager->setHasChanged(false);
    EXPECT_FALSE(manager->hasChanged());

    data->setName("ChangeProbeRenamed");
    EXPECT_TRUE(manager->hasChanged());

    delete data;
}

TEST(SimulatorRuntimeTest, EntityAttributeValuesRoundTripByNameAndIndex) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Entity* entity = model->createEntity("EntityA", true);
    ASSERT_NE(entity, nullptr);

    // Writes both scalar and indexed attribute values, creating missing attributes on demand.
    entity->setAttributeValue("AttrScalar", 42.5, "", true);
    entity->setAttributeValue("AttrIndexed", 7.25, "idx", true);

    EXPECT_DOUBLE_EQ(entity->getAttributeValue("AttrScalar", ""), 42.5);
    EXPECT_DOUBLE_EQ(entity->getAttributeValue("AttrIndexed", "idx"), 7.25);

    model->removeEntity(entity);
}

TEST(SimulatorRuntimeTest, EntityAttributeValuesSupportSparseNDIndexes) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Entity* entity = model->createEntity("EntitySparseND", true);
    ASSERT_NE(entity, nullptr);

    entity->setAttributeValue("AttrND", 12.75, "1,2,3,4", true);

    EXPECT_DOUBLE_EQ(entity->getAttributeValue("AttrND", "1,2,3,4"), 12.75);
    EXPECT_DOUBLE_EQ(entity->getAttributeValue("AttrND", "1,2,3,5"), 0.0);

    model->removeEntity(entity);
}

TEST(SimulatorRuntimeTest, EntityCopiesAttributeSparseInitialValuesOnCreation) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* attribute = new Attribute(model, "InitialMatrix");
    ASSERT_NE(attribute, nullptr);
    attribute->insertDimentionSize(2u);
    attribute->insertDimentionSize(3u);
    attribute->insertDimentionSize(4u);
    attribute->setInitialValue(9.5, "1,2,3");

    Entity* entity = model->createEntity("EntityWithInitialMatrix", true);
    ASSERT_NE(entity, nullptr);

    EXPECT_DOUBLE_EQ(entity->getAttributeValue("InitialMatrix", "1,2,3"), 9.5);
    EXPECT_DOUBLE_EQ(entity->getAttributeValue("InitialMatrix", "1,2,4"), 0.0);

    entity->setAttributeValue("InitialMatrix", 3.25, "1,2,3");
    EXPECT_DOUBLE_EQ(entity->getAttributeValue("InitialMatrix", "1,2,3"), 3.25);
    EXPECT_DOUBLE_EQ(attribute->getInitialValue("1,2,3"), 9.5);

    model->removeEntity(entity);
    delete attribute;
}

TEST(SimulatorRuntimeTest, RemovingEntityRemovesItFromDataManagerRegistry) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    const unsigned int entitiesBefore = model->getDataManager()->getNumberOfDataDefinitions("Entity");

    Entity* entity = model->createEntity("EntityB", true);
    ASSERT_NE(entity, nullptr);
    EXPECT_EQ(model->getDataManager()->getNumberOfDataDefinitions("Entity"), entitiesBefore + 1);

    model->removeEntity(entity);
    EXPECT_EQ(model->getDataManager()->getNumberOfDataDefinitions("Entity"), entitiesBefore);
}

TEST(SimulatorRuntimeTest, EntityAttributesCanBeSetAndReadByAttributeId) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Entity* first = model->createEntity("EntityC", true);
    Entity* second = model->createEntity("EntityD", true);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    auto* attribute = new Attribute(model, "Cost");
    ASSERT_NE(attribute, nullptr);
    const Util::identification attributeId = attribute->getId();

    first->setAttributeValue(attributeId, 13.5);
    second->setAttributeValue(attributeId, 21.0, "batch");

    EXPECT_DOUBLE_EQ(first->getAttributeValue(attributeId), 13.5);
    EXPECT_DOUBLE_EQ(second->getAttributeValue(attributeId, "batch"), 21.0);

    model->removeEntity(first);
    model->removeEntity(second);
    delete attribute;
}

TEST(SimulatorRuntimeTest, AttributeSupportsSparseInitialValuesAndPersistence) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    AttributeLifecycleProbe source(model, "AttributeSparseSource");
    source.insertDimentionSize(2u);
    source.insertDimentionSize(3u);
    source.insertDimentionSize(5u);
    source.setInitialValue(1.5, "");
    source.setInitialValue(8.25, "1,2,4");

    EXPECT_DOUBLE_EQ(source.getInitialValue(""), 1.5);
    EXPECT_DOUBLE_EQ(source.getInitialValue("1,2,4"), 8.25);
    EXPECT_DOUBLE_EQ(source.getInitialValue("1,2,5"), 0.0);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    AttributeLifecycleProbe loaded(model, "AttributeSparseLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));

    ASSERT_NE(loaded.getDimensionSizes(), nullptr);
    EXPECT_EQ(loaded.getDimensionSizes()->size(), 3u);
    EXPECT_DOUBLE_EQ(loaded.getInitialValue(""), 1.5);
    EXPECT_DOUBLE_EQ(loaded.getInitialValue("1,2,4"), 8.25);
    EXPECT_DOUBLE_EQ(loaded.getInitialValue("1,2,5"), 0.0);
}

TEST(SimulatorRuntimeTest, AttributeInitialValueTextParsesMatrices) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Attribute attribute(model, "AttributeMatrix");
    attribute.setInitialValuesText("[ [0.25, 0.75], [0.5, 0.5] ]");

    std::list<unsigned int>* dimensions = attribute.getDimensionSizes();
    ASSERT_NE(dimensions, nullptr);
    ASSERT_EQ(dimensions->size(), 2u);
    EXPECT_EQ(dimensions->front(), 2u);
    EXPECT_EQ(*std::next(dimensions->begin()), 2u);
    EXPECT_DOUBLE_EQ(attribute.getInitialValue("0,0"), 0.25);
    EXPECT_DOUBLE_EQ(attribute.getInitialValue("1,1"), 0.5);
    EXPECT_EQ(attribute.getInitialValuesText(), "[[0.25,0.75],[0.5,0.5]]");
}

TEST(SimulatorRuntimeTest, AttributeInitialValueTextParsesOctaveMatrixSyntax) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Attribute attribute(model, "AttributeOctaveMatrix");
    attribute.setInitialValuesText("[0.25 0.75; 0.5 0.5]");

    std::list<unsigned int>* dimensions = attribute.getDimensionSizes();
    ASSERT_NE(dimensions, nullptr);
    ASSERT_EQ(dimensions->size(), 2u);
    EXPECT_EQ(dimensions->front(), 2u);
    EXPECT_EQ(*std::next(dimensions->begin()), 2u);
    EXPECT_DOUBLE_EQ(attribute.getInitialValue("0,0"), 0.25);
    EXPECT_DOUBLE_EQ(attribute.getInitialValue("0,1"), 0.75);
    EXPECT_DOUBLE_EQ(attribute.getInitialValue("1,0"), 0.5);
    EXPECT_DOUBLE_EQ(attribute.getInitialValue("1,1"), 0.5);
}

TEST(SimulatorRuntimeTest, AttributeInitialValueTextRejectsInvalidTextWithoutThrowing) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    AttributeLifecycleProbe attribute(model, "AttributeInvalidInitialValue");
    std::string errorMessage;

    EXPECT_NO_THROW(attribute.setInitialValuesText("[0.1 0.2 0.3"));
    EXPECT_FALSE(attribute.isInitialValuesTextValid());
    EXPECT_FALSE(attribute.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("Unterminated"), std::string::npos);
    EXPECT_EQ(attribute.getInitialValuesText(), "[0.1 0.2 0.3");
}

TEST(SimulatorRuntimeTest, AttributeInitialValuePropertyUsesMultiLineTextEditorHint) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Attribute attribute(model, "AttributeMatrixEditorHint");

    GenesysKernel::SimulationControl* initialValueControl = nullptr;
    for (GenesysKernel::SimulationControl* control : *model->getControls()->list()) {
        if (control == nullptr) {
            continue;
        }
        if (control->getClassname() == Util::TypeOf<Attribute>()
            && control->getElementName() == attribute.getName()
            && control->getName() == "InitialValue") {
            initialValueControl = control;
            break;
        }
    }

    ASSERT_NE(initialValueControl, nullptr);
    EXPECT_EQ(initialValueControl->preferredEditorHint(), SimulationControlEditorHint::MultiLineText);
}

TEST(SimulatorRuntimeTest, InvalidDecideExpressionReferenceDiscoveryIsRecoverable) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);
    Decide decide(model, "InvalidExpressionDecide");
    decide.addConditions("unit(0,1) < 0.6");
    std::string errorMessage;
    EXPECT_NO_THROW(EXPECT_FALSE(ModelDataDefinition::Check(&decide, errorMessage)));
    EXPECT_NE(errorMessage.find("unit(0,1)"), std::string::npos);
    EXPECT_NO_THROW(EXPECT_FALSE(ModelDataDefinition::Check(&decide, errorMessage)));
}

TEST(SimulatorRuntimeTest, LoadingInvalidDecideExpressionIsRecoverableAndDoesNotPoisonNextLoad) {
    const std::string invalidPath = "/tmp/genesys_invalid_decide_" + std::to_string(::getpid()) + ".gen";
    const std::string validPath = "/tmp/genesys_valid_decide_" + std::to_string(::getpid()) + ".gen";
    ::unlink(invalidPath.c_str());
    ::unlink(validPath.c_str());

    Simulator sourceSimulator;
    sourceSimulator.getPluginManager()->autoInsertPlugins();
    Model* invalidModel = sourceSimulator.getModelManager()->newModel();
    ASSERT_NE(invalidModel, nullptr);
    auto* invalidDecide = new Decide(invalidModel, "InvalidPersistedDecide");
    invalidDecide->addConditions("unit(0,1) < 0.6");
    ASSERT_TRUE(invalidModel->save(invalidPath));

    Model* validModel = sourceSimulator.getModelManager()->newModel();
    ASSERT_NE(validModel, nullptr);
    auto* validDecide = new Decide(validModel, "ValidPersistedDecide");
    validDecide->addConditions("1 < 2");
    ASSERT_TRUE(validModel->save(validPath));

    Simulator loadedSimulator;
    loadedSimulator.getPluginManager()->autoInsertPlugins();
    Model* loadedInvalid = nullptr;
    EXPECT_NO_THROW(loadedInvalid = loadedSimulator.getModelManager()->loadModel(invalidPath));
    ASSERT_NE(loadedInvalid, nullptr);
    auto* restoredInvalid = dynamic_cast<Decide*>(
        loadedInvalid->getComponentManager()->find("InvalidPersistedDecide"));
    ASSERT_NE(restoredInvalid, nullptr);
    std::string validationErrors;
    EXPECT_FALSE(ModelDataDefinition::Check(restoredInvalid, validationErrors));
    EXPECT_NE(validationErrors.find("unit(0,1)"), std::string::npos);

    Model* loadedValid = nullptr;
    EXPECT_NO_THROW(loadedValid = loadedSimulator.getModelManager()->loadModel(validPath));
    ASSERT_NE(loadedValid, nullptr);
    EXPECT_NE(loadedValid->getComponentManager()->find("ValidPersistedDecide"), nullptr);
    ::unlink(invalidPath.c_str());
    ::unlink(validPath.c_str());
}

TEST(SimulatorRuntimeTest, InvalidExpressionReferenceDiscoveryDoesNotThrowForSyntaxOrLexicalErrors) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);
    Variable variable(model, "VariableA");
    std::map<std::string, std::list<std::string>*> references;
    EXPECT_NO_THROW(model->checkReferencesToDataDefinitions("VariableA + 1", &references));
    ASSERT_TRUE(references.find(Util::TypeOf<Variable>()) != references.end());
    ASSERT_NE(references[Util::TypeOf<Variable>()], nullptr);
    EXPECT_EQ(references[Util::TypeOf<Variable>()]->front(), "VariableA");
    for (auto& entry : references) delete entry.second;
    references.clear();

    // Distribution syntax is parsed without evaluating or sampling it.
    EXPECT_NO_THROW(model->checkReferencesToDataDefinitions("unif(0,1)", &references));
    EXPECT_TRUE(references.empty());

    EXPECT_NO_THROW(model->checkReferencesToDataDefinitions("VariableA + (", &references));
    for (auto& entry : references) delete entry.second;
    references.clear();
    EXPECT_NO_THROW(model->checkReferencesToDataDefinitions("VariableA + @", &references));
    for (auto& entry : references) delete entry.second;
}

TEST(SimulatorRuntimeTest, ModelDataDefinitionAccessorsExposeStableStateAndMetadata) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* probe = new SnapshotDataDefinitionProbe(model, "ProbeMetadata");
    ASSERT_NE(probe, nullptr);

    EXPECT_FALSE(probe->getClassname().empty());
    EXPECT_GT(probe->getId(), 0u);
    EXPECT_EQ(probe->getName(), "ProbeMetadata");
    EXPECT_FALSE(probe->hasChanged());

    probe->setModelLevel(3u);
    EXPECT_EQ(probe->getLevel(), 3u);

    const bool initialReportStatistics = probe->isReportStatistics();
    probe->setReportStatistics(!initialReportStatistics);
    EXPECT_EQ(probe->isReportStatistics(), !initialReportStatistics);
    EXPECT_TRUE(probe->hasChanged());

    delete probe;
}

TEST(SimulatorRuntimeTest, ModelDataDefinitionDestructorRemovesOwnedPropertyFromModelControls) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    g_countingControlProbeDestructorCount = 0;
    const unsigned int controlsBefore = model->getControls()->size();

    auto* owner = new LifecycleModelDataDefinitionProbe(model, "OwnerLifecycle");
    const unsigned int controlsAfterOwnerConstruction = model->getControls()->size();

    auto* ownedProperty = new CountingSimulationControlProbe(owner->getName(), "OwnedProperty");
    // Registers the owned property in the model controls and owner property list so destructor cleanup is observable.
    model->getControls()->insert(ownedProperty);
    owner->AttachOwnedProperty(ownedProperty);

    EXPECT_EQ(model->getControls()->size(), controlsAfterOwnerConstruction + 1);

    delete owner;

    EXPECT_EQ(model->getControls()->size(), controlsBefore);
    EXPECT_EQ(g_countingControlProbeDestructorCount, 1u);
}

TEST(SimulatorRuntimeTest, ModelDataDefinitionDestructorDeletesOwnedInternalData) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    g_countingChildProbeDestructorCount = 0;

    auto* owner = new LifecycleModelDataDefinitionProbe(model, "OwnerWithChild");
    auto* child = new CountingChildDataDefinitionProbe(model, "OwnedChild");

    // Declares child as owned internal data so owner teardown must delete it.
    owner->AttachInternalData("child", child);

    delete owner;

    EXPECT_EQ(g_countingChildProbeDestructorCount, 1u);
}

TEST(SimulatorRuntimeTest, ModelDataDefinitionDestructorDeletesMultipleOwnedInternalDataChildren) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    g_countingChildProbeDestructorCount = 0;

    auto* owner = new LifecycleModelDataDefinitionProbe(model, "OwnerWithMultipleChildren");
    auto* childA = new CountingChildDataDefinitionProbe(model, "OwnedChildA");
    auto* childB = new CountingChildDataDefinitionProbe(model, "OwnedChildB");

    // Declares two owned internal data children so owner teardown must delete both instances.
    owner->AttachInternalData("childA", childA);
    owner->AttachInternalData("childB", childB);

    delete owner;

    EXPECT_EQ(g_countingChildProbeDestructorCount, 2u);
}

TEST(SimulatorRuntimeTest, ModelDataDefinitionDestructorDoesNotDeleteAttachedDataTarget) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* owner = new LifecycleModelDataDefinitionProbe(model, "OwnerAttached");
    auto* attached = new LifecycleModelDataDefinitionProbe(model, "AttachedTarget");

    // Registers a non-owning attachment that must survive owner destruction.
    owner->AttachData("attached", attached);

    delete owner;

    EXPECT_NE(model->getDataManager()->getDataDefinition("LifecycleModelDataDefinitionProbe", "AttachedTarget"), nullptr);

    delete attached;
}

TEST(SimulatorRuntimeTest, ModelDataDefinitionDestructorRemovesOwnedPropertyAlsoRegisteredAsResponse) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    g_countingControlProbeDestructorCount = 0;
    const unsigned int controlsBefore = model->getControls()->size();
    const unsigned int responsesBefore = model->getResponses()->size();

    auto* owner = new LifecycleModelDataDefinitionProbe(model, "OwnerControlAndResponse");
    const unsigned int controlsAfterOwnerConstruction = model->getControls()->size();
    const unsigned int responsesAfterOwnerConstruction = model->getResponses()->size();

    auto* ownedProperty = new CountingSimulationControlProbe(owner->getName(), "OwnedControlAndResponse");
    // Registers the same owned property in controls and responses so destructor cleanup must remove both references.
    model->getControls()->insert(ownedProperty);
    model->getResponses()->insert(static_cast<GenesysKernel::SimulationResponse*>(ownedProperty));
    owner->AttachOwnedProperty(ownedProperty);

    EXPECT_EQ(model->getControls()->size(), controlsAfterOwnerConstruction + 1);
    EXPECT_EQ(model->getResponses()->size(), responsesAfterOwnerConstruction + 1);

    delete owner;

    EXPECT_EQ(model->getControls()->size(), controlsBefore);
    EXPECT_EQ(model->getResponses()->size(), responsesBefore);
    EXPECT_EQ(g_countingControlProbeDestructorCount, 1u);
}

TEST(SimulatorRuntimeTest, QueueFirstOnEmptyQueueReturnsNullptr) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Queue queue(model, "QueueEmpty");
    queue.setReportStatistics(false);

    EXPECT_EQ(queue.first(), nullptr);
    EXPECT_EQ(queue.size(), 0u);
}

TEST(SimulatorRuntimeTest, QueueRemoveElementDeletesOwnedWaiting) {
    g_countingWaitingProbeDestructorCount = 0;

    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Queue queue(model, "QueueRemove");
    queue.setReportStatistics(false);
    Entity* entity = model->createEntity("QueueRemoveEntity", true);
    ASSERT_NE(entity, nullptr);

    auto* waiting = new CountingWaitingProbe(entity, 0.0, nullptr);
    queue.insertElement(waiting);
    queue.removeElement(waiting);

    EXPECT_EQ(queue.size(), 0u);
    EXPECT_EQ(g_countingWaitingProbeDestructorCount, 1u);
}

TEST(SimulatorRuntimeTest, QueueInitBetweenReplicationsDeletesOwnedWaiting) {
    g_countingWaitingProbeDestructorCount = 0;

    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    QueueLifecycleProbe queue(model, "QueueInit");
    queue.setReportStatistics(false);
    Entity* entityA = model->createEntity("QueueInitEntityA", true);
    Entity* entityB = model->createEntity("QueueInitEntityB", true);
    ASSERT_NE(entityA, nullptr);
    ASSERT_NE(entityB, nullptr);

    queue.insertElement(new CountingWaitingProbe(entityA, 0.0, nullptr));
    queue.insertElement(new CountingWaitingProbe(entityB, 0.0, nullptr));
    queue.InitBetweenReplicationsProbe();

    EXPECT_EQ(queue.size(), 0u);
    EXPECT_EQ(g_countingWaitingProbeDestructorCount, 2u);
}

TEST(SimulatorRuntimeTest, QueueDestructorDeletesRemainingOwnedWaiting) {
    g_countingWaitingProbeDestructorCount = 0;

    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Entity* entityA = model->createEntity("QueueDestructorEntityA", true);
    Entity* entityB = model->createEntity("QueueDestructorEntityB", true);
    ASSERT_NE(entityA, nullptr);
    ASSERT_NE(entityB, nullptr);

    auto* queue = new Queue(model, "QueueDestructor");
    queue->setReportStatistics(false);
    queue->insertElement(new CountingWaitingProbe(entityA, 0.0, nullptr));
    queue->insertElement(new CountingWaitingProbe(entityB, 0.0, nullptr));
    delete queue;

    EXPECT_EQ(g_countingWaitingProbeDestructorCount, 2u);
}

TEST(SimulatorRuntimeTest, QueueOrderRuleFifoKeepsArrivalOrder) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Queue queue(model, "QueueFIFO");
    queue.setReportStatistics(false);
    queue.setOrderRule(Queue::OrderRule::FIFO);

    Entity* firstEntity = model->createEntity("QueueFIFOEntityA", true);
    Entity* secondEntity = model->createEntity("QueueFIFOEntityB", true);
    Entity* thirdEntity = model->createEntity("QueueFIFOEntityC", true);
    ASSERT_NE(firstEntity, nullptr);
    ASSERT_NE(secondEntity, nullptr);
    ASSERT_NE(thirdEntity, nullptr);

    queue.insertElement(new Waiting(firstEntity, 0.0, nullptr));
    queue.insertElement(new Waiting(secondEntity, 0.0, nullptr));
    queue.insertElement(new Waiting(thirdEntity, 0.0, nullptr));

    ASSERT_NE(queue.getAtRank(0), nullptr);
    ASSERT_NE(queue.getAtRank(1), nullptr);
    ASSERT_NE(queue.getAtRank(2), nullptr);
    EXPECT_EQ(queue.getAtRank(0)->getEntity(), firstEntity);
    EXPECT_EQ(queue.getAtRank(1)->getEntity(), secondEntity);
    EXPECT_EQ(queue.getAtRank(2)->getEntity(), thirdEntity);
}

TEST(SimulatorRuntimeTest, QueueOrderRuleLifoPlacesLatestArrivalFirst) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Queue queue(model, "QueueLIFO");
    queue.setReportStatistics(false);
    queue.setOrderRule(Queue::OrderRule::LIFO);

    Entity* firstEntity = model->createEntity("QueueLIFOEntityA", true);
    Entity* secondEntity = model->createEntity("QueueLIFOEntityB", true);
    Entity* thirdEntity = model->createEntity("QueueLIFOEntityC", true);
    ASSERT_NE(firstEntity, nullptr);
    ASSERT_NE(secondEntity, nullptr);
    ASSERT_NE(thirdEntity, nullptr);

    queue.insertElement(new Waiting(firstEntity, 0.0, nullptr));
    queue.insertElement(new Waiting(secondEntity, 0.0, nullptr));
    queue.insertElement(new Waiting(thirdEntity, 0.0, nullptr));

    ASSERT_NE(queue.first(), nullptr);
    EXPECT_EQ(queue.first()->getEntity(), thirdEntity);
    EXPECT_EQ(queue.getAtRank(1)->getEntity(), secondEntity);
    EXPECT_EQ(queue.getAtRank(2)->getEntity(), firstEntity);
}

TEST(SimulatorRuntimeTest, QueueOrderRuleHighestValueRanksByAttributeDescending) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* priority = new Attribute(model, "Priority");
    ASSERT_NE(priority, nullptr);
    const Util::identification priorityId = priority->getId();

    Queue queue(model, "QueueHighestValue");
    queue.setReportStatistics(false);
    queue.setAttributeName(priority->getName());
    queue.setOrderRule(Queue::OrderRule::HIGHESTVALUE);

    Entity* low = model->createEntity("QueueHighestLow", true);
    Entity* high = model->createEntity("QueueHighestHigh", true);
    Entity* mid = model->createEntity("QueueHighestMid", true);
    ASSERT_NE(low, nullptr);
    ASSERT_NE(high, nullptr);
    ASSERT_NE(mid, nullptr);
    low->setAttributeValue(priorityId, 1.0);
    high->setAttributeValue(priorityId, 9.0);
    mid->setAttributeValue(priorityId, 5.0);

    queue.insertElement(new Waiting(low, 0.0, nullptr));
    queue.insertElement(new Waiting(high, 0.0, nullptr));
    queue.insertElement(new Waiting(mid, 0.0, nullptr));

    EXPECT_EQ(queue.getAtRank(0)->getEntity(), high);
    EXPECT_EQ(queue.getAtRank(1)->getEntity(), mid);
    EXPECT_EQ(queue.getAtRank(2)->getEntity(), low);

    delete priority;
}

TEST(SimulatorRuntimeTest, QueueOrderRuleSmallestValueRanksByAttributeAscending) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* priority = new Attribute(model, "PrioritySmallest");
    ASSERT_NE(priority, nullptr);
    const Util::identification priorityId = priority->getId();

    Queue queue(model, "QueueSmallestValue");
    queue.setReportStatistics(false);
    queue.setAttributeName(priority->getName());
    queue.setOrderRule(Queue::OrderRule::SMALLESTVALUE);

    Entity* high = model->createEntity("QueueSmallestHigh", true);
    Entity* low = model->createEntity("QueueSmallestLow", true);
    Entity* mid = model->createEntity("QueueSmallestMid", true);
    ASSERT_NE(high, nullptr);
    ASSERT_NE(low, nullptr);
    ASSERT_NE(mid, nullptr);
    high->setAttributeValue(priorityId, 9.0);
    low->setAttributeValue(priorityId, 1.0);
    mid->setAttributeValue(priorityId, 5.0);

    queue.insertElement(new Waiting(high, 0.0, nullptr));
    queue.insertElement(new Waiting(low, 0.0, nullptr));
    queue.insertElement(new Waiting(mid, 0.0, nullptr));

    EXPECT_EQ(queue.getAtRank(0)->getEntity(), low);
    EXPECT_EQ(queue.getAtRank(1)->getEntity(), mid);
    EXPECT_EQ(queue.getAtRank(2)->getEntity(), high);

    delete priority;
}

TEST(SimulatorRuntimeTest, QueueOrderRuleAttributeTieUsesFifoTiebreaker) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* priority = new Attribute(model, "PriorityTie");
    ASSERT_NE(priority, nullptr);
    const Util::identification priorityId = priority->getId();

    Queue queue(model, "QueueTieFIFO");
    queue.setReportStatistics(false);
    queue.setAttributeName(priority->getName());
    queue.setOrderRule(Queue::OrderRule::HIGHESTVALUE);

    Entity* firstTie = model->createEntity("QueueTieFirst", true);
    Entity* secondTie = model->createEntity("QueueTieSecond", true);
    Entity* highest = model->createEntity("QueueTieHighest", true);
    ASSERT_NE(firstTie, nullptr);
    ASSERT_NE(secondTie, nullptr);
    ASSERT_NE(highest, nullptr);
    firstTie->setAttributeValue(priorityId, 5.0);
    secondTie->setAttributeValue(priorityId, 5.0);
    highest->setAttributeValue(priorityId, 7.0);

    queue.insertElement(new Waiting(firstTie, 0.0, nullptr));
    queue.insertElement(new Waiting(secondTie, 0.0, nullptr));
    queue.insertElement(new Waiting(highest, 0.0, nullptr));

    EXPECT_EQ(queue.getAtRank(0)->getEntity(), highest);
    EXPECT_EQ(queue.getAtRank(1)->getEntity(), firstTie);
    EXPECT_EQ(queue.getAtRank(2)->getEntity(), secondTie);

    delete priority;
}

TEST(SimulatorRuntimeTest, QueueCheckFailsWhenAttributeRuleHasNoAttributeName) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    QueueValidationProbe queue(model, "QueueCheckMissingAttr");
    queue.setOrderRule(Queue::OrderRule::HIGHESTVALUE);

    std::string errorMessage;
    EXPECT_FALSE(queue.CheckProbe(errorMessage));
    EXPECT_FALSE(errorMessage.empty());
}

TEST(SimulatorRuntimeTest, QueueCheckPassesWhenAttributeRuleHasValidAttributeName) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* priority = new Attribute(model, "PriorityCheck");
    ASSERT_NE(priority, nullptr);

    QueueValidationProbe queue(model, "QueueCheckValidAttr");
    queue.setOrderRule(Queue::OrderRule::SMALLESTVALUE);
    queue.setAttributeName(priority->getName());

    std::string errorMessage;
    EXPECT_TRUE(queue.CheckProbe(errorMessage));
    EXPECT_TRUE(errorMessage.empty());

    delete priority;
}

TEST(SimulatorRuntimeTest, VariableInitBetweenReplicationsCopiesWithoutAliasingInitialValues) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    VariableLifecycleProbe variable(model, "VariableResetNoAlias");
    variable.setInitialValue(10.0, "idx");
    variable.InitBetweenReplicationsProbe();

    variable.setValue(77.0, "idx");

    EXPECT_DOUBLE_EQ(variable.getValue("idx"), 77.0);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("idx"), 10.0);
}

TEST(SimulatorRuntimeTest, VariableSupportsScalarOneTwoAndNDIndexesWithSparseDefault) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    VariableLifecycleProbe variable(model, "VariableSparseND");
    variable.setValue(1.0, "");
    variable.setValue(2.0, "4");
    variable.setValue(3.0, "1,2");
    variable.setValue(4.0, "1,2,3,4,5");

    EXPECT_DOUBLE_EQ(variable.getValue(""), 1.0);
    EXPECT_DOUBLE_EQ(variable.getValue("4"), 2.0);
    EXPECT_DOUBLE_EQ(variable.getValue("1,2"), 3.0);
    EXPECT_DOUBLE_EQ(variable.getValue("1,2,3,4,5"), 4.0);
    EXPECT_DOUBLE_EQ(variable.getValue("1,2,3,4,6"), 0.0);
}

TEST(SimulatorRuntimeTest, VariableInitBetweenReplicationsRestoresCurrentValueFromInitial) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    VariableLifecycleProbe variable(model, "VariableResetRestores");
    variable.setInitialValue(21.5, "slot");
    variable.setValue(3.0, "slot");

    variable.InitBetweenReplicationsProbe();

    EXPECT_DOUBLE_EQ(variable.getValue("slot"), 21.5);
}

TEST(SimulatorRuntimeTest, VariableSavePersistsMultipleDimensionsWithIncreasingIndexes) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    VariableLifecycleProbe variable(model, "VariablePersistDimensions");
    variable.insertDimentionSize(3u);
    variable.insertDimentionSize(5u);
    variable.insertDimentionSize(7u);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    variable.SaveInstanceProbe(&fields, true);

    EXPECT_EQ(fields.loadField("dimensions", 0u), 3u);
    EXPECT_EQ(fields.loadField("dimension[0]", 0u), 3u);
    EXPECT_EQ(fields.loadField("dimension[1]", 0u), 5u);
    EXPECT_EQ(fields.loadField("dimension[2]", 0u), 7u);
}

TEST(SimulatorRuntimeTest, VariableSaveAndLoadPreservesInitialValues) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    VariableLifecycleProbe source(model, "VariablePersistValuesSource");
    source.setInitialValue(4.25, "");
    source.setInitialValue(8.5, "1,1");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    VariableLifecycleProbe loaded(model, "VariablePersistValuesLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));

    EXPECT_DOUBLE_EQ(loaded.getInitialValue(""), 4.25);
    EXPECT_DOUBLE_EQ(loaded.getInitialValue("1,1"), 8.5);
}

TEST(SimulatorRuntimeTest, VariableSaveAndLoadPreservesNDInitialValues) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    VariableLifecycleProbe source(model, "VariablePersistNDSource");
    source.insertDimentionSize(2u);
    source.insertDimentionSize(3u);
    source.insertDimentionSize(4u);
    source.insertDimentionSize(5u);
    source.setInitialValue(17.75, "1,2,3,4");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    VariableLifecycleProbe loaded(model, "VariablePersistNDLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));

    EXPECT_EQ(loaded.getDimensionSizes()->size(), 4u);
    EXPECT_DOUBLE_EQ(loaded.getInitialValue("1,2,3,4"), 17.75);
    EXPECT_DOUBLE_EQ(loaded.getInitialValue("1,2,3,5"), 0.0);
}

TEST(SimulatorRuntimeTest, VariableLoadedCurrentAndInitialContainersRemainIndependentAfterReset) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    VariableLifecycleProbe source(model, "VariableContainerIndependenceSource");
    source.setInitialValue(12.0, "shared");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    VariableLifecycleProbe loaded(model, "VariableContainerIndependenceLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    loaded.InitBetweenReplicationsProbe();

    ASSERT_NE(loaded.getValues(), nullptr);
    EXPECT_DOUBLE_EQ(loaded.getValue("shared"), 12.0);
    loaded.setValue(44.0, "shared");
    EXPECT_DOUBLE_EQ(loaded.getValue("shared"), 44.0);
    EXPECT_DOUBLE_EQ(loaded.getInitialValue("shared"), 12.0);
    loaded.setInitialValue(66.0, "shared");
    EXPECT_DOUBLE_EQ(loaded.getInitialValue("shared"), 66.0);
    EXPECT_DOUBLE_EQ(loaded.getValue("shared"), 44.0);
}

TEST(SimulatorRuntimeTest, VariableShowIncludesVariableSpecificValues) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    VariableLifecycleProbe variable(model, "VariableShowDetails");
    variable.setValue(3.14, "pi");

    const std::string shown = variable.show();
    EXPECT_NE(shown.find("values:{"), std::string::npos);
    EXPECT_NE(shown.find("pi="), std::string::npos);
}

TEST(SimulatorRuntimeTest, ScheduleDestructorDeletesOwnedSchedulableItemsSafely) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* schedule = new ScheduleProbe(model, "ScheduleLifecycle");
    schedule->getSchedulableItems()->insert(new SchedulableItem("1", 1.0));
    schedule->getSchedulableItems()->insert(new SchedulableItem("2", 2.0));

    EXPECT_NO_THROW(delete schedule);
}

TEST(SimulatorRuntimeTest, ScheduleLoadInstanceReplacesSchedulableItemsWithoutKeepingOldPointers) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ScheduleProbe firstPersisted(model, "ScheduleReloadFirst");
    firstPersisted.setRepeatAfterLast(false);
    firstPersisted.getSchedulableItems()->insert(new SchedulableItem("stale", 4.0));
    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fieldsFirst(persistence);
    firstPersisted.SaveInstanceProbe(&fieldsFirst, true);

    ScheduleProbe secondPersisted(model, "ScheduleReloadSecond");
    secondPersisted.setRepeatAfterLast(false);
    secondPersisted.getSchedulableItems()->insert(new SchedulableItem("11", 3.0));
    secondPersisted.getSchedulableItems()->insert(new SchedulableItem("22", 5.0, SchedulableItem::Rule::WAIT));
    GenesysKernel::PersistenceRecord fieldsSecond(persistence);
    secondPersisted.SaveInstanceProbe(&fieldsSecond, true);

    ScheduleProbe schedule(model, "ScheduleReloadTarget");
    ASSERT_TRUE(schedule.LoadInstanceProbe(&fieldsFirst));
    ASSERT_EQ(schedule.getSchedulableItems()->size(), 1u);
    ASSERT_EQ(schedule.getSchedulableItems()->getAtRank(0)->getExpression(), "stale");

    ASSERT_TRUE(schedule.LoadInstanceProbe(&fieldsSecond));
    ASSERT_EQ(schedule.getSchedulableItems()->size(), 2u);
    EXPECT_EQ(schedule.getSchedulableItems()->getAtRank(0)->getExpression(), "11");
    EXPECT_DOUBLE_EQ(schedule.getSchedulableItems()->getAtRank(0)->getDuration(), 3.0);
    EXPECT_EQ(schedule.getSchedulableItems()->getAtRank(1)->getExpression(), "22");
    EXPECT_DOUBLE_EQ(schedule.getSchedulableItems()->getAtRank(1)->getDuration(), 5.0);
}

TEST(SimulatorRuntimeTest, ScheduleGetExpressionReturnsSafeFallbackForEmptyList) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Schedule schedule(model, "ScheduleEmptyExpression");
    EXPECT_EQ(schedule.getExpression(), "");
}

TEST(SimulatorRuntimeTest, ScheduleGetExpressionHandlesNonRepeatingAndReturnsLastAfterEnd) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ScheduleProbe schedule(model, "ScheduleNonRepeatExpression");
    schedule.setRepeatAfterLast(false);
    schedule.getSchedulableItems()->insert(new SchedulableItem("1", 2.0));
    schedule.getSchedulableItems()->insert(new SchedulableItem("2", 3.0));

    EXPECT_EQ(schedule.getExpression(), "1");

    ReplicationStartEventInjector injector{model, &schedule, false, 10.0, "AdvanceTimeForSchedule"};
    model->getOnEventManager()->addOnReplicationStartHandler(&injector, &ReplicationStartEventInjector::OnReplicationStart);
    model->getSimulation()->setReplicationLength(20.0);
    model->getSimulation()->start();

    EXPECT_DOUBLE_EQ(model->getSimulation()->getSimulatedTime(), 10.0);
    EXPECT_EQ(schedule.getExpression(), "2");
}

TEST(SimulatorRuntimeTest, ScheduleGetExpressionRepeatsWithPositiveCycleDurations) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ScheduleProbe schedule(model, "ScheduleRepeatExpression");
    schedule.setRepeatAfterLast(true);
    schedule.getSchedulableItems()->insert(new SchedulableItem("1", 2.0));
    schedule.getSchedulableItems()->insert(new SchedulableItem("2", 3.0));

    EXPECT_EQ(schedule.getExpression(), "1");

    ReplicationStartEventInjector injector{model, &schedule, false, 8.0, "AdvanceTimeForScheduleRepeat"};
    model->getOnEventManager()->addOnReplicationStartHandler(&injector, &ReplicationStartEventInjector::OnReplicationStart);
    model->getSimulation()->setReplicationLength(20.0);
    model->getSimulation()->start();

    EXPECT_DOUBLE_EQ(model->getSimulation()->getSimulatedTime(), 8.0);
    EXPECT_EQ(schedule.getExpression(), "2");
}

TEST(SimulatorRuntimeTest, ScheduleCheckFailsForRepeatingCyclesWithZeroTotalDuration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ScheduleProbe schedule(model, "ScheduleInvalidZeroCycle");
    schedule.setRepeatAfterLast(true);
    schedule.getSchedulableItems()->insert(new SchedulableItem("1", 0.0));
    schedule.getSchedulableItems()->insert(new SchedulableItem("2", 0.0));

    std::string errorMessage;
    EXPECT_FALSE(schedule.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("duration > 0"), std::string::npos);
}

TEST(SimulatorRuntimeTest, ScheduleCheckPassesForValidRepeatingConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ScheduleProbe schedule(model, "ScheduleValidCheck");
    schedule.setRepeatAfterLast(true);
    schedule.getSchedulableItems()->insert(new SchedulableItem("1", 1.0));
    schedule.getSchedulableItems()->insert(new SchedulableItem("2", 0.0));

    std::string errorMessage;
    EXPECT_TRUE(schedule.CheckProbe(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
    EXPECT_NE(schedule.show().find("items=2"), std::string::npos);
    EXPECT_NE(schedule.show().find("repeatAfterLast=true"), std::string::npos);
    EXPECT_NO_THROW(schedule.CreateInternalAndAttachedDataProbe());
}

TEST(SimulatorRuntimeTest, ResourceSettersUpdateState) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ResourceProbe resource(model, "ResourceSetterCheck");
    Schedule schedule(model, "ResourceSetterSchedule");

    resource.setResourceState(Resource::ResourceState::FAILED);
    resource.setCostBusyTimeUnit(11.25);
    resource.setCostIdleTimeUnit(7.5);
    resource.setCostPerUse(3.5);
    resource.setCapacitySchedule(&schedule);

    EXPECT_EQ(resource.getResourceState(), Resource::ResourceState::FAILED);
    EXPECT_DOUBLE_EQ(resource.getCostBusyTimeUnit(), 11.25);
    EXPECT_DOUBLE_EQ(resource.getCostIdleTimeUnit(), 7.5);
    EXPECT_DOUBLE_EQ(resource.getCostPerUse(), 3.5);
    EXPECT_EQ(resource.getCapacitySchedule(), &schedule);
}

TEST(SimulatorRuntimeTest, ResourceCheckFailsForInvalidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ResourceProbe capacityZero(model, "ResourceCheckCapacityZero");
    capacityZero.setCapacity(0u);
    std::string errorMessage;
    EXPECT_FALSE(capacityZero.CheckProbe(errorMessage));

    ResourceProbe negativeCost(model, "ResourceCheckNegativeCost");
    negativeCost.setCostPerUse(-1.0);
    errorMessage.clear();
    EXPECT_FALSE(negativeCost.CheckProbe(errorMessage));

    Schedule invalidSchedule(model, "ResourceCheckInvalidSchedule");
    ResourceProbe invalidScheduleResource(model, "ResourceCheckWithInvalidSchedule");
    invalidScheduleResource.setCapacitySchedule(&invalidSchedule);
    errorMessage.clear();
    EXPECT_FALSE(invalidScheduleResource.CheckProbe(errorMessage));

    Failure invalidFailure(model, "ResourceCheckInvalidFailure");
    invalidFailure.setFailureType(Failure::FailureType::COUNT);
    invalidFailure.setCountExpression(")");
    ResourceProbe invalidFailureResource(model, "ResourceCheckWithInvalidFailure");
    invalidFailureResource.insertFailure(&invalidFailure);
    errorMessage.clear();
    EXPECT_FALSE(invalidFailureResource.CheckProbe(errorMessage));
}

TEST(SimulatorRuntimeTest, ResourceCheckPassesForValidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Schedule schedule(model, "ResourceCheckValidSchedule");
    schedule.getSchedulableItems()->insert(new SchedulableItem("2", 10.0));

    Failure failure(model, "ResourceCheckValidFailure");
    failure.setFailureType(Failure::FailureType::COUNT);
    failure.setCountExpression("3");
    failure.setDownTimeExpression("1");

    ResourceProbe resource(model, "ResourceCheckValid");
    resource.setCapacity(2u);
    resource.setCostBusyTimeUnit(1.0);
    resource.setCostIdleTimeUnit(0.0);
    resource.setCostPerUse(0.5);
    resource.setCapacitySchedule(&schedule);
    resource.insertFailure(&failure);

    std::string errorMessage;
    EXPECT_TRUE(resource.CheckProbe(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST(SimulatorRuntimeTest, ResourceSaveAndLoadPreservesCapacityScheduleReference) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Schedule schedule(model, "ResourcePersistSchedule");
    ResourceProbe source(model, "ResourcePersistScheduleSource");
    source.setCapacitySchedule(&schedule);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    ResourceProbe loaded(model, "ResourcePersistScheduleLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));

    EXPECT_EQ(loaded.getCapacitySchedule(), &schedule);
}

TEST(SimulatorRuntimeTest, ResourceSaveAndLoadPreservesFailuresReferenceList) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Failure failureA(model, "ResourcePersistFailureA");
    Failure failureB(model, "ResourcePersistFailureB");
    ResourceProbe source(model, "ResourcePersistFailureSource");
    source.insertFailure(&failureA);
    source.insertFailure(&failureB);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    ResourceProbe loaded(model, "ResourcePersistFailureLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    loaded.CreateInternalAndAttachedDataProbe();

    auto* attached = loaded.getAttachedData();
    const std::string keyPrefix = loaded.getName() + ".Failure.";
    ASSERT_EQ(attached->count(keyPrefix + "ResourcePersistFailureA"), 1u);
    ASSERT_EQ(attached->count(keyPrefix + "ResourcePersistFailureB"), 1u);
    EXPECT_EQ(attached->at(keyPrefix + "ResourcePersistFailureA"), &failureA);
    EXPECT_EQ(attached->at(keyPrefix + "ResourcePersistFailureB"), &failureB);
}

TEST(SimulatorRuntimeTest, ResourceRecheckKeepsAttachedDataConsistent) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Schedule scheduleA(model, "ResourceRecheckScheduleA");
    Schedule scheduleB(model, "ResourceRecheckScheduleB");
    Failure failureA(model, "ResourceRecheckFailureA");
    Failure failureB(model, "ResourceRecheckFailureB");

    ResourceProbe resource(model, "ResourceRecheckAttached");
    resource.setCapacitySchedule(&scheduleA);
    resource.insertFailure(&failureA);
    resource.CreateInternalAndAttachedDataProbe();

    auto* attached = resource.getAttachedData();
    ASSERT_EQ(attached->at("ResourceRecheckAttached.CapacitySchedule"), &scheduleA);
    ASSERT_EQ(attached->at("ResourceRecheckAttached.Failure.ResourceRecheckFailureA"), &failureA);

    resource.removeFailure(&failureA);
    resource.insertFailure(&failureB);
    resource.setCapacitySchedule(&scheduleB);
    resource.CreateInternalAndAttachedDataProbe();

    EXPECT_EQ(attached->at("ResourceRecheckAttached.CapacitySchedule"), &scheduleB);
    EXPECT_EQ(attached->at("ResourceRecheckAttached.Failure.ResourceRecheckFailureB"), &failureB);
    EXPECT_EQ(attached->count("ResourceRecheckAttached.Failure.ResourceRecheckFailureA"), 0u);

    resource.setCapacitySchedule(nullptr);
    resource.removeFailure(&failureB);
    resource.CreateInternalAndAttachedDataProbe();

    EXPECT_EQ(attached->count("ResourceRecheckAttached.CapacitySchedule"), 0u);
    EXPECT_EQ(attached->count("ResourceRecheckAttached.Failure.ResourceRecheckFailureB"), 0u);
}

TEST(SimulatorRuntimeTest, ResourceToggleReportStatisticsClearsAndRecreatesInternalPointersSafely) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ResourceProbe resource(model, "ResourceToggleStats");
    resource.setReportStatistics(true);
    resource.CreateInternalAndAttachedDataProbe();
    EXPECT_TRUE(ResourceTestProbe::HasStatisticsInternals(resource));

    resource.setReportStatistics(false);
    resource.CreateInternalAndAttachedDataProbe();
    EXPECT_FALSE(ResourceTestProbe::HasStatisticsInternals(resource));

    resource.setReportStatistics(true);
    resource.CreateInternalAndAttachedDataProbe();
    EXPECT_TRUE(ResourceTestProbe::HasStatisticsInternals(resource));
}

TEST(SimulatorRuntimeTest, ResourceDestructorCleansOwnedHandlersContainers) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    std::weak_ptr<int> weakCapture;
    {
        auto* resource = new ResourceProbe(model, "ResourceDestructorLifecycle");
        auto capture = std::make_shared<int>(42);
        weakCapture = capture;

        Resource::ResourceEventHandler handler = [capture](Resource*) {
            (void)capture;
        };
        resource->addReleaseResourceEventHandler(handler, nullptr, 1u);
        ASSERT_FALSE(weakCapture.expired());
        delete resource;
    }

    EXPECT_TRUE(weakCapture.expired());
}

TEST(SimulatorRuntimeTest, FailureDestructorReleasesOwnedContainersAndDetachesResources) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ResourceProbe resourceA(model, "FailureLifecycleResourceA");
    ResourceProbe resourceB(model, "FailureLifecycleResourceB");

    auto* failure = new FailureProbe(model, "FailureLifecycle");
    failure->addResource(&resourceA);
    failure->addResource(&resourceB);

    ASSERT_TRUE(ResourceTestProbe::HasFailure(resourceA, failure));
    ASSERT_TRUE(ResourceTestProbe::HasFailure(resourceB, failure));
    ASSERT_EQ(ResourceTestProbe::FailureCount(resourceA), 1u);
    ASSERT_EQ(ResourceTestProbe::FailureCount(resourceB), 1u);

    delete failure;

    EXPECT_EQ(ResourceTestProbe::FailureCount(resourceA), 0u);
    EXPECT_EQ(ResourceTestProbe::FailureCount(resourceB), 0u);
}

TEST(SimulatorRuntimeTest, FailureAddResourceMaintainsBidirectionalAssociationWithoutDuplicates) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    FailureProbe failure(model, "FailureBidirectionalAdd");
    ResourceProbe resource(model, "FailureBidirectionalAddResource");

    failure.addResource(&resource);
    failure.addResource(&resource); // duplicate attempt

    EXPECT_EQ(failure.falingResources()->size(), 1u);
    EXPECT_EQ(failure.falingResources()->getAtRank(0), &resource);
    EXPECT_TRUE(ResourceTestProbe::HasFailure(resource, &failure));
    EXPECT_EQ(ResourceTestProbe::FailureCount(resource), 1u);
}

TEST(SimulatorRuntimeTest, FailureRemoveResourceMaintainsBidirectionalAssociation) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    FailureProbe failure(model, "FailureBidirectionalRemove");
    ResourceProbe resource(model, "FailureBidirectionalRemoveResource");
    failure.addResource(&resource);
    ASSERT_EQ(failure.falingResources()->size(), 1u);
    ASSERT_TRUE(ResourceTestProbe::HasFailure(resource, &failure));

    failure.removeResource(&resource);

    EXPECT_EQ(failure.falingResources()->size(), 0u);
    EXPECT_EQ(ResourceTestProbe::FailureCount(resource), 0u);
    EXPECT_FALSE(ResourceTestProbe::HasFailure(resource, &failure));
}

TEST(SimulatorRuntimeTest, FailureSaveAndLoadPreservesFalingResourcesBidirectionally) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ResourceProbe resourceA(model, "FailurePersistResourceA");
    ResourceProbe resourceB(model, "FailurePersistResourceB");
    FailureProbe source(model, "FailurePersistSource");
    source.addResource(&resourceA);
    source.addResource(&resourceB);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    FailureProbe loaded(model, "FailurePersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    ASSERT_EQ(loaded.falingResources()->size(), 2u);
    EXPECT_TRUE(std::find(loaded.falingResources()->list()->begin(), loaded.falingResources()->list()->end(), &resourceA) != loaded.falingResources()->list()->end());
    EXPECT_TRUE(std::find(loaded.falingResources()->list()->begin(), loaded.falingResources()->list()->end(), &resourceB) != loaded.falingResources()->list()->end());
    EXPECT_TRUE(ResourceTestProbe::HasFailure(resourceA, &loaded));
    EXPECT_TRUE(ResourceTestProbe::HasFailure(resourceB, &loaded));
}

TEST(SimulatorRuntimeTest, FailureInitBetweenReplicationsSchedulesByFalingResourcesList) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    FailureProbe failure(model, "FailureInitSchedule");
    ResourceProbe resourceA(model, "FailureInitResourceA");
    ResourceProbe resourceB(model, "FailureInitResourceB");
    failure.setFailureType(Failure::FailureType::TIME);
    failure.setUpTimeExpression("1");
    failure.setDownTimeExpression("1");
    failure.addResource(&resourceA);
    failure.addResource(&resourceB);

    const unsigned int eventsBefore = model->getFutureEvents()->size();
    failure.InitBetweenReplicationsProbe();
    const unsigned int eventsAfter = model->getFutureEvents()->size();

    EXPECT_EQ(eventsAfter - eventsBefore, 2u);
}

TEST(SimulatorRuntimeTest, SequenceDestructorDeletesOwnedSteps) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    g_countingSequenceStepProbeDestructorCount = 0;
    Station station(model, "SequenceLifecycleStation");
    auto* sequence = new SequenceProbe(model, "SequenceLifecycle");
    sequence->getSteps()->insert(new CountingSequenceStepProbe(&station));
    sequence->getSteps()->insert(new CountingSequenceStepProbe(&station));

    delete sequence;
    EXPECT_EQ(g_countingSequenceStepProbeDestructorCount, 2u);
}

TEST(SimulatorRuntimeTest, SequenceStepDestructorOwnsAndDeletesAssignments) {
    std::list<Assignment*>* assignments = new std::list<Assignment*>();
    assignments->push_back(new Assignment("Entity.a", "1", true));
    assignments->push_back(new Assignment("Entity.b", "2", true));
    SequenceStep* step = new SequenceStep(static_cast<Station*>(nullptr), assignments);

    delete step;
    SUCCEED();
}

TEST(SimulatorRuntimeTest, SequenceSaveAndLoadPreservesAssignmentsPerStepWithoutCollision) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Station stationA(model, "SequencePersistStationA");
    Station stationB(model, "SequencePersistStationB");
    SequenceProbe source(model, "SequencePersistAssignmentsSource");
    auto* stepA = new SequenceStep(&stationA);
    stepA->getAssignments()->push_back(new Assignment("Entity.stepA", "11", true));
    stepA->getAssignments()->push_back(new Assignment("Entity.stepA2", "12", true));
    auto* stepB = new SequenceStep(&stationB);
    stepB->getAssignments()->push_back(new Assignment("Entity.stepB", "21", true));
    source.getSteps()->insert(stepA);
    source.getSteps()->insert(stepB);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    SequenceProbe loaded(model, "SequencePersistAssignmentsLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    ASSERT_EQ(loaded.getSteps()->size(), 2u);

    auto loadedSteps = loaded.getSteps()->list();
    auto it = loadedSteps->begin();
    SequenceStep* loadedStepA = *it++;
    SequenceStep* loadedStepB = *it++;

    ASSERT_EQ(loadedStepA->getAssignments()->size(), 2u);
    ASSERT_EQ(loadedStepB->getAssignments()->size(), 1u);
    EXPECT_EQ(loadedStepA->getAssignments()->front()->getDestination(), "Entity.stepA");
    EXPECT_EQ(loadedStepA->getAssignments()->back()->getDestination(), "Entity.stepA2");
    EXPECT_EQ(loadedStepB->getAssignments()->front()->getDestination(), "Entity.stepB");
    EXPECT_EQ(loadedStepB->getAssignments()->front()->getExpression(), "21");
}

TEST(SimulatorRuntimeTest, SequenceSaveAndLoadPreservesStationAndLabelPerStep) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Station station(model, "SequencePersistStation");
    LabelDefinition label(model, "SequencePersistLabel");
    SequenceProbe source(model, "SequencePersistRoutingSource");
    source.getSteps()->insert(new SequenceStep(&station));
    source.getSteps()->insert(new SequenceStep(&label));

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    SequenceProbe loaded(model, "SequencePersistRoutingLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    ASSERT_EQ(loaded.getSteps()->size(), 2u);

    auto steps = loaded.getSteps()->list();
    auto it = steps->begin();
    SequenceStep* loadedStationStep = *it++;
    SequenceStep* loadedLabelStep = *it++;
    EXPECT_EQ(loadedStationStep->getStation(), &station);
    EXPECT_EQ(loadedStationStep->getLabel(), nullptr);
    EXPECT_EQ(loadedLabelStep->getStation(), nullptr);
    EXPECT_EQ(loadedLabelStep->getLabel(), &label);
}

TEST(SimulatorRuntimeTest, SequenceRecheckRemovesObsoleteAttachedData) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Station stationA(model, "SequenceRecheckStationA");
    Station stationB(model, "SequenceRecheckStationB");
    LabelDefinition labelA(model, "SequenceRecheckLabelA");
    SequenceProbe sequence(model, "SequenceRecheck");
    sequence.getSteps()->insert(new SequenceStep(&stationA));
    sequence.getSteps()->insert(new SequenceStep(&stationB));
    sequence.CreateInternalAndAttachedDataProbe();

    auto* attached = sequence.getAttachedData();
    EXPECT_EQ(attached->count("StepLabel[0]"), 0u);
    sequence.AttachDataProbe("StepStation[77]", &stationA);
    ASSERT_EQ(attached->count("StepStation[77]"), 1u);

    SequenceStep* obsoleteStep = sequence.getSteps()->list()->back();
    sequence.getSteps()->remove(obsoleteStep);
    delete obsoleteStep;
    SequenceStep* firstStationStep = sequence.getSteps()->front();
    sequence.getSteps()->remove(firstStationStep);
    delete firstStationStep;
    sequence.getSteps()->insert(new SequenceStep(&labelA));
    sequence.CreateInternalAndAttachedDataProbe();

    EXPECT_EQ(attached->count("StepStation[77]"), 0u);
    EXPECT_EQ(attached->count("StepStation[1]"), 0u);
    ASSERT_EQ(attached->count("StepLabel[0]"), 1u);
    EXPECT_EQ(attached->at("StepLabel[0]"), &labelA);
}

TEST(SimulatorRuntimeTest, SequenceCheckFailsForEmptyStep) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SequenceProbe sequence(model, "SequenceInvalid");
    sequence.getSteps()->insert(new SequenceStep(static_cast<Station*>(nullptr)));

    std::string errorMessage;
    EXPECT_FALSE(sequence.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("must reference a Station or a LabelDefinition"), std::string::npos);
}

TEST(SimulatorRuntimeTest, SequenceCheckPassesForValidSteps) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Station station(model, "SequenceValidStation");
    SequenceProbe sequence(model, "SequenceValid");
    auto* stationStep = new SequenceStep(&station);
    stationStep->getAssignments()->push_back(new Assignment("Entity.valid", "1", true));
    sequence.getSteps()->insert(stationStep);
    Station station2(model, "SequenceValidStation2");
    sequence.getSteps()->insert(new SequenceStep(&station2));

    std::string errorMessage;
    EXPECT_TRUE(sequence.CheckProbe(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST(SimulatorRuntimeTest, DistanceCheckFailsForMissingOrInvalidEntries) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DistanceProbe distance(model, "DistanceInvalid");
    std::string errorMessage;
    EXPECT_FALSE(distance.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("has no entries"), std::string::npos);

    distance.insertEntry(new DistanceEntry("", "B", -1.0, true));
    errorMessage.clear();
    EXPECT_FALSE(distance.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("beginning station"), std::string::npos);
    EXPECT_NE(errorMessage.find("negative distance"), std::string::npos);
}

TEST(SimulatorRuntimeTest, DistanceSupportsDirectAndBidirectionalLookup) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DistanceProbe distance(model, "DistanceLookup");
    distance.insertEntry(new DistanceEntry("A", "B", 5.5, true));
    distance.insertEntry(new DistanceEntry("B", "C", 2.0, false));

    EXPECT_DOUBLE_EQ(distance.getDistanceBetween("A", "B"), 5.5);
    EXPECT_DOUBLE_EQ(distance.getDistanceBetween("B", "A"), 5.5);
    EXPECT_DOUBLE_EQ(distance.getDistanceBetween("B", "C"), 2.0);
    EXPECT_DOUBLE_EQ(distance.getDistanceBetween("C", "B"), -1.0);
    EXPECT_DOUBLE_EQ(distance.getDistanceBetween("A", "C"), -1.0);
}

TEST(SimulatorRuntimeTest, DistanceSaveAndLoadPreservesEntries) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DistanceProbe source(model, "DistancePersistSource");
    source.insertEntry(new DistanceEntry("DockA", "DockB", 3.25, true));
    source.insertEntry(new DistanceEntry("DockB", "DockC", 4.75, false));

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    DistanceProbe loaded(model, "DistancePersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    ASSERT_EQ(loaded.getEntries()->size(), 2u);

    auto entries = loaded.getEntries()->list();
    auto it = entries->begin();
    DistanceEntry* first = *it++;
    DistanceEntry* second = *it++;
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    EXPECT_EQ(first->fromStationName, "DockA");
    EXPECT_EQ(first->toStationName, "DockB");
    EXPECT_DOUBLE_EQ(first->length, 3.25);
    EXPECT_TRUE(first->bidirectional);
    EXPECT_EQ(second->fromStationName, "DockB");
    EXPECT_EQ(second->toStationName, "DockC");
    EXPECT_DOUBLE_EQ(second->length, 4.75);
    EXPECT_FALSE(second->bidirectional);
}

TEST(SimulatorRuntimeTest, DistancePluginInformationExposesTransportationCategory) {
    std::unique_ptr<GenesysKernel::PluginInformation> info(Distance::GetPluginInformation());
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->getPluginTypename(), Util::TypeOf<Distance>());
    EXPECT_EQ(info->getCategory(), "Arena/Transportation");
}

TEST(SimulatorRuntimeTest, SegmentCheckFailsForMissingStationsAndNegativeLengths) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SegmentProbe segment(model, "SegmentInvalid");
    segment.insertStep(new SegmentStep("A", 1.0));
    std::string errorMessage;
    EXPECT_FALSE(segment.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("needs at least two stations"), std::string::npos);

    segment.insertStep(new SegmentStep("", -3.0));
    errorMessage.clear();
    EXPECT_FALSE(segment.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("must define a station"), std::string::npos);
    EXPECT_NE(errorMessage.find("negative length"), std::string::npos);
}

TEST(SimulatorRuntimeTest, SegmentReturnsAccumulatedDistanceOnlyInForwardOrder) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SegmentProbe segment(model, "SegmentLookup");
    segment.insertStep(new SegmentStep("A", 2.0));
    segment.insertStep(new SegmentStep("B", 3.5));
    segment.insertStep(new SegmentStep("C", 0.0));

    EXPECT_DOUBLE_EQ(segment.getDistanceBetween("A", "B"), 2.0);
    EXPECT_DOUBLE_EQ(segment.getDistanceBetween("A", "C"), 5.5);
    EXPECT_DOUBLE_EQ(segment.getDistanceBetween("B", "C"), 3.5);
    EXPECT_DOUBLE_EQ(segment.getDistanceBetween("C", "B"), -1.0);
    EXPECT_DOUBLE_EQ(segment.getDistanceBetween("A", "Missing"), -1.0);
}

TEST(SimulatorRuntimeTest, SegmentSaveAndLoadPreservesOrderedSteps) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SegmentProbe source(model, "SegmentPersistSource");
    source.insertStep(new SegmentStep("Paint", 1.5));
    source.insertStep(new SegmentStep("Dry", 2.0));
    source.insertStep(new SegmentStep("Pack", 0.0));

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    SegmentProbe loaded(model, "SegmentPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    ASSERT_EQ(loaded.getSteps()->size(), 3u);

    auto steps = loaded.getSteps()->list();
    auto it = steps->begin();
    SegmentStep* first = *it++;
    SegmentStep* second = *it++;
    SegmentStep* third = *it++;
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    ASSERT_NE(third, nullptr);
    EXPECT_EQ(first->stationName, "Paint");
    EXPECT_DOUBLE_EQ(first->lengthToNext, 1.5);
    EXPECT_EQ(second->stationName, "Dry");
    EXPECT_DOUBLE_EQ(second->lengthToNext, 2.0);
    EXPECT_EQ(third->stationName, "Pack");
    EXPECT_DOUBLE_EQ(third->lengthToNext, 0.0);
}

TEST(SimulatorRuntimeTest, SegmentPluginInformationExposesTransportationCategory) {
    std::unique_ptr<GenesysKernel::PluginInformation> info(Segment::GetPluginInformation());
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->getPluginTypename(), Util::TypeOf<Segment>());
    EXPECT_EQ(info->getCategory(), "Arena/Transportation");
}

TEST(SimulatorRuntimeTest, LabelCheckFailsWithoutEnteringComponent) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    LabelProbe label(model, "LabelCheckMissingDestination");
    std::string errorMessage;
    EXPECT_FALSE(label.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("has no valid owning Label receiver"), std::string::npos);
    EXPECT_EQ(label.getAttachedData()->count("EnteringLabelComponent"), 0u);
}

TEST(SimulatorRuntimeTest, LabelCheckPassesWithValidEnteringComponentAndAttachesIt) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Label receiver(model, "LabelCheckReceiver");
    CollectorSinkComponentProbe sink(model, "LabelCheckSink");
    receiver.connectTo(&sink);
    auto* definition = receiver.getLabelDefinition();
    ASSERT_NE(definition, nullptr);
    EXPECT_EQ(definition->getEnterIntoLabelComponent(), &receiver);
    EXPECT_EQ(receiver.getInternalData("LabelDefinition"), definition);

    std::string errorMessage;
    EXPECT_TRUE(ModelDataDefinition::Check(definition, errorMessage)) << errorMessage;
    EXPECT_TRUE(errorMessage.empty());
    EXPECT_TRUE(ModelComponent::Check(&receiver));
}

TEST(SimulatorRuntimeTest, LabelLoadWithMissingEnteringComponentRemainsTraceableAndCheckFails) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    fields.saveField("typename", Util::TypeOf<LabelDefinition>());
    fields.saveField("id", 1u);
    fields.saveField("name", "LabelLoadMissingDestination");
    fields.saveField("reportStatistics", true);
    fields.saveField("label", "Dock-A");
    fields.saveField("enteringComponentName", "ComponentThatDoesNotExist");

    LabelProbe loaded(model, "LabelLoadMissingDestination");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getEnterIntoLabelComponent(), nullptr);
    EXPECT_EQ(loaded.getLabel(), "Dock-A");

    std::string errorMessage;
    EXPECT_FALSE(loaded.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("has no valid owning Label receiver"), std::string::npos);
}

TEST(SimulatorRuntimeTest, LabelSendEntityWithoutDestinationDoesNotCrash) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    LabelProbe label(model, "LabelSafeSendWithoutDestination");
    EXPECT_NO_THROW(label.sendEntityToLabelComponent(nullptr, 0.0));
}

TEST(SimulatorRuntimeTest, LabelShowIncludesLabelAndEnteringComponent) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Label receiver(model, "LabelShowReceiver");
    auto* definition = receiver.getLabelDefinition();
    ASSERT_NE(definition, nullptr);
    definition->setLabel("Station-Transfer");
    const std::string shown = definition->show();
    EXPECT_NE(shown.find("Station-Transfer"), std::string::npos);
    EXPECT_NE(shown.find("enteringComponent=LabelShowReceiver"), std::string::npos);
}

TEST(SimulatorRuntimeTest, LabelSaveAndLoadRoundTripPreservesLabelAndEnteringComponentName) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    LabelProbe source(model, "LabelPersistSource");
    source.setLabel("QueueToSink");
    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    LabelProbe loaded(model, "LabelPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getLabel(), "QueueToSink");
    // The receiver reference is no longer persisted on LabelDefinition.
    // It is reconstructed exclusively from the owning Label component.
    EXPECT_EQ(loaded.getEnterIntoLabelComponent(), nullptr);
    std::string errorMessage;
    EXPECT_FALSE(loaded.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("has no valid owning Label receiver"), std::string::npos);
}

TEST(SimulatorRuntimeTest, SetDestructorDeletesOwnedContainerButNotMembers) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Resource memberA(model, "SetLifecycleMemberA");
    Resource memberB(model, "SetLifecycleMemberB");

    auto* set = new SetProbe(model, "SetLifecycle");
    set->addElementSet(&memberA);
    set->addElementSet(&memberB);
    ASSERT_EQ(set->getElementSet()->size(), 2u);

    delete set;
    EXPECT_EQ(memberA.getName(), "SetLifecycleMemberA");
    EXPECT_EQ(memberB.getName(), "SetLifecycleMemberB");
}

TEST(SimulatorRuntimeTest, SetLoadInstanceReplacesStateWithoutResidualMembers) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Resource memberA(model, "SetLoadMemberA");
    Resource memberB(model, "SetLoadMemberB");
    Resource memberC(model, "SetLoadMemberC");
    SetProbe set(model, "SetLoad");

    set.addElementSet(&memberA);
    set.addElementSet(&memberB);
    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord firstFields(persistence);
    set.SaveInstanceProbe(&firstFields, true);

    set.getElementSet()->clear();
    set.addElementSet(&memberC);
    GenesysKernel::PersistenceRecord secondFields(persistence);
    set.SaveInstanceProbe(&secondFields, true);

    ASSERT_TRUE(set.LoadInstanceProbe(&firstFields));
    ASSERT_EQ(set.getElementSet()->size(), 2u);
    ASSERT_TRUE(set.LoadInstanceProbe(&secondFields));
    ASSERT_EQ(set.getElementSet()->size(), 1u);
    EXPECT_EQ(set.getElementSet()->front(), &memberC);
}

TEST(SimulatorRuntimeTest, SetRejectsMixedMemberTypesOnInsert) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Resource resource(model, "SetMixedResource");
    Queue queue(model, "SetMixedQueue");
    SetProbe set(model, "SetMixed");
    set.addElementSet(&resource);
    set.addElementSet(&queue);

    std::string errorMessage;
    EXPECT_TRUE(set.CheckProbe(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
    ASSERT_EQ(set.getElementSet()->size(), 1u);
    EXPECT_EQ(set.getElementSet()->front(), &resource);
    EXPECT_EQ(set.getSetOfType(), Util::TypeOf<Resource>());
}

TEST(SimulatorRuntimeTest, SetAllowedElementTypesDriveCurrentType) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SetProbe set(model, "SetTyped");
    set.setAllowedElementTypes({Util::TypeOf<Resource>(), Util::TypeOf<Queue>()});

    EXPECT_TRUE(set.canChangeSetOfType());
    EXPECT_TRUE(set.setSetOfType(Util::TypeOf<Queue>()));
    EXPECT_EQ(set.getSetOfType(), Util::TypeOf<Queue>());

    Resource resource(model, "SetTypedResource");
    Queue queue(model, "SetTypedQueue");
    set.addElementSet(&resource);
    EXPECT_EQ(set.getElementSet()->size(), 0u);

    set.addElementSet(&queue);
    ASSERT_EQ(set.getElementSet()->size(), 1u);
    EXPECT_EQ(set.getElementSet()->front(), &queue);
    EXPECT_FALSE(set.canChangeSetOfType());
    EXPECT_FALSE(set.setSetOfType(Util::TypeOf<Resource>()));
}

TEST(SimulatorRuntimeTest, SetSimulationControlExposesTypedListContract) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SetProbe set(model, "SetControlTyped");
    set.setAllowedElementTypes({Util::TypeOf<Resource>(), Util::TypeOf<Queue>()});

    GenesysKernel::SimulationControl* elementSetControl = nullptr;
    for (GenesysKernel::SimulationControl* control : *set.getSimulationControls()->list()) {
        if (control != nullptr && control->getName() == "ElementSet") {
            elementSetControl = control;
            break;
        }
    }
    ASSERT_NE(elementSetControl, nullptr);

    List<std::string>* creatableTypes = elementSetControl->getCreatableListElementTypes();
    ASSERT_NE(creatableTypes, nullptr);
    EXPECT_EQ(creatableTypes->size(), 2u);
    EXPECT_TRUE(creatableTypes->find(Util::TypeOf<Resource>()) != creatableTypes->list()->end());
    EXPECT_TRUE(creatableTypes->find(Util::TypeOf<Queue>()) != creatableTypes->list()->end());
    delete creatableTypes;

    EXPECT_TRUE(elementSetControl->getCurrentListElementType().empty());
    EXPECT_TRUE(elementSetControl->setCurrentListElementType(Util::TypeOf<Resource>()));
    EXPECT_EQ(elementSetControl->getCurrentListElementType(), Util::TypeOf<Resource>());
}

TEST(SimulatorRuntimeTest, SeizableItemConfiguresReferencedSetForResources) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SetProbe set(model, "SeizableResourceSet");
    SeizableItem item(&set);

    EXPECT_EQ(item.getSet(), &set);
    EXPECT_EQ(set.getSetOfType(), Util::TypeOf<Resource>());
    const std::vector<std::string> allowedTypes = set.getAllowedElementTypes();
    EXPECT_EQ(allowedTypes.size(), 1u);
    EXPECT_EQ(allowedTypes.front(), Util::TypeOf<Resource>());
}

TEST(SimulatorRuntimeTest, QueueableItemConfiguresReferencedSetForQueues) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SetProbe set(model, "QueueableQueueSet");
    QueueableItem item(&set, QueueableItem::QueueableType::SET);

    EXPECT_EQ(item.getSet(), &set);
    EXPECT_EQ(set.getSetOfType(), Util::TypeOf<Queue>());
    const std::vector<std::string> allowedTypes = set.getAllowedElementTypes();
    EXPECT_EQ(allowedTypes.size(), 1u);
    EXPECT_EQ(allowedTypes.front(), Util::TypeOf<Queue>());
}

TEST(SimulatorRuntimeTest, SetCheckPassesForHomogeneousMembersAndPreservesOrder) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Resource memberA(model, "SetHomogeneousA");
    Resource memberB(model, "SetHomogeneousB");
    SetProbe set(model, "SetHomogeneous");
    set.addElementSet(&memberA);
    set.addElementSet(&memberB);

    std::string errorMessage;
    EXPECT_TRUE(set.CheckProbe(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
    ASSERT_EQ(set.getElementSet()->size(), 2u);
    auto members = set.getElementSet()->list();
    EXPECT_EQ(members->front(), &memberA);
    EXPECT_EQ(members->back(), &memberB);
}

TEST(SimulatorRuntimeTest, SetCheckCreatesDistinctIndexedAttachedMembers) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Resource memberA(model, "SetAttachedIndexA");
    Resource memberB(model, "SetAttachedIndexB");
    SetProbe set(model, "SetAttachedIndex");
    set.addElementSet(&memberA);
    set.addElementSet(&memberB);

    std::string errorMessage;
    ASSERT_TRUE(set.CheckProbe(errorMessage));
    auto* attached = set.getAttachedData();
    const std::string member0Key = "Member" + Util::StrIndex(0);
    const std::string member1Key = "Member" + Util::StrIndex(1);
    ASSERT_EQ(attached->count(member0Key), 1u);
    ASSERT_EQ(attached->count(member1Key), 1u);
    EXPECT_EQ(attached->at(member0Key), &memberA);
    EXPECT_EQ(attached->at(member1Key), &memberB);
}

TEST(SimulatorRuntimeTest, SetRecheckRemovesObsoleteAttachedMembers) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Resource memberA(model, "SetRecheckA");
    Resource memberB(model, "SetRecheckB");
    SetProbe set(model, "SetRecheck");
    set.addElementSet(&memberA);
    set.addElementSet(&memberB);
    set.CreateInternalAndAttachedDataProbe();

    auto* attached = set.getAttachedData();
    ASSERT_EQ(attached->count("SetRecheck.SetRecheckA"), 1u);
    ASSERT_EQ(attached->count("SetRecheck.SetRecheckB"), 1u);

    set.getElementSet()->clear();
    set.addElementSet(&memberB);
    set.CreateInternalAndAttachedDataProbe();

    EXPECT_EQ(attached->count("SetRecheck.SetRecheckA"), 0u);
    ASSERT_EQ(attached->count("SetRecheck.SetRecheckB"), 1u);
    EXPECT_EQ(attached->at("SetRecheck.SetRecheckB"), &memberB);
}

TEST(SimulatorRuntimeTest, StorageDefaultsAreInitializedAsExpected) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Storage storage(model, "StorageDefaults");
    EXPECT_EQ(storage.getCapacity(), 10u);
    EXPECT_DOUBLE_EQ(storage.getTotalArea(), 1.0);
    EXPECT_DOUBLE_EQ(storage.getUnitsPerArea(), 1.0);
}

TEST(SimulatorRuntimeTest, StorageSettersAndGettersRemainCoherent) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Storage storage(model, "StorageSetters");
    storage.setCapacity(25u);
    storage.setTotalArea(42.5);
    storage.setUnitsPerArea(3.75);

    EXPECT_EQ(storage.getCapacity(), 25u);
    EXPECT_DOUBLE_EQ(storage.getTotalArea(), 42.5);
    EXPECT_DOUBLE_EQ(storage.getUnitsPerArea(), 3.75);
}

TEST(SimulatorRuntimeTest, StorageCheckFailsForInvalidValues) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StorageProbe storage(model, "StorageInvalid");

    storage.setCapacity(0u);
    storage.setTotalArea(1.0);
    storage.setUnitsPerArea(1.0);
    std::string invalidCapacityError;
    EXPECT_FALSE(storage.CheckProbe(invalidCapacityError));
    EXPECT_NE(invalidCapacityError.find("Capacity must be greater than zero"), std::string::npos);

    storage.setCapacity(1u);
    storage.setTotalArea(0.0);
    storage.setUnitsPerArea(1.0);
    std::string invalidTotalAreaError;
    EXPECT_FALSE(storage.CheckProbe(invalidTotalAreaError));
    EXPECT_NE(invalidTotalAreaError.find("TotalArea must be greater than zero"), std::string::npos);

    storage.setCapacity(1u);
    storage.setTotalArea(1.0);
    storage.setUnitsPerArea(-1.0);
    std::string invalidUnitsPerAreaError;
    EXPECT_FALSE(storage.CheckProbe(invalidUnitsPerAreaError));
    EXPECT_NE(invalidUnitsPerAreaError.find("UnitsPerArea must be greater than zero"), std::string::npos);
}

TEST(SimulatorRuntimeTest, StorageCheckPassesForValidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StorageProbe storage(model, "StorageValid");
    storage.setCapacity(7u);
    storage.setTotalArea(2.5);
    storage.setUnitsPerArea(4.0);

    std::string errorMessage;
    EXPECT_TRUE(storage.CheckProbe(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST(SimulatorRuntimeTest, StorageShowIncludesMainConfiguredParameters) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Storage storage(model, "StorageShow");
    storage.setCapacity(15u);
    storage.setTotalArea(6.5);
    storage.setUnitsPerArea(2.25);

    const std::string info = storage.show();
    EXPECT_NE(info.find("capacity=15"), std::string::npos);
    EXPECT_NE(info.find("totalArea=6.5"), std::string::npos);
    EXPECT_NE(info.find("unitsPerArea=2.25"), std::string::npos);
}

TEST(SimulatorRuntimeTest, StorageSaveAndLoadRoundTripPreservesParameters) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StorageProbe source(model, "StorageSaveSource");
    source.setCapacity(18u);
    source.setTotalArea(11.5);
    source.setUnitsPerArea(5.25);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    StorageProbe loaded(model, "StorageSaveLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getCapacity(), 18u);
    EXPECT_DOUBLE_EQ(loaded.getTotalArea(), 11.5);
    EXPECT_DOUBLE_EQ(loaded.getUnitsPerArea(), 5.25);
}

TEST(SimulatorRuntimeTest, StorageRegistersMainControlsAsOwnedProperties) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Storage storage(model, "StorageProperties");
    auto* controls = storage.getSimulationControls();
    ASSERT_NE(controls, nullptr);
    EXPECT_GE(controls->size(), 3u);

    bool hasCapacity = false;
    bool hasTotalArea = false;
    bool hasUnitsPerArea = false;
    for (GenesysKernel::SimulationControl* control : *controls->list()) {
        ASSERT_NE(control, nullptr);
        hasCapacity = hasCapacity || control->getName() == "Capacity";
        hasTotalArea = hasTotalArea || control->getName() == "TotalArea";
        hasUnitsPerArea = hasUnitsPerArea || control->getName() == "UnitsPerArea";
    }

    EXPECT_TRUE(hasCapacity);
    EXPECT_TRUE(hasTotalArea);
    EXPECT_TRUE(hasUnitsPerArea);
}

TEST(SimulatorRuntimeTest, StorageStoreAndUnstoreUpdateCurrentOccupationAndResetBetweenReplications) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StorageProbe storage(model, "StorageRuntimeOccupation");
    storage.setCapacity(3u);

    EXPECT_TRUE(storage.store(2u));
    EXPECT_EQ(storage.getCurrentOccupation(), 2u);
    EXPECT_FALSE(storage.store(2u));
    EXPECT_EQ(storage.getCurrentOccupation(), 2u);

    EXPECT_TRUE(storage.unstore(1u));
    EXPECT_EQ(storage.getCurrentOccupation(), 1u);
    EXPECT_FALSE(storage.unstore(2u));
    EXPECT_EQ(storage.getCurrentOccupation(), 1u);

    storage.InitBetweenReplicationsProbe();
    EXPECT_EQ(storage.getCurrentOccupation(), 0u);
}

TEST(SimulatorRuntimeTest, StoreDispatchIncrementsStorageAndForwardsEntity) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StorageProbe storage(model, "StoreDispatchStorage");
    storage.setCapacity(5u);
    StoreProbe store(model, "StoreDispatch");
    CollectorSinkComponentProbe sink(model, "StoreDispatchSink");
    store.setStorage(&storage);
    store.setQuantityExpression("2");
    store.connectTo(&sink);

    std::string errorMessage;
    ASSERT_TRUE(store.CheckProbe(errorMessage)) << errorMessage;

    Entity* entity = model->createEntity("StoreDispatchEntity", true);
    store.DispatchEventProbe(entity);
    DrainFutureEvents(model);

    EXPECT_EQ(storage.getCurrentOccupation(), 2u);
    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(sink.ReceivedEntities()[0], entity);
}

TEST(SimulatorRuntimeTest, StoreSaveAndLoadPreserveStorageAndQuantityExpression) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Storage storage(model, "StorePersistStorage");
    StoreProbe source(model, "StorePersistSource");
    source.setStorage(&storage);
    source.setQuantityExpression("3");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    StoreProbe loaded(model, "StorePersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getStorage(), &storage);
    EXPECT_EQ(loaded.getQuantityExpression(), "3");
}

TEST(SimulatorRuntimeTest, UnstoreDispatchDecrementsStorageAndForwardsEntity) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StorageProbe storage(model, "UnstoreDispatchStorage");
    storage.setCapacity(5u);
    ASSERT_TRUE(storage.store(4u));
    UnstoreProbe unstore(model, "UnstoreDispatch");
    CollectorSinkComponentProbe sink(model, "UnstoreDispatchSink");
    unstore.setStorage(&storage);
    unstore.setQuantityExpression("3");
    unstore.connectTo(&sink);

    std::string errorMessage;
    ASSERT_TRUE(unstore.CheckProbe(errorMessage)) << errorMessage;

    Entity* entity = model->createEntity("UnstoreDispatchEntity", true);
    unstore.DispatchEventProbe(entity);
    DrainFutureEvents(model);

    EXPECT_EQ(storage.getCurrentOccupation(), 1u);
    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(sink.ReceivedEntities()[0], entity);
}

TEST(SimulatorRuntimeTest, UnstoreDispatchDoesNotForwardWhenStorageLacksRequestedQuantity) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StorageProbe storage(model, "UnstoreInsufficientStorage");
    storage.setCapacity(5u);
    ASSERT_TRUE(storage.store(1u));
    UnstoreProbe unstore(model, "UnstoreInsufficient");
    CollectorSinkComponentProbe sink(model, "UnstoreInsufficientSink");
    unstore.setStorage(&storage);
    unstore.setQuantityExpression("2");
    unstore.connectTo(&sink);

    Entity* entity = model->createEntity("UnstoreInsufficientEntity", true);
    unstore.DispatchEventProbe(entity);
    DrainFutureEvents(model);

    EXPECT_EQ(storage.getCurrentOccupation(), 1u);
    EXPECT_TRUE(sink.ReceivedEntities().empty());
}

TEST(SimulatorRuntimeTest, DropOffCheckRequiresGroupAttributeAndTwoOutputs) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DropOffProbe dropoff(model, "DropOffCheck");
    std::string errorMessage;
    EXPECT_FALSE(dropoff.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("two output connections"), std::string::npos);

    Attribute entityGroup(model, "Entity.Group");
    CollectorSinkComponentProbe sink(model, "DropOffCheckSink");
    CollectorSinkComponentProbe removed(model, "DropOffRemovedSink");
    dropoff.connectTo(&sink);
    dropoff.getConnectionManager()->insertAtPort(1, new Connection{&removed, {0, ""}});

    errorMessage.clear();
    EXPECT_TRUE(dropoff.CheckProbe(errorMessage)) << errorMessage;
}

TEST(SimulatorRuntimeTest, DropOffDispatchReleasesConfiguredMembersAndKeepsRepresentativeGrouped) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Attribute entityGroupAttribute(model, "Entity.Group");
    EntityGroup entityGroup(model, "DropOffGroup");
    DropOffProbe dropoff(model, "DropOffDispatch");
    CollectorSinkComponentProbe representativeSink(model, "DropOffRepresentativeSink");
    CollectorSinkComponentProbe removedSink(model, "DropOffRemovedDispatchSink");
    dropoff.connectTo(&representativeSink);
    dropoff.getConnectionManager()->insertAtPort(1, new Connection{&removedSink, {0, ""}});
    dropoff.setQuantityExpression("2");
    dropoff.setStartingRankExpression("2");

    EntityType groupedType(model, "DropOffGroupedType");
    Entity* representative = model->createEntity("DropOffRepresentative", true);
    Entity* memberA = model->createEntity("DropOffMemberA", true);
    Entity* memberB = model->createEntity("DropOffMemberB", true);
    Entity* memberC = model->createEntity("DropOffMemberC", true);
    representative->setEntityType(&groupedType);
    memberA->setEntityType(&groupedType);
    memberB->setEntityType(&groupedType);
    memberC->setEntityType(&groupedType);

    entityGroup.insertElement(representative->getId(), memberA);
    entityGroup.insertElement(representative->getId(), memberB);
    entityGroup.insertElement(representative->getId(), memberC);
    representative->setAttributeValue(entityGroupAttribute.getId(), entityGroup.getId());
    memberA->setAttributeValue(entityGroupAttribute.getId(), entityGroup.getId());
    memberB->setAttributeValue(entityGroupAttribute.getId(), entityGroup.getId());
    memberC->setAttributeValue(entityGroupAttribute.getId(), entityGroup.getId());

    std::string errorMessage;
    ASSERT_TRUE(dropoff.CheckProbe(errorMessage)) << errorMessage;

    dropoff.DispatchEventProbe(representative);
    DrainFutureEvents(model);

    ASSERT_EQ(representativeSink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(representativeSink.ReceivedEntities()[0], representative);
    ASSERT_EQ(removedSink.ReceivedEntities().size(), 2u);
    EXPECT_EQ(removedSink.ReceivedEntities()[0], memberB);
    EXPECT_EQ(removedSink.ReceivedEntities()[1], memberC);
    EXPECT_EQ(memberB->getAttributeValue(entityGroupAttribute.getId()), 0.0);
    EXPECT_EQ(memberC->getAttributeValue(entityGroupAttribute.getId()), 0.0);
    EXPECT_EQ(memberA->getAttributeValue(entityGroupAttribute.getId()), static_cast<double>(entityGroup.getId()));
    ASSERT_NE(entityGroup.getGroup(representative->getId()), nullptr);
    ASSERT_EQ(entityGroup.getGroup(representative->getId())->size(), 1u);
    EXPECT_EQ(entityGroup.getGroup(representative->getId())->getAtRank(0), memberA);
}

TEST(SimulatorRuntimeTest, DropOffSaveAndLoadPreserveExpressions) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DropOffProbe source(model, "DropOffPersistSource");
    source.setQuantityExpression("4");
    source.setStartingRankExpression("3");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    DropOffProbe loaded(model, "DropOffPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getQuantityExpression(), "4");
    EXPECT_EQ(loaded.getStartingRankExpression(), "3");
}

TEST(SimulatorRuntimeTest, ConveyorCheckRoundTripAndResetPreserveMinimumRuntimeContract) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Segment segment(model, "ConveyorSegment");
    segment.insertStep(new SegmentStep("S1", 2.5));
    segment.insertStep(new SegmentStep("S2", 1.0));
    segment.insertStep(new SegmentStep("S3", 0.0));

    ConveyorProbe conveyor(model, "ConveyorData");
    conveyor.setSegment(&segment);
    conveyor.setVelocity(3.0);
    conveyor.setCapacity(2u);
    conveyor.setInitiallyActive(false);

    std::string errorMessage;
    ASSERT_TRUE(conveyor.CheckProbe(errorMessage)) << errorMessage;
    EXPECT_DOUBLE_EQ(conveyor.getDistanceBetween("S1", "S3"), 3.5);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    conveyor.SaveInstanceProbe(&fields, true);

    ConveyorProbe loaded(model, "LoadedConveyor");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getSegment(), &segment);
    EXPECT_DOUBLE_EQ(loaded.getVelocity(), 3.0);
    EXPECT_EQ(loaded.getCapacity(), 2u);
    EXPECT_FALSE(loaded.isInitiallyActive());
    EXPECT_FALSE(loaded.isActive());

    conveyor.setActive(true);
    ASSERT_TRUE(conveyor.access(2u));
    conveyor.InitBetweenReplicationsProbe();
    EXPECT_FALSE(conveyor.isActive());
    EXPECT_EQ(conveyor.getCurrentAllocation(), 0u);
}

TEST(SimulatorRuntimeTest, StartAccessExitAndStopDriveMinimumConveyorFlow) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Segment segment(model, "ConveyorRuntimeSegment");
    segment.insertStep(new SegmentStep("AccessStation", 1.0));
    segment.insertStep(new SegmentStep("ExitStation", 0.0));

    ConveyorProbe conveyor(model, "ConveyorRuntime");
    conveyor.setSegment(&segment);
    conveyor.setVelocity(1.0);
    conveyor.setCapacity(2u);
    conveyor.setInitiallyActive(false);

    StartProbe start(model, "ConveyorStart");
    AccessProbe access(model, "ConveyorAccess");
    ExitProbe exit(model, "ConveyorExit");
    StopProbe stop(model, "ConveyorStop");
    CollectorSinkComponentProbe sink(model, "ConveyorSink");
    start.setConveyor(&conveyor);
    start.setVelocityExpression("4.5");
    access.setConveyor(&conveyor);
    access.setQuantityExpression("2");
    exit.setConveyor(&conveyor);
    exit.setQuantityExpression("2");
    stop.setConveyor(&conveyor);
    start.connectTo(&access);
    access.connectTo(&exit);
    exit.connectTo(&stop);
    stop.connectTo(&sink);

    std::string errorMessage;
    ASSERT_TRUE(start.CheckProbe(errorMessage)) << errorMessage;
    errorMessage.clear();
    ASSERT_TRUE(access.CheckProbe(errorMessage)) << errorMessage;
    errorMessage.clear();
    ASSERT_TRUE(exit.CheckProbe(errorMessage)) << errorMessage;
    errorMessage.clear();
    ASSERT_TRUE(stop.CheckProbe(errorMessage)) << errorMessage;

    Entity* entity = model->createEntity("ConveyorEntity", true);
    start.DispatchEventProbe(entity);
    DrainFutureEvents(model);

    EXPECT_DOUBLE_EQ(conveyor.getVelocity(), 4.5);
    EXPECT_FALSE(conveyor.isActive());
    EXPECT_EQ(conveyor.getCurrentAllocation(), 0u);
    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(sink.ReceivedEntities()[0], entity);
}

TEST(SimulatorRuntimeTest, TransporterCheckRoundTripAndResetPreserveDistanceDrivenTravel) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Station source(model, "TransporterSource");
    Station destination(model, "TransporterDestination");
    Distance distance(model, "TransporterDistance");
    distance.insertEntry(new DistanceEntry("TransporterSource", "TransporterDestination", 9.0, true));

    TransporterProbe transporter(model, "TransporterData");
    transporter.setDistance(&distance);
    transporter.setInitialStation(&source);
    transporter.setSpeed(3.0);
    transporter.setInitiallyActive(true);

    std::string errorMessage;
    ASSERT_TRUE(transporter.CheckProbe(errorMessage)) << errorMessage;
    EXPECT_DOUBLE_EQ(transporter.getTravelTime(&source, &destination), 3.0);
    ASSERT_TRUE(transporter.reserve());
    transporter.releaseAt(&destination);
    EXPECT_EQ(transporter.getCurrentStation(), &destination);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    transporter.SaveInstanceProbe(&fields, true);

    TransporterProbe loaded(model, "LoadedTransporter");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getDistance(), &distance);
    EXPECT_EQ(loaded.getInitialStation(), &source);
    EXPECT_DOUBLE_EQ(loaded.getSpeed(), 3.0);

    transporter.InitBetweenReplicationsProbe();
    EXPECT_EQ(transporter.getCurrentStation(), &source);
    EXPECT_FALSE(transporter.isBusy());
    EXPECT_TRUE(transporter.isActive());
}

TEST(SimulatorRuntimeTest, MoveDispatchSchedulesArrivalAndReleasesTransporterAtDestination) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Station sourceStation(model, "MoveSourceStation");
    Station destinationStation(model, "MoveDestinationStation");
    Enter destinationEnter(model, "MoveDestinationEnter");
    CollectorSinkComponentProbe sink(model, "MoveSink");
    destinationEnter.setStation(&destinationStation);
    destinationEnter.setReportStatistics(false);
    destinationEnter.connectTo(&sink);

    Distance distance(model, "MoveDistance");
    distance.insertEntry(new DistanceEntry("MoveSourceStation", "MoveDestinationStation", 6.0, true));

    TransporterProbe transporter(model, "MoveTransporter");
    transporter.setDistance(&distance);
    transporter.setInitialStation(&sourceStation);
    transporter.setSpeed(2.0);

    MoveProbe move(model, "MoveDispatch");
    move.setReportStatistics(false);
    move.setTransporter(&transporter);
    move.setStation(&destinationStation);

    EntityType entityType(model, "MoveEntityType");
    entityType.setReportStatistics(false);
    Entity* entity = model->createEntity("MoveEntity", true);
    entity->setEntityType(&entityType);
    sourceStation.enter(entity);

    std::string errorMessage;
    ASSERT_TRUE(move.CheckProbe(errorMessage)) << errorMessage;

    move.DispatchEventProbe(entity);
    EXPECT_TRUE(transporter.isBusy());
    DrainFutureEvents(model);

    EXPECT_FALSE(transporter.isBusy());
    EXPECT_EQ(transporter.getCurrentStation(), &destinationStation);
    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(sink.ReceivedEntities()[0], entity);
    EXPECT_EQ(entity->getAttributeValue("Entity.Station"), static_cast<double>(destinationStation.getId()));
}

TEST(SimulatorRuntimeTest, MoveSaveAndLoadPreserveTransporterAndStationExpression) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Station destination(model, "MovePersistStation");
    Distance distance(model, "MovePersistDistance");
    Station initialStation(model, "MovePersistInitial");
    Transporter transporter(model, "MovePersistTransporter");
    transporter.setDistance(&distance);
    transporter.setInitialStation(&initialStation);

    MoveProbe source(model, "MovePersistSource");
    source.setTransporter(&transporter);
    source.setStation(&destination);
    source.setStationExpression(std::to_string(destination.getId()));

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    MoveProbe loaded(model, "MovePersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getTransporter(), &transporter);
    EXPECT_EQ(loaded.getStation(), &destination);
    EXPECT_EQ(loaded.getStationExpression(), std::to_string(destination.getId()));
}

TEST(SimulatorRuntimeTest, TemplateDataDefinitionDefaultsAreInitializedAsExpected) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    TemplateDataDefinition element(model, "DummyDefaults");
    EXPECT_EQ(element.getSomeString(), "Test");
    EXPECT_EQ(element.getSomeUint(), 1u);
}

TEST(SimulatorRuntimeTest, TemplateDataDefinitionSettersAndGettersRemainCoherent) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    TemplateDataDefinition element(model, "DummySetters");
    element.setSomeString("TemplateValue");
    element.setSomeUint(42u);

    EXPECT_EQ(element.getSomeString(), "TemplateValue");
    EXPECT_EQ(element.getSomeUint(), 42u);
}

TEST(SimulatorRuntimeTest, TemplateDataDefinitionCheckFailsForInvalidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    TemplateDataDefinitionProbe element(model, "DummyInvalid");
    element.setSomeString("");
    element.setSomeUint(0u);

    std::string errorMessage;
    EXPECT_FALSE(element.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("SomeString must not be empty"), std::string::npos);
    EXPECT_NE(errorMessage.find("SomeUint must be greater than zero"), std::string::npos);
}

TEST(SimulatorRuntimeTest, TemplateDataDefinitionCheckPassesForValidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    TemplateDataDefinitionProbe element(model, "DummyValid");
    element.setSomeString("Ok");
    element.setSomeUint(3u);

    std::string errorMessage;
    EXPECT_TRUE(element.CheckProbe(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST(SimulatorRuntimeTest, TemplateDataDefinitionShowIncludesMainConfiguredFields) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    TemplateDataDefinition element(model, "DummyShow");
    element.setSomeString("Alpha");
    element.setSomeUint(8u);

    const std::string info = element.show();
    EXPECT_NE(info.find("someString=\"Alpha\""), std::string::npos);
    EXPECT_NE(info.find("someUint=8"), std::string::npos);
}

TEST(SimulatorRuntimeTest, TemplateDataDefinitionSaveAndLoadRoundTripPreservesParameters) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    TemplateDataDefinitionProbe source(model, "DummySource");
    source.setSomeString("Persisted");
    source.setSomeUint(77u);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    TemplateDataDefinitionProbe loaded(model, "DummyLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getSomeString(), "Persisted");
    EXPECT_EQ(loaded.getSomeUint(), 77u);
}

TEST(SimulatorRuntimeTest, TemplateDataDefinitionRegistersMainControlsAsOwnedProperties) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    TemplateDataDefinition element(model, "DummyProperties");
    auto* controls = element.getSimulationControls();
    ASSERT_NE(controls, nullptr);
    EXPECT_GE(controls->size(), 2u);

    bool hasSomeString = false;
    bool hasSomeUint = false;
    for (GenesysKernel::SimulationControl* control : *controls->list()) {
        ASSERT_NE(control, nullptr);
        hasSomeString = hasSomeString || control->getName() == "SomeString";
        hasSomeUint = hasSomeUint || control->getName() == "SomeUint";
    }

    EXPECT_TRUE(hasSomeString);
    EXPECT_TRUE(hasSomeUint);
}

TEST(SimulatorRuntimeTest, StationCreateInternalInitiallyCreatesCollectorsWhenStatisticsEnabled) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StationTestProbe station(model, "StationCreateStats");
    station.setReportStatistics(true);
    station.CreateInternalAndAttachedDataProbe();

    EXPECT_NE(station.NumberInStationCollectorProbe(), nullptr);
    EXPECT_NE(station.TimeInStationCollectorProbe(), nullptr);
}

TEST(SimulatorRuntimeTest, StationRecheckWithStatisticsEnabledIsIdempotentAndKeepsCollectors) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StationTestProbe station(model, "StationIdempotentStats");
    station.setReportStatistics(true);
    station.CreateInternalAndAttachedDataProbe();
    StatisticsCollector* numberCollector = station.NumberInStationCollectorProbe();
    StatisticsCollector* timeCollector = station.TimeInStationCollectorProbe();
    ASSERT_NE(numberCollector, nullptr);
    ASSERT_NE(timeCollector, nullptr);

    station.CreateInternalAndAttachedDataProbe();
    EXPECT_EQ(station.NumberInStationCollectorProbe(), numberCollector);
    EXPECT_EQ(station.TimeInStationCollectorProbe(), timeCollector);
}

TEST(SimulatorRuntimeTest, StationDisablingStatisticsOnRecheckClearsCollectorsPointers) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StationTestProbe station(model, "StationDisableStats");
    station.setReportStatistics(true);
    station.CreateInternalAndAttachedDataProbe();
    ASSERT_NE(station.NumberInStationCollectorProbe(), nullptr);
    ASSERT_NE(station.TimeInStationCollectorProbe(), nullptr);

    station.setReportStatistics(false);
    station.CreateInternalAndAttachedDataProbe();
    EXPECT_EQ(station.NumberInStationCollectorProbe(), nullptr);
    EXPECT_EQ(station.TimeInStationCollectorProbe(), nullptr);
}

TEST(SimulatorRuntimeTest, StationReenableStatisticsOnRecheckRecreatesCollectors) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StationTestProbe station(model, "StationReenableStats");
    station.setReportStatistics(true);
    station.CreateInternalAndAttachedDataProbe();
    ASSERT_NE(station.NumberInStationCollectorProbe(), nullptr);
    ASSERT_NE(station.TimeInStationCollectorProbe(), nullptr);

    station.setReportStatistics(false);
    station.CreateInternalAndAttachedDataProbe();
    ASSERT_EQ(station.NumberInStationCollectorProbe(), nullptr);
    ASSERT_EQ(station.TimeInStationCollectorProbe(), nullptr);

    station.setReportStatistics(true);
    station.CreateInternalAndAttachedDataProbe();
    EXPECT_NE(station.NumberInStationCollectorProbe(), nullptr);
    EXPECT_NE(station.TimeInStationCollectorProbe(), nullptr);
}

TEST(SimulatorRuntimeTest, StationInitBetweenReplicationsHookResetsLocalCount) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StationTestProbe station(model, "StationReplicationReset");
    station.setReportStatistics(false);
    station.CreateInternalAndAttachedDataProbe();
    Entity* entityA = model->createEntity("StationReplicationEntityA", true);
    Entity* entityB = model->createEntity("StationReplicationEntityB", true);
    station.enter(entityA);
    station.enter(entityB);
    ASSERT_EQ(station.NumberInStationProbe(), 2u);

    station.InitBetweenReplicationsProbe();
    EXPECT_EQ(station.NumberInStationProbe(), 0u);
}

TEST(SimulatorRuntimeTest, StationRenameRecheckKeepsOnlyCurrentArrivalAttributeAttached) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StationTestProbe station(model, "StationRenameOld");
    station.CreateInternalAndAttachedDataProbe();
    auto* attached = station.getAttachedData();
    ASSERT_EQ(attached->count("Entity.ArrivalAtStationRenameOld"), 1u);

    station.setName("StationRenameNew");
    station.CreateInternalAndAttachedDataProbe();
    EXPECT_EQ(attached->count("Entity.ArrivalAtStationRenameNew"), 1u);
    EXPECT_EQ(attached->count("Entity.ArrivalAtStationRenameOld"), 0u);
    EXPECT_EQ(attached->count("Entity.Station"), 1u);
}

TEST(SimulatorRuntimeTest, StationEnterLeaveFlowRemainsCoherentAfterRechecksAndResets) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    StationTestProbe station(model, "StationFlow");
    station.setReportStatistics(true);
    station.CreateInternalAndAttachedDataProbe();
    station.setReportStatistics(false);
    station.CreateInternalAndAttachedDataProbe();
    station.setReportStatistics(true);
    station.CreateInternalAndAttachedDataProbe();
    station.setReportStatistics(false);
    station.CreateInternalAndAttachedDataProbe();

    Entity* entity = model->createEntity("StationFlowEntity", true);
    station.enter(entity);
    EXPECT_EQ(station.NumberInStationProbe(), 1u);
    EXPECT_DOUBLE_EQ(entity->getAttributeValue("Entity.Station"), static_cast<double>(station.getId()));
    EXPECT_NO_THROW(entity->getAttributeValue("Entity.ArrivalAtStationFlow"));

    station.leave(entity);
    EXPECT_EQ(station.NumberInStationProbe(), 0u);
    EXPECT_DOUBLE_EQ(entity->getAttributeValue("Entity.Station"), 0.0);
}

TEST(SimulatorRuntimeTest, SignalDataDestructorHandlesOwnedHandlersLifecycle) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* signal = new SignalDataProbe(model, "SignalLifecycle");
    Wait waitA(model, "SignalLifecycleWaitA");
    Wait waitB(model, "SignalLifecycleWaitB");
    signal->addSignalDataEventHandler([](SignalData*) { return 0u; }, &waitA);
    signal->addSignalDataEventHandler([](SignalData*) { return 0u; }, &waitB);

    EXPECT_TRUE(signal->hasSignalDataEventHandler(&waitA));
    EXPECT_TRUE(signal->hasSignalDataEventHandler(&waitB));
    EXPECT_NO_THROW(delete signal);
}

TEST(SimulatorRuntimeTest, WaitAndSignalMaterializationDoesNotCreateReferences) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);
    WaitProbe wait(model, "WaitNoImplicitReferences");
    SignalProbe signal(model, "SignalNoImplicitReferences");

    ASSERT_EQ(wait.getQueue(), nullptr);
    ASSERT_EQ(wait.getSignalData(), nullptr);
    ASSERT_EQ(signal.getSignalData(), nullptr);
    wait.CreateInternalAndAttachedDataProbe();
    signal.CreateInternalAndAttachedDataProbe();
    EXPECT_EQ(wait.getQueue(), nullptr);
    EXPECT_EQ(wait.getSignalData(), nullptr);
    EXPECT_EQ(signal.getSignalData(), nullptr);
    EXPECT_EQ(wait.getInternalData()->count("Queue"), 0u);
}

TEST(SimulatorRuntimeTest, SignalDataInitBetweenReplicationsResetsRemainsToLimit) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SignalDataProbe signal(model, "SignalReset");
    Wait wait(model, "SignalResetWait");
    signal.addSignalDataEventHandler([](SignalData*) { return 0u; }, &wait);

    signal.generateSignal(0.0, 3);
    signal.decreaseRemainLimit();
    ASSERT_EQ(signal.remainsToLimit(), 2u);

    signal.InitBetweenReplicationsProbe();
    EXPECT_EQ(signal.remainsToLimit(), 0u);
}

TEST(SimulatorRuntimeTest, SignalDataAddHandlerDoesNotDuplicateSameComponent) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SignalDataProbe signal(model, "SignalNoDuplicate");
    Wait wait(model, "SignalNoDuplicateWait");
    signal.addSignalDataEventHandler([](SignalData*) { return 1u; }, &wait);
    signal.addSignalDataEventHandler([](SignalData*) { return 10u; }, &wait);

    EXPECT_EQ(signal.generateSignal(0.0, 10), 1u);
}

TEST(SimulatorRuntimeTest, SignalDataRemoveHandlerByComponentRemovesOwnedRegistration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SignalDataProbe signal(model, "SignalRemove");
    Wait wait(model, "SignalRemoveWait");
    signal.addSignalDataEventHandler([](SignalData*) { return 2u; }, &wait);
    ASSERT_TRUE(signal.hasSignalDataEventHandler(&wait));

    signal.removeSignalDataEventHandler(&wait);
    EXPECT_FALSE(signal.hasSignalDataEventHandler(&wait));
    EXPECT_EQ(signal.generateSignal(0.0, 10), 0u);
}

TEST(SimulatorRuntimeTest, WaitRecheckUpdatesSignalDataHandlersWhenSignalChangesOrTypeChanges) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SignalDataProbe signalA(model, "SignalRecheckA");
    SignalDataProbe signalB(model, "SignalRecheckB");
    WaitProbe wait(model, "WaitRecheck");
    wait.setWaitType(Wait::WaitType::WaitForSignal);
    wait.setSignalData(&signalA);
    wait.CreateInternalAndAttachedDataProbe();
    ASSERT_TRUE(signalA.hasSignalDataEventHandler(&wait));

    wait.setSignalData(&signalB);
    wait.CreateInternalAndAttachedDataProbe();
    EXPECT_FALSE(signalA.hasSignalDataEventHandler(&wait));
    EXPECT_TRUE(signalB.hasSignalDataEventHandler(&wait));

    wait.setWaitType(Wait::WaitType::InfiniteHold);
    wait.CreateInternalAndAttachedDataProbe();
    EXPECT_FALSE(signalB.hasSignalDataEventHandler(&wait));
}

TEST(SimulatorRuntimeTest, WaitAndSignalPersistenceRoundTripPreservesSharedSignalDataReference) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SignalDataProbe sharedSignalData(model, "SharedSignalData");
    Queue* sharedQueue = new Queue(model, "WaitPersistQueue");
    WaitProbe sourceWait(model, "WaitPersistSource");
    sourceWait.setQueue(sharedQueue);
    sourceWait.setWaitType(Wait::WaitType::WaitForSignal);
    sourceWait.setSignalData(&sharedSignalData);

    SignalProbe sourceSignal(model, "SignalPersistSource");
    sourceSignal.setSignalData(&sharedSignalData);
    sourceSignal.setLimitExpression("2");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord waitFields(persistence);
    GenesysKernel::PersistenceRecord signalFields(persistence);
    sourceWait.SaveInstanceProbe(&waitFields, true);
    sourceSignal.SaveInstanceProbe(&signalFields, true);

    WaitProbe loadedWait(model, "WaitPersistLoaded");
    SignalProbe loadedSignal(model, "SignalPersistLoaded");
    ASSERT_TRUE(loadedWait.LoadInstanceProbe(&waitFields));
    ASSERT_TRUE(loadedSignal.LoadInstanceProbe(&signalFields));

    EXPECT_EQ(loadedWait.getQueue(), sharedQueue);

    ASSERT_NE(loadedWait._signalData, nullptr);
    ASSERT_NE(loadedSignal.SignalDataPtrProbe(), nullptr);
    EXPECT_EQ(loadedWait._signalData, &sharedSignalData);
    EXPECT_EQ(loadedSignal.SignalDataPtrProbe(), &sharedSignalData);
    EXPECT_EQ(loadedWait._signalData, loadedSignal.SignalDataPtrProbe());
}

TEST(SimulatorRuntimeTest, WaitAndSignalGenRoundTripPreservesOneSharedSignalData) {
    const std::string filename = "/tmp/genesys_wait_signal_shared_data_" + std::to_string(::getpid()) + ".gen";
    ::unlink(filename.c_str());

    Simulator sourceSimulator;
    sourceSimulator.getPluginManager()->autoInsertPlugins();
    Model* sourceModel = sourceSimulator.getModelManager()->newModel();
    ASSERT_NE(sourceModel, nullptr);

    auto* sharedData = new SignalData(sourceModel, "SharedSignalData");
    auto* sharedQueue = new Queue(sourceModel, "SharedWaitQueue");
    auto* wait = new Wait(sourceModel, "WaitSharedSignalData");
    wait->setQueue(sharedQueue);
    wait->setWaitType(Wait::WaitType::WaitForSignal);
    wait->setSignalData(sharedData);
    auto* signal = new Signal(sourceModel, "SignalSharedSignalData");
    signal->setSignalData(sharedData);

    ASSERT_TRUE(sourceModel->save(filename));

    Simulator loadedSimulator;
    loadedSimulator.getPluginManager()->autoInsertPlugins();
    Model* loadedModel = loadedSimulator.getModelManager()->loadModel(filename);
    ASSERT_NE(loadedModel, nullptr);

    auto* loadedWait = dynamic_cast<Wait*>(loadedModel->getComponentManager()->find("WaitSharedSignalData"));
    auto* loadedSignal = dynamic_cast<Signal*>(loadedModel->getComponentManager()->find("SignalSharedSignalData"));
    auto* loadedData = dynamic_cast<SignalData*>(loadedModel->getDataManager()->getDataDefinition(
        Util::TypeOf<SignalData>(), "SharedSignalData"));
    auto* loadedQueue = dynamic_cast<Queue*>(loadedModel->getDataManager()->getDataDefinition(
        Util::TypeOf<Queue>(), "SharedWaitQueue"));
    ASSERT_NE(loadedWait, nullptr);
    ASSERT_NE(loadedSignal, nullptr);
    ASSERT_NE(loadedData, nullptr);
    ASSERT_NE(loadedQueue, nullptr);
    EXPECT_EQ(loadedWait->getQueue(), loadedQueue);
    EXPECT_EQ(loadedWait->getSignalData(), loadedData);
    EXPECT_EQ(loadedSignal->getSignalData(), loadedData);
    EXPECT_EQ(loadedWait->getSignalData(), loadedSignal->getSignalData());
    EXPECT_EQ(loadedModel->getDataManager()->getNumberOfDataDefinitions(Util::TypeOf<SignalData>()), 1u);
    EXPECT_EQ(loadedModel->getDataManager()->getNumberOfDataDefinitions(Util::TypeOf<Queue>()), 1u);

    ::unlink(filename.c_str());
}

TEST(SimulatorRuntimeTest, SignalCheckRequiresSignalDataAndValidLimitExpression) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SignalDataProbe signalData(model, "SignalCheckData");
    SignalProbe signal(model, "SignalCheckProbe");

    signal.setLimitExpression("1");
    std::string noSignalDataError;
    EXPECT_FALSE(signal.CheckProbe(noSignalDataError));
    EXPECT_NE(noSignalDataError.find("SignalData is null"), std::string::npos);

    signal.setSignalData(&signalData);
    std::string validError;
    EXPECT_TRUE(signal.CheckProbe(validError));
    EXPECT_TRUE(validError.empty());

    signal.setLimitExpression("invalid +");
    std::string invalidExpressionError;
    EXPECT_FALSE(signal.CheckProbe(invalidExpressionError));
    EXPECT_NE(invalidExpressionError.find("LimitExpression"), std::string::npos);
}

TEST(SimulatorRuntimeTest, WaitSignalHandlerRespectsLocalLimitWithoutOffByOne) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    WaitProbe wait(model, "WaitSignalLimit");
    EXPECT_EQ(wait.CountReleasesWithCurrentBoundaryProbe(4u, 10u, 3u), 3u);
    EXPECT_EQ(wait.CountReleasesWithCurrentBoundaryProbe(4u, 2u, 3u), 2u);
    EXPECT_EQ(wait.CountReleasesWithCurrentBoundaryProbe(2u, 10u, 3u), 2u);
}

TEST(SimulatorRuntimeTest, WaitScanForConditionRecheckDoesNotReRegisterHandlerFlag) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    WaitProbe wait(model, "WaitScanRecheck");
    Queue queue(model, "WaitScanQueue");
    wait.setWaitType(Wait::WaitType::ScanForCondition);
    wait.setCondition("1");
    wait.setQueue(&queue);

    std::string firstCheckError;
    EXPECT_TRUE(wait.CheckProbe(firstCheckError));
    EXPECT_TRUE(firstCheckError.empty());
    EXPECT_TRUE(wait.IsScanConditionHandlerRegisteredProbe());

    std::string secondCheckError;
    EXPECT_TRUE(wait.CheckProbe(secondCheckError));
    EXPECT_TRUE(secondCheckError.empty());
    EXPECT_TRUE(wait.IsScanConditionHandlerRegisteredProbe());
}

TEST(SimulatorRuntimeTest, WaitCheckValidatesWaitForSignalContractAndLimitExpression) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    WaitProbe wait(model, "WaitForSignalCheck");
    Queue queue(model, "WaitForSignalQueue");
    SignalDataProbe signalData(model, "WaitForSignalData");

    wait.setQueue(&queue);
    wait.setWaitType(Wait::WaitType::WaitForSignal);
    wait.setLimitExpression("1");

    std::string missingSignalError;
    EXPECT_FALSE(wait.CheckProbe(missingSignalError));
    EXPECT_NE(missingSignalError.find("SignalData is null"), std::string::npos);

    wait.setSignalData(&signalData);
    wait.setLimitExpression("invalid +");

    std::string invalidLimitError;
    EXPECT_FALSE(wait.CheckProbe(invalidLimitError));
    EXPECT_NE(invalidLimitError.find("LimitExpression"), std::string::npos);

    wait.setLimitExpression("1");
    std::string validLimitError;
    EXPECT_TRUE(wait.CheckProbe(validLimitError));
    EXPECT_TRUE(validLimitError.empty());
}

TEST(SimulatorRuntimeTest, WaitCheckValidatesScanConditionExpression) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    WaitProbe wait(model, "WaitScanConditionCheck");
    Queue queue(model, "WaitScanConditionQueue");
    wait.setQueue(&queue);
    wait.setWaitType(Wait::WaitType::ScanForCondition);
    wait.setCondition("invalid +");

    std::string errorMessage;
    EXPECT_FALSE(wait.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("Condition"), std::string::npos);
}

TEST(SimulatorRuntimeTest, WaitForSignalLimitZeroDoesNotReleaseQueuedEntities) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    WaitProbe wait(model, "WaitSignalLimitZero");
    Queue* queue = new Queue(model, "WaitSignalLimitZeroQueue");
    SignalDataProbe signalData(model, "WaitSignalLimitZeroData");

    wait.setQueue(queue);
    wait.setWaitType(Wait::WaitType::WaitForSignal);
    wait.setSignalData(&signalData);
    wait.setLimitExpression("0");

    signalData.generateSignal(0.0, 10u);
    EXPECT_EQ(wait.TriggerSignalHandlerProbe(&signalData), 0u);
    EXPECT_EQ(wait.getQueue()->size(), 0u);
}

TEST(SimulatorRuntimeTest, SignalReleasesEntityWaitingOnSharedSignalDataInSimulation) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "SharedSignalE2EEntity");
    auto* queue = new Queue(model, "SharedSignalE2EQueue");
    auto* signalData = new SignalData(model, "SharedSignalE2EData");
    auto* wait = new Wait(model, "SharedSignalE2EWait");
    auto* signal = new Signal(model, "SharedSignalE2ESignal");
    auto* waitEntitySource = new Create(model, "SharedSignalE2EWaitSource");
    auto* signalEntitySource = new Create(model, "SharedSignalE2ESignalSource");
    auto* waitDispose = new Dispose(model, "SharedSignalE2EWaitDispose");
    auto* signalDispose = new Dispose(model, "SharedSignalE2ESignalDispose");

    wait->setQueue(queue);
    wait->setSignalData(signalData);
    wait->setWaitType(Wait::WaitType::WaitForSignal);
    wait->setLimitExpression("1");
    signal->setSignalData(signalData);
    ASSERT_TRUE(signalData->hasSignalDataEventHandler(wait));
    waitEntitySource->setEntityType(entityType);
    waitEntitySource->setFirstCreation(0.0);
    waitEntitySource->setTimeBetweenCreationsExpression("100");
    waitEntitySource->setMaxCreations(1ul);
    signalEntitySource->setEntityType(entityType);
    signalEntitySource->setFirstCreation(1.0);
    signalEntitySource->setTimeBetweenCreationsExpression("100");
    signalEntitySource->setMaxCreations(1ul);

    waitEntitySource->connectTo(wait);
    wait->connectTo(waitDispose);
    signalEntitySource->connectTo(signal);
    signal->connectTo(signalDispose);

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(3.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);
    model->getSimulation()->start();

    EXPECT_EQ(wait->getQueue(), queue);
    EXPECT_EQ(wait->getSignalData(), signalData);
    EXPECT_EQ(signal->getSignalData(), signalData);
    EXPECT_EQ(queue->size(), 0u);
    EXPECT_EQ(signalData->remainsToLimit(), 0u);
    EXPECT_EQ(model->getDataManager()->getNumberOfDataDefinitions(Util::TypeOf<Entity>()), 0u);
}

TEST(SimulatorRuntimeTest, SignalAndWaitSharedSignalDataRemainCoherentAfterRecheck) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SignalDataProbe signalData(model, "RecheckSharedSignalData");
    Queue* queue = new Queue(model, "RecheckSharedWaitQueue");

    WaitProbe wait(model, "RecheckSharedWait");
    wait.setQueue(queue);
    wait.setWaitType(Wait::WaitType::WaitForSignal);
    wait.setSignalData(&signalData);
    wait.setLimitExpression("1");

    SignalProbe signal(model, "RecheckSharedSignal");
    signal.setSignalData(&signalData);
    signal.setLimitExpression("1");

    wait.CreateInternalAndAttachedDataProbe();
    std::string firstWaitError;
    std::string firstSignalError;
    EXPECT_TRUE(wait.CheckProbe(firstWaitError));
    EXPECT_TRUE(signal.CheckProbe(firstSignalError));

    std::string secondWaitError;
    std::string secondSignalError;
    EXPECT_TRUE(wait.CheckProbe(secondWaitError));
    EXPECT_TRUE(signal.CheckProbe(secondSignalError));

    EXPECT_EQ(wait._signalData, &signalData);
    EXPECT_EQ(signal.SignalDataPtrProbe(), &signalData);
    EXPECT_EQ(wait._signalData, signal.SignalDataPtrProbe());
    EXPECT_TRUE(signalData.hasSignalDataEventHandler(&wait));
}

TEST(SimulatorRuntimeTest, BufferCheckFailsWhenCapacityIsZero) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BufferProbe buffer(model, "BufferCheckCapZero");
    buffer.setCapacity(0);

    std::string errorMessage;
    EXPECT_FALSE(buffer.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("Capacity greater than zero"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BufferExposesAllSimulationControlsAsProperties) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BufferProbe buffer(model, "BufferProperties");
    std::vector<std::string> propertyNames;
    for (GenesysKernel::SimulationControl* control : *buffer.getSimulationControls()->list()) {
        propertyNames.push_back(control->getName());
    }

    EXPECT_NE(std::find(propertyNames.begin(), propertyNames.end(), "ArrivalOnFullBufferRule"), propertyNames.end());
    EXPECT_NE(std::find(propertyNames.begin(), propertyNames.end(), "AdvanceOn"), propertyNames.end());
    EXPECT_NE(std::find(propertyNames.begin(), propertyNames.end(), "Capacity"), propertyNames.end());
    EXPECT_NE(std::find(propertyNames.begin(), propertyNames.end(), "Queue"), propertyNames.end());
    EXPECT_NE(std::find(propertyNames.begin(), propertyNames.end(), "Signal"), propertyNames.end());
}

TEST(SimulatorRuntimeTest, BufferCanRemoveQueueReferenceWithoutDeletingQueue) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BufferProbe buffer(model, "BufferQueueRemoval");
    Queue* queue = buffer.getQueue();
    ASSERT_NE(queue, nullptr);

    buffer.setQueue(nullptr);

    EXPECT_EQ(buffer.getQueue(), nullptr);
    EXPECT_EQ(model->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), queue->getName()), queue);
}

TEST(SimulatorRuntimeTest, BufferCheckRequiresSignalDataWhenAdvanceOnSignal) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BufferProbe buffer(model, "BufferCheckSignalRequired");
    buffer.setCapacity(2);
    buffer.setAdvanceOn(Buffer::AdvanceOn::Signal);
    buffer.setSignal(nullptr);

    std::string errorMessage;
    EXPECT_FALSE(buffer.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("requires a valid SignalData"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BufferRecheckLeavesAssociatedQueueManagedByQueueLifecycle) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BufferProbe buffer(model, "BufferRecheckResize");
    buffer.setCapacity(4);
    buffer.InitBetweenReplicationsProbe();
    ASSERT_EQ(buffer.RawBufferProbe()->size(), 0u);

    buffer.setCapacity(2);
    std::string checkError;
    EXPECT_TRUE(buffer.CheckProbe(checkError));
    EXPECT_EQ(buffer.RawBufferProbe()->size(), 0u);

    std::string secondCheckError;
    EXPECT_TRUE(buffer.CheckProbe(secondCheckError));
    EXPECT_EQ(buffer.RawBufferProbe()->size(), 0u);
}

TEST(SimulatorRuntimeTest, BufferSignalArrivalOccupiesFirstFreePositionInsteadOfLastByDefault) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SignalData signal(model, "BufferSignalModeSignal");
    BufferProbe buffer(model, "BufferSignalMode");
    buffer.setAdvanceOn(Buffer::AdvanceOn::Signal);
    buffer.setSignal(&signal);
    buffer.setCapacity(3);
    buffer.InitBetweenReplicationsProbe();

    Entity* existing = model->createEntity("BufferExisting", true);
    Entity* arriving = model->createEntity("BufferArriving", true);
    buffer.RawBufferProbe()->insertElement(new Waiting(existing, 0.0, &buffer));

    buffer.DispatchEventProbe(arriving);
    ASSERT_EQ(buffer.RawBufferProbe()->size(), 2u);
    EXPECT_EQ(buffer.RawBufferProbe()->getAtRank(0)->getEntity(), existing);
    EXPECT_EQ(buffer.RawBufferProbe()->getAtRank(1)->getEntity(), arriving);
}

TEST(SimulatorRuntimeTest, BufferNewArrivalsStoresIncomingEntityWhenQueueIsEmpty) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BufferProbe buffer(model, "BufferNewArrivalsNullGuard");
    CollectorSinkComponentProbe sink(model, "BufferNewArrivalsNullGuardSink");
    buffer.connectTo(&sink);
    buffer.setAdvanceOn(Buffer::AdvanceOn::NewArrivals);
    buffer.setCapacity(2);
    buffer.InitBetweenReplicationsProbe();

    Entity* arriving = model->createEntity("BufferIncoming", true);

    buffer.DispatchEventProbe(arriving);
    DrainFutureEvents(model);
    EXPECT_TRUE(sink.ReceivedEntities().empty());
    ASSERT_EQ(buffer.RawBufferProbe()->size(), 1u);
    EXPECT_EQ(buffer.RawBufferProbe()->first()->getEntity(), arriving);
}

TEST(SimulatorRuntimeTest, BufferNewArrivalsRemovesFirstEntityFromAssociatedQueue) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BufferProbe buffer(model, "BufferQueueAdvance");
    CollectorSinkComponentProbe sink(model, "BufferQueueAdvanceSink");
    buffer.connectTo(&sink);
    buffer.setCapacity(2);

    Entity* first = model->createEntity("BufferQueueFirst", true);
    Entity* second = model->createEntity("BufferQueueSecond", true);
    buffer.DispatchEventProbe(first);
    buffer.DispatchEventProbe(second);
    DrainFutureEvents(model);

    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(sink.ReceivedEntities().front(), first);
    ASSERT_EQ(buffer.RawBufferProbe()->size(), 1u);
    EXPECT_EQ(buffer.RawBufferProbe()->first()->getEntity(), second);
}

TEST(SimulatorRuntimeTest, BufferSignalReleasesFirstEntityFromAssociatedQueue) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SignalData signal(model, "BufferQueueSignal");
    BufferProbe buffer(model, "BufferQueueSignalMode");
    CollectorSinkComponentProbe sink(model, "BufferQueueSignalSink");
    buffer.connectTo(&sink);
    buffer.setAdvanceOn(Buffer::AdvanceOn::Signal);
    buffer.setSignal(&signal);
    buffer.CreateInternalAndAttachedDataProbe();

    Entity* waiting = model->createEntity("BufferQueueWaiting", true);
    buffer.DispatchEventProbe(waiting);
    ASSERT_EQ(buffer.RawBufferProbe()->size(), 1u);

    EXPECT_EQ(signal.generateSignal(0.0, 1u), 1u);
    DrainFutureEvents(model);
    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(sink.ReceivedEntities().front(), waiting);
    EXPECT_EQ(buffer.RawBufferProbe()->size(), 0u);
}

TEST(SimulatorRuntimeTest, BufferGenRoundTripRestoresAssociatedQueue) {
    const std::string path = "/tmp/genesys_buffer_queue_roundtrip_" + std::to_string(getpid()) + ".gen";
    std::remove(path.c_str());

    Simulator sourceSimulator;
    sourceSimulator.getPluginManager()->autoInsertPlugins();
    Model* sourceModel = sourceSimulator.getModelManager()->newModel();
    ASSERT_NE(sourceModel, nullptr);

    auto* queue = new Queue(sourceModel, "BufferPersistedQueue");
    auto* buffer = new Buffer(sourceModel, "BufferQueueRoundTrip");
    buffer->setQueue(queue);
    buffer->setCapacity(3);
    buffer->setAdvanceOn(Buffer::AdvanceOn::Signal);
    ASSERT_TRUE(sourceModel->save(path));

    Simulator loadedSimulator;
    loadedSimulator.getPluginManager()->autoInsertPlugins();
    Model* loadedModel = loadedSimulator.getModelManager()->loadModel(path);
    ASSERT_NE(loadedModel, nullptr);

    auto* loadedBuffer = dynamic_cast<Buffer*>(loadedModel->getComponentManager()->find("BufferQueueRoundTrip"));
    auto* loadedQueue = dynamic_cast<Queue*>(loadedModel->getDataManager()->getDataDefinition(
        Util::TypeOf<Queue>(), "BufferPersistedQueue"));
    ASSERT_NE(loadedBuffer, nullptr);
    ASSERT_NE(loadedQueue, nullptr);
    EXPECT_EQ(loadedBuffer->getQueue(), loadedQueue);
    EXPECT_EQ(loadedBuffer->getcapacity(), 3u);
    EXPECT_EQ(loadedBuffer->getadvanceOn(), Buffer::AdvanceOn::Signal);
    EXPECT_EQ(loadedModel->getDataManager()->getNumberOfDataDefinitions(Util::TypeOf<Queue>()), 2u);

    std::remove(path.c_str());
}

TEST(SimulatorRuntimeTest, PickStationCheckFailsWithoutPickableItems) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    PickStationProbe pick(model, "PickNoItems");
    pick.setSaveAttribute("Entity.PickStation");

    std::string errorMessage;
    EXPECT_FALSE(pick.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("requires at least one PickableStationItem"), std::string::npos);
}

TEST(SimulatorRuntimeTest, PickStationCheckFailsWhenAnyItemHasNoStation) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    PickStationProbe pick(model, "PickNullStation");
    pick.setSaveAttribute("Entity.PickStation");
    pick.addPickableStationItem(new PickableStationItem(static_cast<Station*>(nullptr), "1"));

    std::string errorMessage;
    EXPECT_FALSE(pick.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("without a valid Station"), std::string::npos);
}

TEST(SimulatorRuntimeTest, PickStationCheckFailsWithInvalidExpressionWhenExpressionConditionIsActive) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Station station(model, "PickExprStation");
    PickStationProbe pick(model, "PickInvalidExpression");
    pick.setSaveAttribute("Entity.PickStation");
    pick.setPickConditionExpression(true);
    pick.setPickConditionNumberInQueue(false);
    pick.setPickConditionNumberBusyResource(false);
    pick.addPickableStationItem(new PickableStationItem(&station, "1+"));

    std::string errorMessage;
    EXPECT_FALSE(pick.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("Expression"), std::string::npos);
}

TEST(SimulatorRuntimeTest, PickStationDispatchChoosesStationAndStoresSelectedId) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Station stationA(model, "PickStationA");
    Station stationB(model, "PickStationB");
    Attribute savedStationAttribute(model, "Entity.PickStation");
    PickStationProbe pick(model, "PickValidDispatch");
    CollectorSinkComponentProbe sink(model, "PickValidDispatchSink");
    pick.connectTo(&sink);
    pick.setSaveAttribute("Entity.PickStation");
    pick.setTestCondition(PickStation::TestCondition::MINIMUM);
    pick.setPickConditionExpression(true);
    pick.setPickConditionNumberInQueue(false);
    pick.setPickConditionNumberBusyResource(false);
    pick.addPickableStationItem(new PickableStationItem(&stationA, "5"));
    pick.addPickableStationItem(new PickableStationItem(&stationB, "1"));

    std::string checkError;
    ASSERT_TRUE(pick.CheckProbe(checkError)) << checkError;

    Entity* entity = model->createEntity("PickDispatchEntity", true);
    pick.DispatchEventProbe(entity);
    DrainFutureEvents(model);
    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(sink.ReceivedEntities()[0], entity);
    EXPECT_EQ(entity->getAttributeValue(savedStationAttribute.getId()), stationB.getId());
}

TEST(SimulatorRuntimeTest, RouteCheckAcceptsLabelDestinationWithoutStation) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CollectorSinkComponentProbe sink(model, "RouteLabelCheckSink");
    Label receiver(model, "RouteLabelReceiver");
    receiver.connectTo(&sink);

    RouteProbe route(model, "RouteToLabel");
    route.setRouteDestinationType(Route::DestinationType::Label);
    route.setLabel(receiver.getLabelDefinition());
    route.setRouteTimeExpression("0.0");

    std::string errorMessage;
    EXPECT_TRUE(route.CheckProbe(errorMessage)) << errorMessage;
    EXPECT_TRUE(errorMessage.empty());
}

TEST(SimulatorRuntimeTest, EnterStationReferenceCanBeSelectedAndRemovedThroughSimulationControl) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Station station(model, "EnterReferenceStation");
    EnterProbe enter(model, "EnterReference");
    GenesysKernel::SimulationControl* stationControl = nullptr;
    for (GenesysKernel::SimulationControl* control : *enter.getSimulationControls()->list()) {
        if (control != nullptr && control->getName() == "Station") {
            stationControl = control;
            break;
        }
    }
    ASSERT_NE(stationControl, nullptr);
    EXPECT_TRUE(stationControl->keepsExistingObjectChoicesWhenSet());

    stationControl->setValue(station.getName());
    EXPECT_EQ(enter.getStation(), &station);
    EXPECT_EQ(station.getEnterIntoStationComponent(), &enter);

    EXPECT_NO_THROW(stationControl->setValue("", true));
    EXPECT_EQ(enter.getStation(), nullptr);
    EXPECT_EQ(station.getEnterIntoStationComponent(), nullptr);
    EXPECT_EQ(model->getDataManager()->getDataDefinition(Util::TypeOf<Station>(), station.getName()), &station);
}

TEST(SimulatorRuntimeTest, EnterStationReplacementPreservesCardinalityAndSharedRouteReference) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Station stationA(model, "EnterStationA");
    Station stationB(model, "EnterStationB");
    EnterProbe first(model, "FirstEnter");
    EnterProbe second(model, "SecondEnter");
    RouteProbe route(model, "RouteSharingStation");

    first.setStation(&stationA);
    route.setStation(&stationA);
    EXPECT_EQ(route.getStation(), &stationA);
    EXPECT_EQ(stationA.getEnterIntoStationComponent(), &first);

    first.setStation(&stationB);
    EXPECT_EQ(stationA.getEnterIntoStationComponent(), nullptr);
    EXPECT_EQ(stationB.getEnterIntoStationComponent(), &first);
    EXPECT_EQ(route.getStation(), &stationA);

    second.setStation(&stationB);
    EXPECT_EQ(second.getStation(), nullptr);
    EXPECT_EQ(stationB.getEnterIntoStationComponent(), &first);
    EXPECT_EQ(model->getDataManager()->getDataDefinition(Util::TypeOf<Station>(), stationA.getName()), &stationA);
    EXPECT_EQ(model->getDataManager()->getDataDefinition(Util::TypeOf<Station>(), stationB.getName()), &stationB);
}

TEST(SimulatorRuntimeTest, TransferComponentsDoNotMaterializeExternalDefinitionsDuringPreparation) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    EnterProbe enter(model, "UnconfiguredEnter");
    RouteProbe route(model, "UnconfiguredRoute");
    MoveProbe move(model, "UnconfiguredMove");
    StoreProbe store(model, "UnconfiguredStore");
    UnstoreProbe unstore(model, "UnconfiguredUnstore");

    enter.CreateInternalAndAttachedDataProbe();
    route.CreateInternalAndAttachedDataProbe();
    move.CreateInternalAndAttachedDataProbe();
    store.CreateInternalAndAttachedDataProbe();
    unstore.CreateInternalAndAttachedDataProbe();

    EXPECT_EQ(enter.getStation(), nullptr);
    EXPECT_EQ(route.getStation(), nullptr);
    EXPECT_EQ(route.getLabel(), nullptr);
    EXPECT_EQ(move.getStation(), nullptr);
    EXPECT_EQ(move.getTransporter(), nullptr);
    EXPECT_EQ(store.getStorage(), nullptr);
    EXPECT_EQ(unstore.getStorage(), nullptr);
    EXPECT_EQ(model->getDataManager()->getDataDefinitionList(Util::TypeOf<Station>())->size(), 0u);
    EXPECT_EQ(model->getDataManager()->getDataDefinitionList(Util::TypeOf<Transporter>())->size(), 0u);
    EXPECT_EQ(model->getDataManager()->getDataDefinitionList(Util::TypeOf<Storage>())->size(), 0u);
    EXPECT_EQ(model->getDataManager()->getDataDefinitionList(Util::TypeOf<LabelDefinition>())->size(), 0u);
}

TEST(SimulatorRuntimeTest, RouteSaveAndLoadPreservesStationExpression) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RouteProbe source(model, "RoutePersistSource");
    source.setRouteDestinationType(Route::DestinationType::Station);
    source.setStationExpression("42");
    source.setRouteTimeExpression("3.5");
    source.setRouteTimeTimeUnit(Util::TimeUnit::minute);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    RouteProbe loaded(model, "RoutePersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getRouteDestinationType(), Route::DestinationType::Station);
    EXPECT_EQ(loaded.getStationExpression(), "42");
    EXPECT_EQ(loaded.getRouteTimeExpression(), "3.5");
    EXPECT_EQ(loaded.getRouteTimeTimeUnit(), Util::TimeUnit::minute);
}

TEST(SimulatorRuntimeTest, RouteDispatchUsesStationExpressionToReachResolvedEnterComponent) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Station station(model, "RouteExprStation");
    Enter enter(model, "RouteExprEnter");
    CollectorSinkComponentProbe sink(model, "RouteExprSink");
    EntityType routeEntityType(model, "RouteExprType");
    enter.setStation(&station);
    enter.setReportStatistics(false);
    enter.connectTo(&sink);

    RouteProbe route(model, "RouteExprDispatcher");
    route.setReportStatistics(false);
    route.setRouteDestinationType(Route::DestinationType::Station);
    route.setStationExpression(std::to_string(station.getId()));
    route.setRouteTimeExpression("0.0");

    std::string errorMessage;
    ASSERT_TRUE(route.CheckProbe(errorMessage)) << errorMessage;

    Entity* entity = model->createEntity("RouteExprEntity", true);
    entity->setEntityType(&routeEntityType);
    route.DispatchEventProbe(entity);
    DrainFutureEvents(model);

    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(sink.ReceivedEntities()[0], entity);
}

TEST(SimulatorRuntimeTest, RouteDispatchUsesLabelEnterComponentWhenDelayExpires) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CollectorSinkComponentProbe sink(model, "RouteLabelSink");
    Label receiver(model, "RouteLabelReceiver");
    receiver.connectTo(&sink);
    EntityType routeEntityType(model, "RouteLabelType");

    RouteProbe route(model, "RouteLabelDispatcher");
    route.setReportStatistics(false);
    route.setRouteDestinationType(Route::DestinationType::Label);
    route.setLabel(receiver.getLabelDefinition());
    route.setRouteTimeExpression("2.0");

    std::string errorMessage;
    ASSERT_TRUE(route.CheckProbe(errorMessage)) << errorMessage;

    Entity* entity = model->createEntity("RouteLabelEntity", true);
    entity->setEntityType(&routeEntityType);
    route.DispatchEventProbe(entity);
    EXPECT_TRUE(sink.ReceivedEntities().empty());

    DrainFutureEvents(model);
    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(sink.ReceivedEntities()[0], entity);
}

TEST(SimulatorRuntimeTest, DelayCreateInternalInitiallyCreatesStatisticsCollectorWhenEnabled) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DelayProbe delay(model, "DelayCreateStats");
    delay.setReportStatistics(true);
    delay.CreateInternalAndAttachedDataProbe();

    EXPECT_NE(delay.WaitTimeStatisticsCollectorProbe(), nullptr);
}

TEST(SimulatorRuntimeTest, DelayAttachedAttributeUsesInitialAllocationWhenStatisticsAreEnabled) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DelayProbe delay(model, "DelayInitialAllocationAttached");
    delay.setReportStatistics(true);
    delay.setAllocation(Util::AllocationType::Wait);
    delay.CreateInternalAndAttachedDataProbe();

    EXPECT_TRUE(delay.HasAttachedDataProbe("Entity.TotalWaitTime"));
    EXPECT_EQ(CountAttachedDelayAllocationAttributes(delay), 1u);
}

TEST(SimulatorRuntimeTest, DelayRecheckWithAllocationChangeKeepsOnlyCurrentAttachedAttribute) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DelayProbe delay(model, "DelayAllocationRecheck");
    delay.setReportStatistics(true);
    delay.setAllocation(Util::AllocationType::Wait);
    delay.CreateInternalAndAttachedDataProbe();
    ASSERT_TRUE(delay.HasAttachedDataProbe("Entity.TotalWaitTime"));

    delay.setAllocation(Util::AllocationType::Transfer);
    delay.CreateInternalAndAttachedDataProbe();
    EXPECT_FALSE(delay.HasAttachedDataProbe("Entity.TotalWaitTime"));
    EXPECT_TRUE(delay.HasAttachedDataProbe("Entity.TotalTransferTime"));
    EXPECT_EQ(CountAttachedDelayAllocationAttributes(delay), 1u);
}

TEST(SimulatorRuntimeTest, DelayRecheckWithStatisticsDisabledRemovesAllAllocationAttachedAttributes) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DelayProbe delay(model, "DelayDisableStatisticsAttached");
    delay.setReportStatistics(true);
    delay.setAllocation(Util::AllocationType::Transfer);
    delay.CreateInternalAndAttachedDataProbe();
    ASSERT_TRUE(delay.HasAttachedDataProbe("Entity.TotalTransferTime"));

    delay.setReportStatistics(false);
    delay.CreateInternalAndAttachedDataProbe();
    EXPECT_EQ(CountAttachedDelayAllocationAttributes(delay), 0u);
    EXPECT_EQ(delay.WaitTimeStatisticsCollectorProbe(), nullptr);
}

TEST(SimulatorRuntimeTest, DelayRecheckReenableStatisticsWithDifferentAllocationCreatesSingleExpectedAttachedAttribute) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DelayProbe delay(model, "DelayReenableDifferentAllocation");
    delay.setReportStatistics(true);
    delay.setAllocation(Util::AllocationType::Wait);
    delay.CreateInternalAndAttachedDataProbe();
    ASSERT_TRUE(delay.HasAttachedDataProbe("Entity.TotalWaitTime"));

    delay.setReportStatistics(false);
    delay.CreateInternalAndAttachedDataProbe();
    ASSERT_EQ(CountAttachedDelayAllocationAttributes(delay), 0u);

    delay.setAllocation(Util::AllocationType::Others);
    delay.setReportStatistics(true);
    delay.CreateInternalAndAttachedDataProbe();
    EXPECT_TRUE(delay.HasAttachedDataProbe("Entity.TotalOthersTime"));
    EXPECT_FALSE(delay.HasAttachedDataProbe("Entity.TotalWaitTime"));
    EXPECT_EQ(CountAttachedDelayAllocationAttributes(delay), 1u);
}

TEST(SimulatorRuntimeTest, DelayRecheckKeepsComponentConsistentForDispatchPathsAfterAllocationChanges) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DelayProbe delay(model, "DelayConsistentDispatchAfterRecheck");
    delay.setReportStatistics(true);
    delay.setAllocation(Util::AllocationType::ValueAdded);
    delay.CreateInternalAndAttachedDataProbe();
    ASSERT_NE(delay.WaitTimeStatisticsCollectorProbe(), nullptr);

    delay.setAllocation(Util::AllocationType::Transfer);
    delay.CreateInternalAndAttachedDataProbe();
    ASSERT_TRUE(delay.HasAttachedDataProbe(DelayAllocationAttributeName(Util::AllocationType::Transfer)));
    ASSERT_EQ(CountAttachedDelayAllocationAttributes(delay), 1u);
    ASSERT_NE(delay.WaitTimeStatisticsCollectorProbe(), nullptr);
    ASSERT_NE(delay.WaitTimeStatisticsCollectorProbe()->getStatistics(), nullptr);
    ASSERT_NE(delay.WaitTimeStatisticsCollectorProbe()->getStatistics()->getCollector(), nullptr);
    EXPECT_NO_THROW(delay.AddWaitTimeValueProbe(2.0));
}

TEST(SimulatorRuntimeTest, DelayRecheckWithStatisticsEnabledIsIdempotentAndPreservesInternalCollector) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DelayProbe delay(model, "DelayIdempotentStats");
    delay.setReportStatistics(true);
    delay.CreateInternalAndAttachedDataProbe();
    StatisticsCollector* firstCollector = delay.WaitTimeStatisticsCollectorProbe();
    ASSERT_NE(firstCollector, nullptr);

    delay.CreateInternalAndAttachedDataProbe();
    EXPECT_EQ(delay.WaitTimeStatisticsCollectorProbe(), firstCollector);
    EXPECT_NE(delay.WaitTimeStatisticsCollectorProbe()->getStatistics(), nullptr);
}

TEST(SimulatorRuntimeTest, DelayRecheckWithStatisticsDisabledClearsInternalCollectorPointer) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DelayProbe delay(model, "DelayDisableStats");
    delay.setReportStatistics(true);
    delay.CreateInternalAndAttachedDataProbe();
    ASSERT_NE(delay.WaitTimeStatisticsCollectorProbe(), nullptr);

    delay.setReportStatistics(false);
    delay.CreateInternalAndAttachedDataProbe();
    EXPECT_EQ(delay.WaitTimeStatisticsCollectorProbe(), nullptr);
}

TEST(SimulatorRuntimeTest, DelayRecheckCanRecreateCollectorAfterDisablingAndReenablingStatistics) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DelayProbe delay(model, "DelayRecreateStats");
    delay.setReportStatistics(true);
    delay.CreateInternalAndAttachedDataProbe();
    ASSERT_NE(delay.WaitTimeStatisticsCollectorProbe(), nullptr);

    delay.setReportStatistics(false);
    delay.CreateInternalAndAttachedDataProbe();
    ASSERT_EQ(delay.WaitTimeStatisticsCollectorProbe(), nullptr);

    delay.setReportStatistics(true);
    delay.CreateInternalAndAttachedDataProbe();
    StatisticsCollector* recreatedCollector = delay.WaitTimeStatisticsCollectorProbe();
    ASSERT_NE(recreatedCollector, nullptr);
    EXPECT_NE(recreatedCollector->getStatistics(), nullptr);
}

TEST(SimulatorRuntimeTest, DelayCollectorAccessPathRemainsValidAcrossStatisticsRecheckSequence) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    DelayProbe delay(model, "DelayCollectorPath");
    delay.setReportStatistics(true);
    delay.CreateInternalAndAttachedDataProbe();
    delay.CreateInternalAndAttachedDataProbe();

    delay.setReportStatistics(false);
    delay.CreateInternalAndAttachedDataProbe();
    ASSERT_EQ(delay.WaitTimeStatisticsCollectorProbe(), nullptr);

    delay.setReportStatistics(true);
    delay.CreateInternalAndAttachedDataProbe();
    ASSERT_NE(delay.WaitTimeStatisticsCollectorProbe(), nullptr);
    ASSERT_NE(delay.WaitTimeStatisticsCollectorProbe()->getStatistics(), nullptr);
    ASSERT_NE(delay.WaitTimeStatisticsCollectorProbe()->getStatistics()->getCollector(), nullptr);

    EXPECT_NO_THROW(delay.AddWaitTimeValueProbe(1.5));
}

TEST(SimulatorRuntimeTest, SignalDataCheckFailsWithoutHandlers) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SignalDataProbe signal(model, "SignalCheckInvalid");
    std::string errorMessage;
    EXPECT_FALSE(signal.CheckProbe(errorMessage));
    EXPECT_FALSE(errorMessage.empty());
    EXPECT_NE(errorMessage.find("requires at least one event handler"), std::string::npos);
}

TEST(SimulatorRuntimeTest, SignalDataCheckPassesWithValidHandler) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SignalDataProbe signal(model, "SignalCheckValid");
    Wait wait(model, "SignalCheckWait");
    signal.addSignalDataEventHandler([](SignalData*) { return 0u; }, &wait);

    std::string errorMessage;
    EXPECT_TRUE(signal.CheckProbe(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST(SimulatorRuntimeTest, MatchAnyReleasesOnlyWhenAllQueuesHaveEnoughEntities) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    MatchProbe match(model, "MatchAnyBasic");
    CollectorSinkComponentProbe sink(model, "MatchAnyBasicSink");
    match.connectTo(&sink);
    match.setRule(Match::Rule::Any);
    match.setNumberOfQueues(2);
    match.setMatchSize("1");
    match.CreateInternalAndAttachedDataProbe();

    EntityType* partType = new EntityType(model, "MatchAnyBasicPart");
    Entity* q0e1 = model->createEntity("MatchAnyQ0E1", true);
    Entity* q1e1 = model->createEntity("MatchAnyQ1E1", true);
    q0e1->setEntityType(partType);
    q1e1->setEntityType(partType);

    match.DispatchEventProbe(q0e1, 0);
    DrainFutureEvents(model);
    EXPECT_TRUE(sink.ReceivedEntities().empty());

    match.DispatchEventProbe(q1e1, 1);
    DrainFutureEvents(model);

    ASSERT_EQ(sink.ReceivedEntities().size(), 2u);
    EXPECT_EQ(sink.ReceivedEntities()[0], q0e1);
    EXPECT_EQ(sink.ReceivedEntities()[1], q1e1);
}

TEST(SimulatorRuntimeTest, MatchAnyWithMatchSizeTwoReleasesExactlyTwoPerQueueAndKeepsOverflowWaiting) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    MatchProbe match(model, "MatchAnySizeTwo");
    CollectorSinkComponentProbe sink(model, "MatchAnySizeTwoSink");
    match.connectTo(&sink);
    match.setRule(Match::Rule::Any);
    match.setNumberOfQueues(2);
    match.setMatchSize("2");
    match.CreateInternalAndAttachedDataProbe();

    EntityType* partType = new EntityType(model, "MatchAnySizeTwoPart");
    Entity* q0e1 = model->createEntity("MatchAny2Q0E1", true);
    Entity* q0e2 = model->createEntity("MatchAny2Q0E2", true);
    Entity* q0e3 = model->createEntity("MatchAny2Q0E3", true);
    Entity* q1e1 = model->createEntity("MatchAny2Q1E1", true);
    Entity* q1e2 = model->createEntity("MatchAny2Q1E2", true);
    q0e1->setEntityType(partType);
    q0e2->setEntityType(partType);
    q0e3->setEntityType(partType);
    q1e1->setEntityType(partType);
    q1e2->setEntityType(partType);

    match.DispatchEventProbe(q0e1, 0);
    match.DispatchEventProbe(q0e2, 0);
    match.DispatchEventProbe(q0e3, 0);
    match.DispatchEventProbe(q1e1, 1);
    match.DispatchEventProbe(q1e2, 1);
    DrainFutureEvents(model);

    Queue* q0 = dynamic_cast<Queue*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), "MatchAnySizeTwo.Queue0"));
    Queue* q1 = dynamic_cast<Queue*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), "MatchAnySizeTwo.Queue1"));
    ASSERT_NE(q0, nullptr);
    ASSERT_NE(q1, nullptr);
    EXPECT_EQ(q0->size(), 1u);
    EXPECT_EQ(q1->size(), 0u);
    ASSERT_EQ(sink.ReceivedEntities().size(), 4u);
}

TEST(SimulatorRuntimeTest, MatchByAttributeSynchronizesOnlyCompatibleAttributeValues) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    (void)new Attribute(model, "Color");
    MatchProbe match(model, "MatchByAttribute");
    CollectorSinkComponentProbe sink(model, "MatchByAttributeSink");
    match.connectTo(&sink);
    match.setRule(Match::Rule::ByAttribute);
    match.setNumberOfQueues(2);
    match.setMatchSize("1");
    match.setAttributeName("Color");
    match.CreateInternalAndAttachedDataProbe();

    EntityType* partType = new EntityType(model, "MatchByAttributePart");
    Entity* q0Color1 = model->createEntity("MatchByAttrQ0Color1", true);
    Entity* q1Color2 = model->createEntity("MatchByAttrQ1Color2", true);
    Entity* q0Color2 = model->createEntity("MatchByAttrQ0Color2", true);
    q0Color1->setEntityType(partType);
    q1Color2->setEntityType(partType);
    q0Color2->setEntityType(partType);
    q0Color1->setAttributeValue("Color", 1.0);
    q1Color2->setAttributeValue("Color", 2.0);
    q0Color2->setAttributeValue("Color", 2.0);

    match.DispatchEventProbe(q0Color1, 0);
    match.DispatchEventProbe(q1Color2, 1);
    DrainFutureEvents(model);
    EXPECT_TRUE(sink.ReceivedEntities().empty());

    match.DispatchEventProbe(q0Color2, 0);
    DrainFutureEvents(model);

    Queue* q0 = dynamic_cast<Queue*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), "MatchByAttribute.Queue0"));
    Queue* q1 = dynamic_cast<Queue*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), "MatchByAttribute.Queue1"));
    ASSERT_NE(q0, nullptr);
    ASSERT_NE(q1, nullptr);
    ASSERT_EQ(sink.ReceivedEntities().size(), 2u);
    EXPECT_EQ(q0->size(), 1u);
    EXPECT_EQ(q1->size(), 0u);
    EXPECT_EQ(sink.ReceivedEntities()[0], q0Color2);
    EXPECT_EQ(sink.ReceivedEntities()[1], q1Color2);
}

TEST(SimulatorRuntimeTest, MatchPersistenceRoundTripPreservesRuleQueueCountMatchSizeAndAttribute) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    MatchProbe source(model, "MatchPersistSource");
    source.setRule(Match::Rule::ByAttribute);
    source.setNumberOfQueues(4);
    source.setMatchSize("3");
    source.setAttributeName("Color");
    source.setQueueOrderRule(Queue::OrderRule::SMALLESTVALUE);
    source.setQueueOrderAttributeName("Price");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    MatchProbe loaded(model, "MatchPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getRule(), Match::Rule::ByAttribute);
    EXPECT_EQ(loaded.getNumberOfQueues(), 4u);
    EXPECT_EQ(loaded.getMatchSize(), "3");
    EXPECT_EQ(loaded.getAttributeName(), "Color");
    EXPECT_EQ(loaded.getQueueOrderRule(), Queue::OrderRule::SMALLESTVALUE);
    EXPECT_EQ(loaded.getQueueOrderAttributeName(), "Price");
}

TEST(SimulatorRuntimeTest, MatchPropagatesCommonQueueOrderingToExistingAndNewQueues) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);
    MatchProbe match(model, "MatchQueueOrdering");
    match.setNumberOfQueues(2);
    match.setQueueOrderAttributeName("Price");
    match.setQueueOrderRule(Queue::OrderRule::HIGHESTVALUE);
    match.CreateInternalAndAttachedDataProbe();

    auto getMatchQueue = [model](const std::string& name) {
        return dynamic_cast<Queue*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), name));
    };
    Queue* q0 = getMatchQueue("MatchQueueOrdering.Queue0");
    Queue* q1 = getMatchQueue("MatchQueueOrdering.Queue1");
    ASSERT_NE(q0, nullptr);
    ASSERT_NE(q1, nullptr);
    EXPECT_EQ(q0->getOrderRule(), Queue::OrderRule::HIGHESTVALUE);
    EXPECT_EQ(q1->getOrderRule(), Queue::OrderRule::HIGHESTVALUE);
    EXPECT_EQ(q0->getAttributeName(), "Price");
    EXPECT_EQ(q1->getAttributeName(), "Price");

    for (Queue::OrderRule rule : {Queue::OrderRule::FIFO, Queue::OrderRule::LIFO,
                                  Queue::OrderRule::HIGHESTVALUE, Queue::OrderRule::SMALLESTVALUE}) {
        match.setQueueOrderRule(rule);
        EXPECT_EQ(q0->getOrderRule(), rule);
        EXPECT_EQ(q1->getOrderRule(), rule);
    }

    match.setNumberOfQueues(3);
    match.CreateInternalAndAttachedDataProbe();
    Queue* q2 = getMatchQueue("MatchQueueOrdering.Queue2");
    ASSERT_NE(q2, nullptr);
    EXPECT_EQ(q2->getOrderRule(), match.getQueueOrderRule());
    EXPECT_EQ(q2->getAttributeName(), "Price");
}

TEST(SimulatorRuntimeTest, MatchQueueOrderingAndInternalQueuesSurviveGenRoundTrip) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);
    auto* match = new Match(model, "MatchQueueRoundTrip");
    match->setNumberOfQueues(3);
    match->setQueueOrderRule(Queue::OrderRule::SMALLESTVALUE);
    match->setQueueOrderAttributeName("Cost");
    ModelComponent::CreateInternalData(match);

    const std::string path = "/tmp/genesys_match_queue_roundtrip_" + std::to_string(getpid()) + ".gen";
    std::remove(path.c_str());
    ASSERT_TRUE(model->save(path));
    Model* loaded = simulator.getModelManager()->loadModel(path);
    ASSERT_NE(loaded, nullptr);
    auto* loadedMatch = dynamic_cast<Match*>(loaded->getComponentManager()->find("MatchQueueRoundTrip"));
    ASSERT_NE(loadedMatch, nullptr);
    EXPECT_EQ(loadedMatch->getNumberOfQueues(), 3u);
    EXPECT_EQ(loaded->getDataManager()->getNumberOfDataDefinitions(Util::TypeOf<Queue>()), 3u);

    ModelComponent::CreateInternalData(loadedMatch);
    EXPECT_EQ(loaded->getDataManager()->getNumberOfDataDefinitions(Util::TypeOf<Queue>()), 3u);
    for (unsigned int i = 0; i < 3; ++i) {
        auto* queue = dynamic_cast<Queue*>(loaded->getDataManager()->getDataDefinition(
            Util::TypeOf<Queue>(), "MatchQueueRoundTrip.Queue" + std::to_string(i)));
        ASSERT_NE(queue, nullptr);
        EXPECT_EQ(queue->getOrderRule(), Queue::OrderRule::SMALLESTVALUE);
        EXPECT_EQ(queue->getAttributeName(), "Cost");
    }
    std::remove(path.c_str());
}

TEST(SimulatorRuntimeTest, MatchCheckValidatesQueueCountMatchSizeAndByAttributeContract) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    MatchProbe invalidQueues(model, "MatchCheckInvalidQueues");
    invalidQueues.setRule(Match::Rule::Any);
    invalidQueues.setNumberOfQueues(1);
    invalidQueues.setMatchSize("1");
    std::string invalidQueuesError;
    EXPECT_FALSE(invalidQueues.CheckProbe(invalidQueuesError));
    EXPECT_NE(invalidQueuesError.find("NumberOfQueues"), std::string::npos);

    MatchProbe invalidMatchSize(model, "MatchCheckInvalidExpression");
    invalidMatchSize.setRule(Match::Rule::Any);
    invalidMatchSize.setNumberOfQueues(2);
    invalidMatchSize.setMatchSize("bad_expr(");
    std::string invalidExpressionError;
    EXPECT_FALSE(invalidMatchSize.CheckProbe(invalidExpressionError));
    EXPECT_NE(invalidExpressionError.find("MatchSize"), std::string::npos);

    MatchProbe invalidAttribute(model, "MatchCheckInvalidAttribute");
    invalidAttribute.setRule(Match::Rule::ByAttribute);
    invalidAttribute.setNumberOfQueues(2);
    invalidAttribute.setMatchSize("1");
    invalidAttribute.setAttributeName("MissingColorAttribute");
    std::string invalidAttributeError;
    EXPECT_FALSE(invalidAttribute.CheckProbe(invalidAttributeError));
    EXPECT_NE(invalidAttributeError.find("AttributeName"), std::string::npos);

    (void)new Attribute(model, "Color");
    MatchProbe valid(model, "MatchCheckValid");
    valid.setRule(Match::Rule::ByAttribute);
    valid.setNumberOfQueues(2);
    valid.setMatchSize("1");
    valid.setAttributeName("Color");
    std::string validError;
    EXPECT_TRUE(valid.CheckProbe(validError));
    EXPECT_TRUE(validError.empty());
}

TEST(SimulatorRuntimeTest, BatchAnyFormsSingleBatchWithAtLeastBatchSizeAndKeepsOverflowQueued) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BatchProbe batch(model, "BatchAny");
    CollectorSinkComponentProbe sink(model, "BatchAnySink");
    batch.connectTo(&sink);
    batch.setBatchSize("2");
    batch.setRule(Batch::Rule::Any);
    batch.CreateInternalAndAttachedDataProbe();

    EntityType* partType = new EntityType(model, "BatchAnyPart");
    Entity* e1 = model->createEntity("AnyE1", true);
    Entity* e2 = model->createEntity("AnyE2", true);
    Entity* e3 = model->createEntity("AnyE3", true);
    e1->setEntityType(partType);
    e2->setEntityType(partType);
    e3->setEntityType(partType);

    batch.DispatchEventProbe(e1);
    batch.DispatchEventProbe(e2);
    batch.DispatchEventProbe(e3);
    DrainFutureEvents(model);

    Queue* queue = dynamic_cast<Queue*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), "BatchAny.Queue"));
    ASSERT_NE(queue, nullptr);
    EXPECT_EQ(queue->size(), 1u);
    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
}

TEST(SimulatorRuntimeTest, BatchByAttributeFormsExactBatchSizeOfFirstCompatibleEntities) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BatchProbe batch(model, "BatchByAttribute");
    CollectorSinkComponentProbe sink(model, "BatchByAttributeSink");
    batch.connectTo(&sink);
    batch.setBatchSize("2");
    batch.setRule(Batch::Rule::ByAttribute);
    batch.setAttributeName("Color");
    batch.CreateInternalAndAttachedDataProbe();

    EntityType* partType = new EntityType(model, "BatchByAttrPart");
    (void)new Attribute(model, "Color");
    Entity* e1 = model->createEntity("ByAttrE1", true);
    Entity* e2 = model->createEntity("ByAttrE2", true);
    Entity* e3 = model->createEntity("ByAttrE3", true);
    Entity* e4 = model->createEntity("ByAttrE4", true);
    e1->setEntityType(partType);
    e2->setEntityType(partType);
    e3->setEntityType(partType);
    e4->setEntityType(partType);
    e1->setAttributeValue("Color", 1.0);
    e2->setAttributeValue("Color", 2.0);
    e3->setAttributeValue("Color", 1.0);
    e4->setAttributeValue("Color", 1.0);

    batch.DispatchEventProbe(e1);
    batch.DispatchEventProbe(e2);
    batch.DispatchEventProbe(e3);
    batch.DispatchEventProbe(e4);
    DrainFutureEvents(model);

    Queue* queue = dynamic_cast<Queue*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), "BatchByAttribute.Queue"));
    ASSERT_NE(queue, nullptr);
    EXPECT_EQ(queue->size(), 2u);
    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
}

TEST(SimulatorRuntimeTest, BatchTemporaryThenSeparateReleasesOriginalMembersInOrder) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BatchProbe batch(model, "BatchTemp");
    SeparateProbe separate(model, "SeparateAfterTemp");
    CollectorSinkComponentProbe sink(model, "BatchTempSink");
    batch.connectTo(&separate);
    separate.connectTo(&sink);
    batch.setBatchType(Batch::BatchType::Temporary);
    batch.setBatchSize("2");
    batch.setRule(Batch::Rule::Any);
    batch.CreateInternalAndAttachedDataProbe();

    EntityType* partType = new EntityType(model, "BatchTempPart");
    Entity* e1 = model->createEntity("TempE1", true);
    Entity* e2 = model->createEntity("TempE2", true);
    e1->setEntityType(partType);
    e2->setEntityType(partType);

    batch.DispatchEventProbe(e1);
    batch.DispatchEventProbe(e2);
    DrainFutureEvents(model);

    ASSERT_EQ(sink.ReceivedEntities().size(), 2u);
    EXPECT_EQ(sink.ReceivedEntities()[0], e1);
    EXPECT_EQ(sink.ReceivedEntities()[1], e2);
}

TEST(SimulatorRuntimeTest, BatchPermanentRepresentativePassesThroughSeparateWithoutResurrectingMembers) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BatchProbe batch(model, "BatchPermanent");
    SeparateProbe separate(model, "SeparateAfterPermanent");
    CollectorSinkComponentProbe sink(model, "BatchPermanentSink");
    batch.connectTo(&separate);
    separate.connectTo(&sink);
    batch.setBatchType(Batch::BatchType::Permanent);
    batch.setBatchSize("2");
    batch.setRule(Batch::Rule::Any);
    batch.CreateInternalAndAttachedDataProbe();

    EntityType* partType = new EntityType(model, "BatchPermanentPart");
    Entity* e1 = model->createEntity("PermE1", true);
    Entity* e2 = model->createEntity("PermE2", true);
    const Util::identification e1Id = e1->getId();
    const Util::identification e2Id = e2->getId();
    e1->setEntityType(partType);
    e2->setEntityType(partType);

    batch.DispatchEventProbe(e1);
    batch.DispatchEventProbe(e2);
    DrainFutureEvents(model);

    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_NE(sink.ReceivedEntities()[0], e1);
    EXPECT_NE(sink.ReceivedEntities()[0], e2);
    EXPECT_EQ(dynamic_cast<Entity*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Entity>(), e1Id)), nullptr);
    EXPECT_EQ(dynamic_cast<Entity*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Entity>(), e2Id)), nullptr);
}

TEST(SimulatorRuntimeTest, BatchCheckValidatesByAttributeRequirementAndMinimalValidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BatchProbe invalidBatch(model, "BatchCheckInvalid");
    invalidBatch.setRule(Batch::Rule::ByAttribute);
    invalidBatch.setBatchSize("2");
    invalidBatch.setAttributeName("");
    std::string invalidError;
    EXPECT_FALSE(invalidBatch.CheckProbe(invalidError));
    EXPECT_FALSE(invalidError.empty());

    BatchProbe validBatch(model, "BatchCheckValid");
    validBatch.setRule(Batch::Rule::Any);
    validBatch.setBatchSize("2");
    std::string validError;
    EXPECT_TRUE(validBatch.CheckProbe(validError));
    EXPECT_TRUE(validError.empty());
}

TEST(SimulatorRuntimeTest, SeparateHandlesUngroupedEntitySafely) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SeparateProbe separate(model, "SeparateUngrouped");
    CollectorSinkComponentProbe sink(model, "SeparateUngroupedSink");
    separate.connectTo(&sink);

    EntityType* partType = new EntityType(model, "SeparateUngroupedPart");
    Entity* entity = model->createEntity("UngroupedEntity", true);
    entity->setEntityType(partType);
    entity->setAttributeValue("Entity.Group", 0.0, "", true);

    separate.DispatchEventProbe(entity);
    DrainFutureEvents(model);

    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(sink.ReceivedEntities()[0], entity);
}

TEST(SimulatorRuntimeTest, SeparateCheckAndValidGroupReferenceRemainCoherent) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SeparateProbe separate(model, "SeparateValidGroup");
    CollectorSinkComponentProbe sink(model, "SeparateValidGroupSink");
    separate.connectTo(&sink);

    std::string checkError;
    EXPECT_TRUE(separate.CheckProbe(checkError));
    EXPECT_TRUE(checkError.empty());

    EntityType* partType = new EntityType(model, "SeparateGroupedPart");
    EntityGroup* entityGroup = new EntityGroup(model, "ManualEntityGroup");
    Entity* representative = model->createEntity("Representative", true);
    Entity* member = model->createEntity("Member", true);
    representative->setEntityType(partType);
    member->setEntityType(partType);
    representative->setAttributeValue("Entity.Group", entityGroup->getId(), "", true);
    entityGroup->insertElement(representative->getId(), member);

    separate.DispatchEventProbe(representative);
    DrainFutureEvents(model);

    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(sink.ReceivedEntities()[0], member);
    EXPECT_EQ(member->getAttributeValue("Entity.Group"), 0.0);
}

TEST(SimulatorRuntimeTest, EntityGroupInsertAndGetExistingGroupPreservesInsertionOrder) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    EntityGroupProbe entityGroup(model, "EntityGroupExisting");
    EntityType* partType = new EntityType(model, "EntityGroupExistingPart");
    Entity* e1 = model->createEntity("GroupE1", true);
    Entity* e2 = model->createEntity("GroupE2", true);
    e1->setEntityType(partType);
    e2->setEntityType(partType);

    const unsigned int groupKey = 101u;
    entityGroup.insertElement(groupKey, e1);
    entityGroup.insertElement(groupKey, e2);
    List<Entity*>* members = entityGroup.getGroup(groupKey);

    ASSERT_NE(members, nullptr);
    ASSERT_EQ(members->size(), 2u);
    EXPECT_EQ(members->getAtRank(0), e1);
    EXPECT_EQ(members->getAtRank(1), e2);
}

TEST(SimulatorRuntimeTest, EntityGroupGetGroupReturnsNullptrForMissingGroup) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    EntityGroupProbe entityGroup(model, "EntityGroupMissing");
    EXPECT_EQ(entityGroup.getGroup(999u), nullptr);
}

TEST(SimulatorRuntimeTest, EntityGroupRemoveElementDeletesEmptyGroupEntry) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    EntityGroupProbe entityGroup(model, "EntityGroupRemove");
    EntityType* partType = new EntityType(model, "EntityGroupRemovePart");
    Entity* e1 = model->createEntity("GroupRemoveE1", true);
    e1->setEntityType(partType);

    const unsigned int groupKey = 202u;
    entityGroup.insertElement(groupKey, e1);
    ASSERT_NE(entityGroup.getGroup(groupKey), nullptr);

    entityGroup.removeElement(groupKey, e1);
    EXPECT_EQ(entityGroup.getGroup(groupKey), nullptr);
}

TEST(SimulatorRuntimeTest, EntityGroupInitBetweenReplicationsClearsAllRuntimeGroups) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    EntityGroupProbe entityGroup(model, "EntityGroupReplicationReset");
    EntityType* partType = new EntityType(model, "EntityGroupReplicationResetPart");
    Entity* e1 = model->createEntity("GroupResetE1", true);
    Entity* e2 = model->createEntity("GroupResetE2", true);
    e1->setEntityType(partType);
    e2->setEntityType(partType);

    entityGroup.insertElement(301u, e1);
    entityGroup.insertElement(302u, e2);
    ASSERT_NE(entityGroup.getGroup(301u), nullptr);
    ASSERT_NE(entityGroup.getGroup(302u), nullptr);

    entityGroup.InitBetweenReplicationsProbe();
    EXPECT_EQ(entityGroup.getGroup(301u), nullptr);
    EXPECT_EQ(entityGroup.getGroup(302u), nullptr);
}

TEST(SimulatorRuntimeTest, EntityGroupStatisticsToggleResetsAndRecreatesCollectorOnRecheck) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    EntityGroupProbe entityGroup(model, "EntityGroupStatsToggle");
    ASSERT_NE(entityGroup.NumberInGroupCollectorProbe(), nullptr);

    entityGroup.setReportStatistics(false);
    entityGroup.CreateInternalAndAttachedDataProbe();
    EXPECT_EQ(entityGroup.NumberInGroupCollectorProbe(), nullptr);

    entityGroup.setReportStatistics(true);
    entityGroup.CreateInternalAndAttachedDataProbe();
    EXPECT_NE(entityGroup.NumberInGroupCollectorProbe(), nullptr);
}

TEST(SimulatorRuntimeTest, EntityGroupDestructorCleansOwnedGroupContainersSafely) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    EXPECT_NO_FATAL_FAILURE({
        EntityGroupProbe entityGroup(model, "EntityGroupDestructorCleanup");
        EntityType* partType = new EntityType(model, "EntityGroupDestructorPart");
        Entity* e1 = model->createEntity("GroupDestructorE1", true);
        Entity* e2 = model->createEntity("GroupDestructorE2", true);
        e1->setEntityType(partType);
        e2->setEntityType(partType);
        entityGroup.insertElement(401u, e1);
        entityGroup.insertElement(401u, e2);
        entityGroup.insertElement(402u, e1);
    });
}

TEST(SimulatorRuntimeTest, ProcessCreateInternalMacroComponentKeepsSeizeDelayReleaseChainCoherent) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ProcessProbe process(model, "ProcessCreateMacro");
    Delay sink(model, "ProcessCreateMacroSink");
    process.getConnectionManager()->insert(&sink);
    process.CreateInternalAndAttachedDataProbe();

    ASSERT_NE(process.SeizePtrProbe(), nullptr);
    ASSERT_NE(process.DelayPtrProbe(), nullptr);
    ASSERT_NE(process.ReleasePtrProbe(), nullptr);
    EXPECT_EQ(process.SeizePtrProbe()->getLevel(), process.getId());
    EXPECT_EQ(process.DelayPtrProbe()->getLevel(), process.getId());
    EXPECT_EQ(process.ReleasePtrProbe()->getLevel(), process.getId());
    ASSERT_NE(process.SeizePtrProbe()->getConnectionManager()->getFrontConnection(), nullptr);
    ASSERT_NE(process.DelayPtrProbe()->getConnectionManager()->getFrontConnection(), nullptr);
    EXPECT_EQ(process.SeizePtrProbe()->getConnectionManager()->getFrontConnection()->component, process.DelayPtrProbe());
    EXPECT_EQ(process.DelayPtrProbe()->getConnectionManager()->getFrontConnection()->component, process.ReleasePtrProbe());
    ASSERT_NE(process.getConnectionManager()->getFrontConnection(), nullptr);
    EXPECT_EQ(process.getConnectionManager()->getFrontConnection()->component, process.SeizePtrProbe());
    ASSERT_NE(process.ReleasePtrProbe()->getConnectionManager()->getFrontConnection(), nullptr);
    EXPECT_EQ(process.ReleasePtrProbe()->getConnectionManager()->getFrontConnection()->component, &sink);
}

TEST(SimulatorRuntimeTest, ProcessRecheckReconcilesReleaseRequestsFromSeizeRequests) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ProcessProbe process(model, "ProcessReconcile");
    Queue* queue = new Queue(model, "ProcessReconcileQueue");
    process.setQueueableItem(new QueueableItem(queue));
    Resource* r1 = new Resource(model, "ProcessReconcileR1");
    Resource* r2 = new Resource(model, "ProcessReconcileR2");
    process.addSeizeRequest(new SeizableItem(r1, "1", SeizableItem::SelectionRule::LARGESTREMAININGCAPACITY, "Entity.CustomSaveR1"));
    process.addSeizeRequest(new SeizableItem(r2, "2", SeizableItem::SelectionRule::LARGESTREMAININGCAPACITY));
    process.CreateInternalAndAttachedDataProbe();

    std::string errorMessage;
    ASSERT_TRUE(process.CheckProbe(errorMessage)) << errorMessage;
    ASSERT_NE(process.ReleasePtrProbe(), nullptr);
    ASSERT_EQ(process.SeizePtrProbe()->getSeizeRequests()->size(), process.ReleasePtrProbe()->getReleaseRequests()->size());
    ASSERT_EQ(process.ReleasePtrProbe()->getReleaseRequests()->size(), 2u);
    EXPECT_EQ(process.ReleasePtrProbe()->getReleaseRequests()->getAtRank(0)->getSelectionRule(), SeizableItem::SelectionRule::SPECIFICMEMBER);
    EXPECT_EQ(process.ReleasePtrProbe()->getReleaseRequests()->getAtRank(1)->getSelectionRule(), SeizableItem::SelectionRule::SPECIFICMEMBER);
    EXPECT_EQ(process.ReleasePtrProbe()->getReleaseRequests()->getAtRank(0)->getSaveAttribute(), "Entity.CustomSaveR1");
    EXPECT_FALSE(process.ReleasePtrProbe()->getReleaseRequests()->getAtRank(1)->getSaveAttribute().empty());
}

TEST(SimulatorRuntimeTest, ProcessPersistenceRoundTripPreservesConfigurationAndReconcilesInternals) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ProcessProbe source(model, "ProcessPersistSource");
    Queue* queue = new Queue(model, "ProcessPersistQueue");
    source.setAllocationType(Util::AllocationType::ValueAdded);
    source.setPriority(7u);
    source.setPriorityExpression("2+3");
    source.setQueueableItem(new QueueableItem(queue));
    source.addSeizeRequest(new SeizableItem(new Resource(model, "ProcessPersistResource"), "3", SeizableItem::SelectionRule::LARGESTREMAININGCAPACITY));
    source.setDelayExpression("4");
    source.setDelayTimeUnit(Util::TimeUnit::minute);
    Delay sink(model, "ProcessPersistSink");
    source.getConnectionManager()->insert(&sink);
    source.CreateInternalAndAttachedDataProbe();

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    ProcessProbe loaded(model, "ProcessPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));

    EXPECT_EQ(loaded.getAllocationType(), Util::AllocationType::ValueAdded);
    EXPECT_EQ(loaded.getPriority(), 7u);
    EXPECT_EQ(loaded.getPriorityExpression(), "2+3");
    ASSERT_NE(loaded.getQueueableItem(), nullptr);
    EXPECT_EQ(loaded.getQueueableItem()->getQueueableName(), "ProcessPersistQueue");
    ASSERT_EQ(loaded.getSeizeRequests()->size(), 1u);
    EXPECT_EQ(loaded.getSeizeRequests()->getAtRank(0)->getResourceName(), "ProcessPersistResource");
    EXPECT_EQ(loaded.delayExpression(), "4");
    EXPECT_EQ(loaded.delayTimeUnit(), Util::TimeUnit::minute);
    ASSERT_NE(loaded.ReleasePtrProbe(), nullptr);
    EXPECT_EQ(loaded.SeizePtrProbe()->getSeizeRequests()->size(), loaded.ReleasePtrProbe()->getReleaseRequests()->size());
    EXPECT_EQ(fields.loadField("nextId", -1), sink.getId());
}

TEST(SimulatorRuntimeTest, ProcessCheckFailsWhenInternalCompositionIsInconsistent) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ProcessProbe process(model, "ProcessInvalid");
    process.setQueueableItem(new QueueableItem(new Queue(model, "ProcessInvalidQueue")));
    process.addSeizeRequest(new SeizableItem(new Resource(model, "ProcessInvalidResource"), "1", SeizableItem::SelectionRule::LARGESTREMAININGCAPACITY));
    process.CreateInternalAndAttachedDataProbe();
    process.SeizePtrProbe()->getConnectionManager()->connections()->clear();
    process.DelayPtrProbe()->getConnectionManager()->connections()->clear();
    process.ReleasePtrProbe()->getReleaseRequests()->clear();

    std::string errorMessage;
    EXPECT_FALSE(process.CheckProbe(errorMessage));
    EXPECT_FALSE(errorMessage.empty());
}

TEST(SimulatorRuntimeTest, ProcessCheckPassesWithMinimalValidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    ProcessProbe process(model, "ProcessValid");
    process.setQueueableItem(new QueueableItem(new Queue(model, "ProcessValidQueue")));
    process.addSeizeRequest(new SeizableItem(new Resource(model, "ProcessValidResource"), "1", SeizableItem::SelectionRule::LARGESTREMAININGCAPACITY));
    process.setDelayExpression("1");
    process.setDelayTimeUnit(Util::TimeUnit::second);
    process.CreateInternalAndAttachedDataProbe();

    std::string errorMessage;
    EXPECT_TRUE(process.CheckProbe(errorMessage)) << errorMessage;
}

TEST(SimulatorRuntimeTest, DISABLED_SearchQueueFindsEntityInRangeSavesRankAndRoutesToFoundPort) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SearchProbe search(model, "SearchFind");
    Queue queue(model, "SearchFindQueue");
    CollectorSinkComponentProbe notFoundSink(model, "SearchFindNotFound");
    CollectorSinkComponentProbe foundSink(model, "SearchFindFound");
    search.getConnectionManager()->insert(&notFoundSink);
    search.getConnectionManager()->insert(&foundSink);
    search.setSearchInType(Search::SearchInType::QUEUE);
    search.setSearchIn(&queue);
    search.setStartRank("1");
    search.setEndRank("3");
    search.setSearchCondition("1");
    search.setSaveFounRankAttribute("SearchFoundRankAttr");
    Attribute searchFoundRankAttr(model, "SearchFoundRankAttr");

    CollectorSinkComponentProbe producer(model, "SearchFindProducer");
    queue.insertElement(new Waiting(model->createEntity("SearchFindQueueE0", true), 0.0, &producer));
    queue.insertElement(new Waiting(model->createEntity("SearchFindQueueE1", true), 0.0, &producer));
    queue.insertElement(new Waiting(model->createEntity("SearchFindQueueE2", true), 0.0, &producer));

    Entity* trigger = model->createEntity("SearchFindTrigger", true);
    search.DispatchEventProbe(trigger);

    EXPECT_EQ(trigger->getAttributeValue("SearchFoundRankAttr"), 1.0);
    EXPECT_EQ(notFoundSink.ReceivedEntities().size(), 0u);
    ASSERT_EQ(foundSink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(foundSink.ReceivedEntities().front(), trigger);
}

TEST(SimulatorRuntimeTest, DISABLED_SearchQueueNotFoundRoutesToPortZeroAndSavesZeroRank) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SearchProbe search(model, "SearchNotFound");
    Queue queue(model, "SearchNotFoundQueue");
    CollectorSinkComponentProbe notFoundSink(model, "SearchNotFoundOut0");
    CollectorSinkComponentProbe foundSink(model, "SearchNotFoundOut1");
    search.getConnectionManager()->insert(&notFoundSink);
    search.getConnectionManager()->insert(&foundSink);
    search.setSearchInType(Search::SearchInType::QUEUE);
    search.setSearchIn(&queue);
    search.setStartRank("0");
    search.setEndRank("2");
    search.setSearchCondition("0");
    search.setSaveFounRankAttribute("SearchNotFoundRankAttr");
    Attribute searchNotFoundRankAttr(model, "SearchNotFoundRankAttr");

    CollectorSinkComponentProbe producer(model, "SearchNotFoundProducer");
    queue.insertElement(new Waiting(model->createEntity("SearchNotFoundQueueE0", true), 0.0, &producer));
    queue.insertElement(new Waiting(model->createEntity("SearchNotFoundQueueE1", true), 0.0, &producer));

    Entity* trigger = model->createEntity("SearchNotFoundTrigger", true);
    search.DispatchEventProbe(trigger);

    EXPECT_EQ(trigger->getAttributeValue("SearchNotFoundRankAttr"), 0.0);
    ASSERT_EQ(notFoundSink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(notFoundSink.ReceivedEntities().front(), trigger);
    EXPECT_EQ(foundSink.ReceivedEntities().size(), 0u);
}

TEST(SimulatorRuntimeTest, SearchPersistenceRoundTripPreservesConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Queue queue(model, "SearchPersistQueue");
    SearchProbe source(model, "SearchPersistSource");
    source.setSearchInType(Search::SearchInType::QUEUE);
    source.setSearchIn(&queue);
    source.setStartRank("2");
    source.setEndRank("4");
    source.setSearchCondition("Entity.Value > 0");
    source.setSaveFounRankAttribute("SearchPersistFoundRank");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    SearchProbe loaded(model, "SearchPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    ASSERT_NE(loaded.getSearchIn(), nullptr);
    EXPECT_EQ(loaded.getSearchInType(), Search::SearchInType::QUEUE);
    EXPECT_EQ(loaded.getStartRank(), "2");
    EXPECT_EQ(loaded.getEndRank(), "4");
    EXPECT_EQ(loaded.getSearchCondition(), "Entity.Value > 0");
    EXPECT_EQ(loaded.getSaveFounRankAttribute(), "SearchPersistFoundRank");
    EXPECT_EQ(loaded.getSearchInName(), "SearchPersistQueue");
}

TEST(SimulatorRuntimeTest, SearchCheckValidatesConditionSearchInAndMinimalQueueConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SearchProbe invalidCondition(model, "SearchCheckInvalidCondition");
    invalidCondition.setSearchInType(Search::SearchInType::QUEUE);
    invalidCondition.setSearchIn(new Queue(model, "SearchCheckInvalidConditionQueue"));
    invalidCondition.setStartRank("0");
    invalidCondition.setEndRank("1");
    invalidCondition.setSearchCondition("1+");
    invalidCondition.setSaveFounRankAttribute("SearchCheckInvalidConditionAttr");
    std::string invalidConditionMessage;
    EXPECT_FALSE(invalidCondition.CheckProbe(invalidConditionMessage));
    EXPECT_FALSE(invalidConditionMessage.empty());

    SearchProbe missingSearchIn(model, "SearchCheckMissingSearchIn");
    missingSearchIn.setSearchInType(Search::SearchInType::QUEUE);
    missingSearchIn.setStartRank("0");
    missingSearchIn.setEndRank("1");
    missingSearchIn.setSearchCondition("1");
    missingSearchIn.setSaveFounRankAttribute("SearchCheckMissingSearchInAttr");
    std::string missingSearchInMessage;
    EXPECT_FALSE(missingSearchIn.CheckProbe(missingSearchInMessage));
    EXPECT_NE(missingSearchInMessage.find("SearchIn was not defined"), std::string::npos);

    SearchProbe valid(model, "SearchCheckValid");
    Attribute validSearchAttribute(model, "SearchCheckValidAttr");
    valid.setSearchInType(Search::SearchInType::QUEUE);
    valid.setSearchIn(new Queue(model, "SearchCheckValidQueue"));
    valid.setStartRank("0");
    valid.setEndRank("1");
    valid.setSearchCondition("1");
    valid.setSaveFounRankAttribute("SearchCheckValidAttr");
    std::string validMessage;
    EXPECT_TRUE(valid.CheckProbe(validMessage)) << validMessage;
}

TEST(SimulatorRuntimeTest, DISABLED_RemoveEqualStartAndEndRankRemovesExactlyOneAndRoutesCorrectly) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RemoveProbe remove(model, "RemoveSingleRank");
    Queue queue(model, "RemoveSingleRankQueue");
    CollectorSinkComponentProbe mainSink(model, "RemoveSingleRankMain");
    CollectorSinkComponentProbe removedSink(model, "RemoveSingleRankRemoved");
    remove.getConnectionManager()->insert(&mainSink);
    remove.getConnectionManager()->insert(&removedSink);
    remove.setRemoveFromType(Remove::RemoveFromType::QUEUE);
    remove.setRemoveFrom(&queue);
    remove.setRemoveStartRank("1");
    remove.setRemoveEndRank("1");

    CollectorSinkComponentProbe producer(model, "RemoveSingleRankProducer");
    Entity* q0 = model->createEntity("RemoveSingleRankQ0", true);
    Entity* q1 = model->createEntity("RemoveSingleRankQ1", true);
    Entity* q2 = model->createEntity("RemoveSingleRankQ2", true);
    queue.insertElement(new Waiting(q0, 0.0, &producer));
    queue.insertElement(new Waiting(q1, 0.0, &producer));
    queue.insertElement(new Waiting(q2, 0.0, &producer));

    Entity* trigger = model->createEntity("RemoveSingleRankTrigger", true);
    remove.DispatchEventProbe(trigger);

    ASSERT_EQ(removedSink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(removedSink.ReceivedEntities().front(), q1);
    EXPECT_EQ(queue.size(), 2u);
    ASSERT_EQ(mainSink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(mainSink.ReceivedEntities().front(), trigger);
}

TEST(SimulatorRuntimeTest, DISABLED_RemoveRangeRemovesOnlyEntitiesInsideConfiguredInterval) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RemoveProbe remove(model, "RemoveRange");
    Queue queue(model, "RemoveRangeQueue");
    CollectorSinkComponentProbe mainSink(model, "RemoveRangeMain");
    CollectorSinkComponentProbe removedSink(model, "RemoveRangeRemoved");
    remove.getConnectionManager()->insert(&mainSink);
    remove.getConnectionManager()->insert(&removedSink);
    remove.setRemoveFromType(Remove::RemoveFromType::QUEUE);
    remove.setRemoveFrom(&queue);
    remove.setRemoveStartRank("1");
    remove.setRemoveEndRank("2");

    CollectorSinkComponentProbe producer(model, "RemoveRangeProducer");
    Entity* q0 = model->createEntity("RemoveRangeQ0", true);
    Entity* q1 = model->createEntity("RemoveRangeQ1", true);
    Entity* q2 = model->createEntity("RemoveRangeQ2", true);
    Entity* q3 = model->createEntity("RemoveRangeQ3", true);
    queue.insertElement(new Waiting(q0, 0.0, &producer));
    queue.insertElement(new Waiting(q1, 0.0, &producer));
    queue.insertElement(new Waiting(q2, 0.0, &producer));
    queue.insertElement(new Waiting(q3, 0.0, &producer));

    Entity* trigger = model->createEntity("RemoveRangeTrigger", true);
    remove.DispatchEventProbe(trigger);

    ASSERT_EQ(removedSink.ReceivedEntities().size(), 2u);
    EXPECT_EQ(removedSink.ReceivedEntities().at(0), q1);
    EXPECT_EQ(removedSink.ReceivedEntities().at(1), q2);
    EXPECT_EQ(queue.size(), 2u);
    EXPECT_EQ(queue.getAtRank(0)->getEntity(), q0);
    EXPECT_EQ(queue.getAtRank(1)->getEntity(), q3);
    ASSERT_EQ(mainSink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(mainSink.ReceivedEntities().front(), trigger);
}

TEST(SimulatorRuntimeTest, RemovePersistenceRoundTripPreservesConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Queue queue(model, "RemovePersistQueue");
    RemoveProbe source(model, "RemovePersistSource");
    source.setRemoveFromType(Remove::RemoveFromType::QUEUE);
    source.setRemoveFrom(&queue);
    source.setRemoveStartRank("3");
    source.setRemoveEndRank("5");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    RemoveProbe loaded(model, "RemovePersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    ASSERT_NE(loaded.getRemoveFrom(), nullptr);
    EXPECT_EQ(loaded.getRemoveFromType(), Remove::RemoveFromType::QUEUE);
    EXPECT_EQ(loaded.getRemoveStartRank(), "3");
    EXPECT_EQ(loaded.getRemoveEndRank(), "5");
    EXPECT_EQ(loaded.getRemoveFrom()->getName(), "RemovePersistQueue");
}

TEST(SimulatorRuntimeTest, RemoveCheckValidatesRankExpressionsAndMinimalQueueConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RemoveProbe invalidStart(model, "RemoveCheckInvalidStart");
    invalidStart.setRemoveFromType(Remove::RemoveFromType::QUEUE);
    invalidStart.setRemoveFrom(new Queue(model, "RemoveCheckInvalidStartQueue"));
    invalidStart.setRemoveStartRank("1+");
    invalidStart.setRemoveEndRank("1");
    std::string invalidStartMessage;
    EXPECT_FALSE(invalidStart.CheckProbe(invalidStartMessage));
    EXPECT_FALSE(invalidStartMessage.empty());

    RemoveProbe invalidEnd(model, "RemoveCheckInvalidEnd");
    invalidEnd.setRemoveFromType(Remove::RemoveFromType::QUEUE);
    invalidEnd.setRemoveFrom(new Queue(model, "RemoveCheckInvalidEndQueue"));
    invalidEnd.setRemoveStartRank("0");
    invalidEnd.setRemoveEndRank("2+");
    std::string invalidEndMessage;
    EXPECT_FALSE(invalidEnd.CheckProbe(invalidEndMessage));
    EXPECT_FALSE(invalidEndMessage.empty());

    RemoveProbe valid(model, "RemoveCheckValid");
    valid.setRemoveFromType(Remove::RemoveFromType::QUEUE);
    valid.setRemoveFrom(new Queue(model, "RemoveCheckValidQueue"));
    valid.setRemoveStartRank("0");
    valid.setRemoveEndRank("0");
    std::string validMessage;
    EXPECT_TRUE(valid.CheckProbe(validMessage)) << validMessage;
}

TEST(SimulatorRuntimeTest, AssignSaveLoadPreservesMultipleAssignmentsWithoutIndexGaps) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    AssignProbe source(model, "AssignPersistSource");
    source.addAssignment(new Assignment("Entity.attrA", "1", true));
    source.addAssignment(new Assignment("Entity.attrB", "2+3", true));
    source.addAssignment(new Assignment("vCounter", "7", false));

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    AssignProbe loaded(model, "AssignPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    ASSERT_EQ(loaded.getAssignments()->size(), 3u);
    auto it = loaded.getAssignments()->list()->begin();
    EXPECT_EQ((*it)->getDestination(), "Entity.attrA");
    EXPECT_EQ((*it)->getExpression(), "1");
    ++it;
    EXPECT_EQ((*it)->getDestination(), "Entity.attrB");
    EXPECT_EQ((*it)->getExpression(), "2+3");
    ++it;
    EXPECT_EQ((*it)->getDestination(), "vCounter");
    EXPECT_EQ((*it)->getExpression(), "7");
    EXPECT_FALSE((*it)->isAttributeNotVariable());
}

TEST(SimulatorRuntimeTest, AssignmentConstructorInitializesTypeConsistently) {
    Assignment asAttribute("Entity.attrCtor", "1", true);
    EXPECT_TRUE(asAttribute.isAttributeNotVariable());
    EXPECT_EQ(asAttribute.getTypeDC(), Util::TypeOf<Attribute>());

    Assignment asVariable("varCtor", "2", false);
    EXPECT_FALSE(asVariable.isAttributeNotVariable());
    EXPECT_EQ(asVariable.getTypeDC(), Util::TypeOf<Variable>());
}

TEST(SimulatorRuntimeTest, AssignmentSetterUpdatesTypeConsistently) {
    Assignment assignment("Entity.attrSetter", "1", true);
    EXPECT_EQ(assignment.getTypeDC(), Util::TypeOf<Attribute>());

    assignment.setAttributeNotVariable(false);
    EXPECT_FALSE(assignment.isAttributeNotVariable());
    EXPECT_EQ(assignment.getTypeDC(), Util::TypeOf<Variable>());

    assignment.setAttributeNotVariable(true);
    EXPECT_TRUE(assignment.isAttributeNotVariable());
    EXPECT_EQ(assignment.getTypeDC(), Util::TypeOf<Attribute>());
}

TEST(SimulatorRuntimeTest, AssignmentBooleanControlAcceptsTextAndNumericValuesWithoutLosingState) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    Assignment assignment(model, "Entity.boolDestination", "1", true);
    GenesysKernel::SimulationControl* destinationType = nullptr;
    for (GenesysKernel::SimulationControl* control : *assignment.getSimulationControls()->list()) {
        if (control->getName() == "DestinationIsAttribute") destinationType = control;
    }
    ASSERT_NE(destinationType, nullptr);
    for (const auto& [text, expected] : std::vector<std::pair<std::string, bool>>{
             {"false", false}, {"true", true}, {"0", false}, {"1", true},
             {" false ", false}, {" true ", true}}) {
        destinationType->setValue(text);
        EXPECT_EQ(assignment.isAttributeNotVariable(), expected);
        EXPECT_EQ(assignment.getTypeDC(), expected ? Util::TypeOf<Attribute>() : Util::TypeOf<Variable>());
    }
    for (const auto& invalid : {"", "maybe", "2", "true trailing"}) {
        EXPECT_THROW(destinationType->setValue(invalid), std::invalid_argument);
        EXPECT_TRUE(assignment.isAttributeNotVariable());
    }
}

TEST(SimulatorRuntimeTest, AssignmentSaveLoadRoundTripPreservesDestinationExpressionAndType) {
    Assignment source("Entity.attrRoundTrip", "3+4", true);
    source.setAttributeNotVariable(false);
    source.setDestination("varRoundTrip");
    source.setExpression("5*6");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.saveInstance(&fields, 0, true);

    Assignment loaded("placeholder", "0", true);
    ASSERT_TRUE(loaded.loadInstance(&fields, 0));
    EXPECT_EQ(loaded.getDestination(), "varRoundTrip");
    EXPECT_EQ(loaded.getExpression(), "5*6");
    EXPECT_FALSE(loaded.isAttributeNotVariable());
    EXPECT_EQ(loaded.getTypeDC(), Util::TypeOf<Variable>());
}

TEST(SimulatorRuntimeTest, AssignmentPropertiesContainerLifecycleWithModelConstructorIsSafe) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* assignment = new Assignment(model, "Entity.attrProps", "1", true);
    auto* properties = assignment->getSimulationControls();
    ASSERT_NE(properties, nullptr);
    EXPECT_EQ(properties->size(), 3u);

    delete assignment;
    SUCCEED();
}

TEST(SimulatorRuntimeTest, AssignListEditorCreationExposesAssignmentChildProperties) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    AssignProbe assign(model, "AssignListEditorCreation");

    GenesysKernel::SimulationControl* assignmentsControl = nullptr;
    for (GenesysKernel::SimulationControl* control : *assign.getSimulationControls()->list()) {
        if (control->getName() == "Assignments") {
            assignmentsControl = control;
            break;
        }
    }

    ASSERT_NE(assignmentsControl, nullptr);
    ASSERT_TRUE(assignmentsControl->supportsNewListElementCreation());
    ASSERT_TRUE(assignmentsControl->createNewListElement());
    ASSERT_EQ(assign.getAssignments()->size(), 1u);

    List<GenesysKernel::SimulationControl*>* childControls = assignmentsControl->getEditableChildSimulationControls(0);
    ASSERT_NE(childControls, nullptr);
    EXPECT_EQ(childControls->size(), 3u);

    std::vector<std::string> childNames;
    for (GenesysKernel::SimulationControl* child : *childControls->list()) {
        childNames.push_back(child->getName());
    }

    EXPECT_NE(std::find(childNames.begin(), childNames.end(), "Destination"), childNames.end());
    EXPECT_NE(std::find(childNames.begin(), childNames.end(), "Expression"), childNames.end());
    EXPECT_NE(std::find(childNames.begin(), childNames.end(), "DestinationIsAttribute"), childNames.end());
}

TEST(SimulatorRuntimeTest, AssignAddAssignmentMaterializesChildPropertiesForSimpleAssignment) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    AssignProbe assign(model, "AssignMaterializesSimpleAssignment");
    assign.addAssignment(new Assignment("Entity.attrFromCode", "42", true));

    ASSERT_EQ(assign.getAssignments()->size(), 1u);
    Assignment* assignment = assign.getAssignments()->front();
    ASSERT_NE(assignment, nullptr);
    ASSERT_NE(assignment->getSimulationControls(), nullptr);
    EXPECT_EQ(assignment->getSimulationControls()->size(), 3u);
}

TEST(SimulatorRuntimeTest, AssignDirectListInsertMaterializesChildPropertiesOnDemand) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    AssignProbe assign(model, "AssignDirectInsertMaterializes");
    assign.getAssignments()->insert(new Assignment("Entity.attrDirectInsert", "99", true));

    GenesysKernel::SimulationControl* assignmentsControl = nullptr;
    for (GenesysKernel::SimulationControl* control : *assign.getSimulationControls()->list()) {
        if (control->getName() == "Assignments") {
            assignmentsControl = control;
            break;
        }
    }

    ASSERT_NE(assignmentsControl, nullptr);

    List<GenesysKernel::SimulationControl*>* childControls = assignmentsControl->getEditableChildSimulationControls(0);
    ASSERT_NE(childControls, nullptr);
    EXPECT_EQ(childControls->size(), 3u);

    List<GenesysKernel::SimulationControl*>* childControlsSecondLookup = assignmentsControl->getEditableChildSimulationControls(0);
    ASSERT_NE(childControlsSecondLookup, nullptr);
    EXPECT_EQ(childControlsSecondLookup->size(), 3u);
}

TEST(SimulatorRuntimeTest, AssignmentSimpleConstructorWithoutModelKeepsCoherentState) {
    Assignment assignment("varSimpleCtor", "9", false);
    EXPECT_EQ(assignment.getDestination(), "varSimpleCtor");
    EXPECT_EQ(assignment.getExpression(), "9");
    EXPECT_FALSE(assignment.isAttributeNotVariable());
    EXPECT_EQ(assignment.getTypeDC(), Util::TypeOf<Variable>());
}

TEST(SimulatorRuntimeTest, AssignCheckFailsForInvalidExpression) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    new Attribute(model, "Entity.attrBadExpr");
    AssignProbe assign(model, "AssignCheckInvalidExpression");
    assign.addAssignment(new Assignment("Entity.attrBadExpr", "1+", true));

    std::string errorMessage;
    EXPECT_FALSE(assign.CheckProbe(errorMessage));
    EXPECT_FALSE(errorMessage.empty());
}

TEST(SimulatorRuntimeTest, AssignCreateInternalAndAttachedDataReconcilesChangesWithoutResidualKeys) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    new Attribute(model, "Entity.attrFirst");
    new Variable(model, "varSecond");
    new Attribute(model, "Entity.attrThird");

    AssignProbe assign(model, "AssignAttachedReconcile");
    Assignment* first = new Assignment("Entity.attrFirst", "1", true);
    Assignment* second = new Assignment("varSecond", "2", false);
    assign.addAssignment(first);
    assign.addAssignment(second);
    assign.CreateInternalAndAttachedDataProbe();

    auto* attachedFirst = assign.getAttachedData();
    EXPECT_NE(attachedFirst->find("Attribute_Entity.attrFirst"), attachedFirst->end());
    EXPECT_NE(attachedFirst->find("Variable_varSecond"), attachedFirst->end());

    assign.removeAssignment(first);
    assign.removeAssignment(second);
    assign.addAssignment(new Assignment("Entity.attrThird", "3", true));
    assign.CreateInternalAndAttachedDataProbe();

    auto* attachedSecond = assign.getAttachedData();
    EXPECT_EQ(attachedSecond->find("Attribute_Entity.attrFirst"), attachedSecond->end());
    EXPECT_EQ(attachedSecond->find("Variable_varSecond"), attachedSecond->end());
    EXPECT_NE(attachedSecond->find("Attribute_Entity.attrThird"), attachedSecond->end());
}

TEST(SimulatorRuntimeTest, AssignCheckAcceptsIndexedAttributeDestinationWhenBaseAttributeExists) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    new Attribute(model, "Entity.attrIndexed");
    AssignProbe assign(model, "AssignIndexedDestination");
    assign.addAssignment(new Assignment("Entity.attrIndexed[2]", "5", true));

    std::string errorMessage;
    EXPECT_TRUE(assign.CheckProbe(errorMessage)) << errorMessage;
}

TEST(SimulatorRuntimeTest, AssignCreateInternalAndAttachedDataCreatesMissingDestinationData) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    AssignProbe assign(model, "AssignCreatesMissingDestinations");
    assign.addAssignment(new Assignment("Entity.attrCreatedFromAssign[4,6]", "5", true));
    assign.addAssignment(new Assignment("varCreatedFromAssign[2]", "7", false));

    ASSERT_NE(model->getDataManager()->getDataDefinition(Util::TypeOf<Attribute>(), "Entity.attrCreatedFromAssign"), nullptr);
    ASSERT_NE(model->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), "varCreatedFromAssign"), nullptr);

    auto* attached = assign.getAttachedData();
    EXPECT_NE(attached->find("Attribute_Entity.attrCreatedFromAssign"), attached->end());
    EXPECT_NE(attached->find("Variable_varCreatedFromAssign"), attached->end());
}

TEST(SimulatorRuntimeTest, AssignGuiDestinationEditCreatesAndAttachesDestinationData) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    AssignProbe assign(model, "AssignGuiEditCreatesDestination");

    GenesysKernel::SimulationControl* assignmentsControl = nullptr;
    for (GenesysKernel::SimulationControl* control : *assign.getSimulationControls()->list()) {
        if (control->getName() == "Assignments") {
            assignmentsControl = control;
            break;
        }
    }

    ASSERT_NE(assignmentsControl, nullptr);
    ASSERT_TRUE(assignmentsControl->createNewListElement());

    List<GenesysKernel::SimulationControl*>* childControls = assignmentsControl->getEditableChildSimulationControls(0);
    ASSERT_NE(childControls, nullptr);

    GenesysKernel::SimulationControl* destinationControl = nullptr;
    GenesysKernel::SimulationControl* attributeNotVariableControl = nullptr;
    for (GenesysKernel::SimulationControl* child : *childControls->list()) {
        if (child->getName() == "Destination") {
            destinationControl = child;
        } else if (child->getName() == "DestinationIsAttribute") {
            attributeNotVariableControl = child;
        }
    }

    ASSERT_NE(destinationControl, nullptr);
    ASSERT_NE(attributeNotVariableControl, nullptr);

    attributeNotVariableControl->setValue("0");
    destinationControl->setValue("varGuiCreated[3,4]");

    ASSERT_NE(model->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), "varGuiCreated"), nullptr);
    auto* attached = assign.getAttachedData();
    EXPECT_NE(attached->find("Variable_varGuiCreated"), attached->end());
}

TEST(SimulatorRuntimeTest, AssignDispatchWritesIndexedAttributeAndVariableValues) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    new Attribute(model, "Entity.attrIndexedDispatch");
    auto* variable = new Variable(model, "varIndexedDispatch");
    AssignProbe assign(model, "AssignIndexedDispatch");
    auto* sink = new Dispose(model, "AssignIndexedDispatchSink");
    assign.connectTo(sink);

    assign.addAssignment(new Assignment("Entity.attrIndexedDispatch[4,6]", "11", true));
    assign.addAssignment(new Assignment("varIndexedDispatch[2,3]", "22", false));

    Entity* entity = model->createEntity("AssignIndexedDispatchEntity", true);
    ASSERT_NE(entity, nullptr);

    assign.DispatchEventProbe(entity);

    EXPECT_DOUBLE_EQ(entity->getAttributeValue("Entity.attrIndexedDispatch", "4,6"), 11.0);
    EXPECT_DOUBLE_EQ(entity->getAttributeValue("Entity.attrIndexedDispatch", ""), 0.0);
    EXPECT_DOUBLE_EQ(variable->getValue("2,3"), 22.0);
    EXPECT_DOUBLE_EQ(variable->getValue(""), 0.0);
}

TEST(SimulatorRuntimeTest, AssignDiscExpressionWritesValidAttributeAndVariableValues) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);
    new Attribute(model, "Entity.discAttribute");
    auto* variable = new Variable(model, "discVariable");
    AssignProbe assign(model, "AssignDisc");
    assign.connectTo(new Dispose(model, "AssignDiscSink"));
    assign.addAssignment(new Assignment("Entity.discAttribute", "DISC(0.6,1,1,2)", true));
    assign.addAssignment(new Assignment("discVariable", "DISC(1,5)", false));
    Entity* entity = model->createEntity("AssignDiscEntity", true);
    ASSERT_NE(entity, nullptr);
    assign.DispatchEventProbe(entity);
    const double attribute = entity->getAttributeValue("Entity.discAttribute");
    EXPECT_TRUE(attribute == 1.0 || attribute == 2.0);
    EXPECT_DOUBLE_EQ(variable->getValue(), 5.0);
}

TEST(SimulatorRuntimeTest, CreateCheckFailsForAmbiguousTimeBetweenConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Schedule schedule(model, "CreateCheckAmbiguousSchedule");
    schedule.getSchedulableItems()->insert(new SchedulableItem("1", 1.0, SchedulableItem::Rule::IGNORE));

    CreateProbe create(model, "CreateCheckAmbiguous");
    create.setTimeBetweenCreationsExpression("1", Util::TimeUnit::second);
    create.setTimeBetweenCreationsSchedule(&schedule);

    std::string errorMessage;
    EXPECT_FALSE(create.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("exactly one time-between-creations source"), std::string::npos);
}

TEST(SimulatorRuntimeTest, CreateCheckPassesForMinimalValidExpressionConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CreateProbe create(model, "CreateCheckValidExpression");
    create.setTimeBetweenCreationsFormula(nullptr);
    create.setTimeBetweenCreationsSchedule(nullptr);
    create.setTimeBetweenCreationsExpression("1", Util::TimeUnit::second);
    create.CreateInternalAndAttachedDataProbe(); // ensure default entity type attachment exists before check

    std::string errorMessage;
    EXPECT_TRUE(create.CheckProbe(errorMessage)) << errorMessage;
}

TEST(SimulatorRuntimeTest, CreateInternalCounterFollowsReportStatisticsToggleIdempotently) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CreateProbe create(model, "CreateStatisticsToggle");
    create.setReportStatistics(true);
    create.CreateInternalAndAttachedDataProbe();
    ASSERT_NE(create.NumberOutProbe(), nullptr);
    Counter* firstCounter = create.NumberOutProbe();

    create.CreateInternalAndAttachedDataProbe();
    EXPECT_EQ(create.NumberOutProbe(), firstCounter);

    create.setReportStatistics(false);
    create.CreateInternalAndAttachedDataProbe();
    EXPECT_EQ(create.NumberOutProbe(), nullptr);

    create.setReportStatistics(true);
    create.CreateInternalAndAttachedDataProbe();
    EXPECT_NE(create.NumberOutProbe(), nullptr);
    EXPECT_EQ(create.getInternalData()->find("CountNumberOut") != create.getInternalData()->end(), true);
}

TEST(SimulatorRuntimeTest, CreateSaveLoadRoundTripPreservesBasicConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CreateProbe source(model, "CreatePersistSource");
    source.setEntitiesPerCreation(3);
    source.setFirstCreation(4.5);
    source.setMaxCreations("12");
    source.setTimeBetweenCreationsExpression("2", Util::TimeUnit::minute);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    CreateProbe loaded(model, "CreatePersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getEntitiesPerCreation(), 3u);
    EXPECT_DOUBLE_EQ(loaded.getFirstCreation(), 4.5);
    EXPECT_EQ(loaded.getMaxCreations(), "12");
    EXPECT_EQ(loaded.getTimeBetweenCreationsExpression(), "2");
    EXPECT_EQ(loaded.getTimeUnit(), Util::TimeUnit::minute);
}

TEST(SimulatorRuntimeTest, WritePersistenceRoundTripPreservesAllTextElementsInOrder) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    WriteProbe source(model, "WritePersistSource");
    source.setWriteToType(Write::WriteToType::FILE);
    source.setFilename("write_persist_roundtrip.txt");
    source.insertText({"alpha", "@1+2", "omega"});

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord saved(persistence);
    source.SaveInstanceProbe(&saved, true);

    WriteProbe loaded(model, "WritePersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&saved));

    FakeModelPersistenceRuntime persistenceAfterLoad;
    GenesysKernel::PersistenceRecord loadedSaved(persistenceAfterLoad);
    loaded.SaveInstanceProbe(&loadedSaved, true);

    const unsigned int writesCount = loadedSaved.loadField("writes", 0u);
    ASSERT_EQ(writesCount, 4u);
    EXPECT_EQ(loadedSaved.loadField("write[0]", std::string("")), "alpha");
    EXPECT_EQ(loadedSaved.loadField("write[1]", std::string("")), "@1+2");
    EXPECT_EQ(loadedSaved.loadField("write[2]", std::string("")), "omega");
    EXPECT_EQ(loadedSaved.loadField("write[3]", std::string("")), "\n");
}

TEST(SimulatorRuntimeTest, WriteCheckFailsForInvalidEmbeddedExpression) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    WriteProbe write(model, "WriteCheckInvalidExpression");
    write.setWriteToType(Write::WriteToType::SCREEN);
    write.insertText({"@1+"});

    std::string errorMessage;
    EXPECT_FALSE(write.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("writeExpression"), std::string::npos);
}

TEST(SimulatorRuntimeTest, WriteCheckPassesForValidEmbeddedExpressionAndConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    WriteProbe write(model, "WriteCheckValidExpression");
    write.setWriteToType(Write::WriteToType::FILE);
    write.setFilename("write_check_valid.txt");
    write.insertText({"result=", "@1+2"});

    std::string errorMessage;
    EXPECT_TRUE(write.CheckProbe(errorMessage)) << errorMessage;
}

TEST(SimulatorRuntimeTest, WriteInsertTextHandlesEdgeCasesWithoutBreakingAppendSemantics) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    WriteProbe emptyList(model, "WriteInsertEmptyList");
    emptyList.insertText({});
    FakeModelPersistenceRuntime persistenceEmpty;
    GenesysKernel::PersistenceRecord savedEmpty(persistenceEmpty);
    emptyList.SaveInstanceProbe(&savedEmpty, true);
    EXPECT_EQ(savedEmpty.loadField("writes", 0u), 0u);

    WriteProbe plainText(model, "WriteInsertPlainText");
    plainText.insertText({"plain"});
    FakeModelPersistenceRuntime persistencePlain;
    GenesysKernel::PersistenceRecord savedPlain(persistencePlain);
    plainText.SaveInstanceProbe(&savedPlain, true);
    ASSERT_EQ(savedPlain.loadField("writes", 0u), 2u);
    EXPECT_EQ(savedPlain.loadField("write[0]", std::string("")), "plain");
    EXPECT_EQ(savedPlain.loadField("write[1]", std::string("")), "\n");

    WriteProbe emptyString(model, "WriteInsertEmptyString");
    emptyString.insertText({""});
    FakeModelPersistenceRuntime persistenceEmptyString;
    GenesysKernel::PersistenceRecord savedEmptyString(persistenceEmptyString);
    emptyString.SaveInstanceProbe(&savedEmptyString, true);
    ASSERT_EQ(savedEmptyString.loadField("writes", 0u), 2u);
    EXPECT_EQ(savedEmptyString.loadField("write[0]", std::string("default")), "");
    EXPECT_EQ(savedEmptyString.loadField("write[1]", std::string("default")), "\n");
}

TEST(SimulatorRuntimeTest, WritePersistenceRoundTripPreservesWriteToTypeAndFilename) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    WriteProbe source(model, "WritePersistFieldsSource");
    source.setWriteToType(Write::WriteToType::FILE);
    source.setFilename("write_fields_roundtrip.txt");
    source.insertText({"payload"});

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord saved(persistence);
    source.SaveInstanceProbe(&saved, true);

    WriteProbe loaded(model, "WritePersistFieldsLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&saved));
    EXPECT_EQ(loaded.writeToType(), Write::WriteToType::FILE);
    EXPECT_EQ(loaded.filename(), "write_fields_roundtrip.txt");
}

TEST(SimulatorRuntimeTest, CppCompilerDefaultsExposeMainConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CppCompilerProbe compiler(model, "CppCompilerDefaults");
    EXPECT_EQ(compiler.getSourceFilename(), "");
    EXPECT_EQ(compiler.getOutputFilename(), "");
    EXPECT_EQ(compiler.getCompilerCommand(), "g++");
    EXPECT_EQ(compiler.getOutputDir(), ".temp/");
    EXPECT_EQ(compiler.getTempDir(), ".temp/");
    EXPECT_FALSE(compiler.IsLibraryLoaded());
}

TEST(SimulatorRuntimeTest, CppCompilerSettersAndGettersPreserveValues) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CppCompilerProbe compiler(model, "CppCompilerSetGet");
    compiler.setSourceFilename("my_model.cpp");
    compiler.setOutputFilename("my_model.so");
    compiler.setCompilerCommand("clang++");
    compiler.setOutputDir("out");
    compiler.setTempDir("tmp");

    EXPECT_EQ(compiler.getSourceFilename(), "my_model.cpp");
    EXPECT_EQ(compiler.getOutputFilename(), "my_model.so");
    EXPECT_EQ(compiler.getCompilerCommand(), "clang++");
    EXPECT_EQ(compiler.getOutputDir(), "out");
    EXPECT_EQ(compiler.getTempDir(), "tmp");
}

TEST(SimulatorRuntimeTest, CppCompilerCheckRejectsEmptyRequiredFields) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CppCompilerProbe compiler(model, "CppCompilerCheckInvalid");
    compiler.setCompilerCommand("");
    compiler.setSourceFilename("");
    compiler.setOutputFilename("");

    std::string errorMessage;
    EXPECT_FALSE(compiler.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("CompilerCommand must not be empty"), std::string::npos);
    EXPECT_NE(errorMessage.find("SourceFilename must not be empty"), std::string::npos);
    EXPECT_NE(errorMessage.find("OutputFilename must not be empty"), std::string::npos);
}

TEST(SimulatorRuntimeTest, CppCompilerCheckAcceptsMinimalValidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CppCompilerProbe compiler(model, "CppCompilerCheckValid");
    compiler.setCompilerCommand("g++");
    compiler.setSourceFilename("main.cpp");
    compiler.setOutputFilename("main.out");

    std::string errorMessage;
    EXPECT_TRUE(compiler.CheckProbe(errorMessage)) << errorMessage;
}

TEST(SimulatorRuntimeTest, CppCompilerShowIncludesMainObservabilityFields) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CppCompilerProbe compiler(model, "CppCompilerShow");
    compiler.setSourceFilename("input.cpp");
    compiler.setOutputFilename("output.so");
    compiler.setCompilerCommand("clang++");
    compiler.setOutputDir("out");
    compiler.setTempDir("tmp");
    // A persisted flag must not claim a handle is loaded when dlopen failed.
    compiler.setLibraryLoaded(true);

    const std::string shown = compiler.show();
    EXPECT_NE(shown.find("sourceFilename=\"input.cpp\""), std::string::npos);
    EXPECT_NE(shown.find("outputFilename=\"output.so\""), std::string::npos);
    EXPECT_NE(shown.find("compilerCommand=\"clang++\""), std::string::npos);
    EXPECT_NE(shown.find("outputDir=\"out\""), std::string::npos);
    EXPECT_NE(shown.find("tempDir=\"tmp\""), std::string::npos);
    EXPECT_NE(shown.find("libraryLoaded=false"), std::string::npos);
}

TEST(SimulatorRuntimeTest, CppCompilerPersistenceRoundTripPreservesMainFields) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CppCompilerProbe source(model, "CppCompilerPersistSource");
    source.setSourceFilename("persist.cpp");
    source.setOutputFilename("persist.so");
    source.setCompilerCommand("clang++");
    source.setOutputDir("persist-out");
    source.setTempDir("persist-tmp");
    source.setLibraryLoaded(true); // No artifact exists, so the runtime state stays false.

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);
    // Old models may persist this UI flag, but no dlopen handle survives reload.
    fields.saveField("libraryLoaded", true, false, true);

    CppCompilerProbe loaded(model, "CppCompilerPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getSourceFilename(), "persist.cpp");
    EXPECT_EQ(loaded.getOutputFilename(), "persist.so");
    EXPECT_EQ(loaded.getCompilerCommand(), "clang++");
    EXPECT_EQ(loaded.getOutputDir(), "persist-out");
    EXPECT_EQ(loaded.getTempDir(), "persist-tmp");
    EXPECT_FALSE(loaded.IsLibraryLoaded());
}

TEST(SimulatorRuntimeTest, CppCompilerInvokeCompilerSeparatesStdoutAndStderrLogs) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    const std::string base = Util::RunningPath() + Util::DirSeparator() + "cppcompiler_runtime";
    const std::string outputDir = base + "_out";
    const std::string tempDir = base + "_tmp";
    ::mkdir(outputDir.c_str(), 0755);
    ::mkdir(tempDir.c_str(), 0755);

    CppCompilerProbe compiler(model, "CppCompilerInvoke");
    compiler.setOutputDir(outputDir);
    compiler.setTempDir(tempDir);
    const std::string outputPath = outputDir + Util::DirSeparator() + "invoke_result.bin";
    compiler.setOutputFilename(outputPath);
    const std::vector<std::string> command = {
        "/usr/bin/python3", "-c",
        "import pathlib,sys; print('STDOUT_LINE'); print('STDERR_LINE', file=sys.stderr); pathlib.Path(sys.argv[1]).touch()",
        outputPath
    };
    CppCompiler::CompilationResult result = compiler.InvokeCompilerProbe(command, outputPath);

    EXPECT_TRUE(result.success);
    EXPECT_NE(result.compilationStdOutput.find("STDOUT_LINE"), std::string::npos);
    EXPECT_EQ(result.compilationStdOutput.find("STDERR_LINE"), std::string::npos);
    EXPECT_NE(result.compilationErrOutput.find("STDERR_LINE"), std::string::npos);
    EXPECT_EQ(result.compilationErrOutput.find("STDOUT_LINE"), std::string::npos);
    EXPECT_EQ(result.destinationPath, outputPath);

    Util::FileDelete(outputPath);
    ::rmdir(outputDir.c_str());
    ::rmdir(tempDir.c_str());
}

TEST(SimulatorRuntimeTest, CppCompilerUnloadLibraryIsSafeWhenNoLibraryIsLoaded) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CppCompilerProbe compiler(model, "CppCompilerUnload");
    EXPECT_FALSE(compiler.IsLibraryLoaded());
    EXPECT_TRUE(compiler.unloadLibrary());
    EXPECT_FALSE(compiler.IsLibraryLoaded());
}

TEST(SimulatorRuntimeTest, CppCompilerUnloadLibraryNormalizesStateWhenFlagSetWithoutHandle) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    CppCompilerProbe compiler(model, "CppCompilerUnloadInconsistent");
    compiler.setLibraryLoaded(true);
    EXPECT_TRUE(compiler.unloadLibrary());
    EXPECT_FALSE(compiler.IsLibraryLoaded());
    EXPECT_EQ(compiler.getDynamicLibraryHandler(), nullptr);
}

TEST(SimulatorRuntimeTest, SPICERunnerDefaultsExposeOperationalConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SPICERunnerProbe runner(model, "SPICERunnerDefaults");
    EXPECT_EQ(runner.getRunnerCommand(), "ngspice");
    EXPECT_EQ(runner.getModelsPath(), "./");
    EXPECT_EQ(runner.getWorkingInputFilename(), "input.cir");
    EXPECT_EQ(runner.getWorkingOutputFilename(), "output");
    EXPECT_EQ(runner.getWorkingDirectory(), "");
}

TEST(SimulatorRuntimeTest, SPICERunnerSettersAndGettersPreserveMainFields) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SPICERunnerProbe runner(model, "SPICERunnerSetGet");
    runner.setRunnerCommand("xyce");
    runner.setModelsPath("models/");
    runner.setWorkingInputFilename("custom_input.cir");
    runner.setWorkingOutputFilename("custom_output.log");
    runner.setWorkingDirectory("workdir");

    EXPECT_EQ(runner.getRunnerCommand(), "xyce");
    EXPECT_EQ(runner.getModelsPath(), "models/");
    EXPECT_EQ(runner.getWorkingInputFilename(), "custom_input.cir");
    EXPECT_EQ(runner.getWorkingOutputFilename(), "custom_output.log");
    EXPECT_EQ(runner.getWorkingDirectory(), "workdir");
}

TEST(SimulatorRuntimeTest, SPICERunnerCheckRejectsInvalidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SPICERunnerProbe runner(model, "SPICERunnerCheckInvalid");
    runner.setRunnerCommand("");
    runner.setWorkingInputFilename("");
    runner.setWorkingOutputFilename("");
    std::string instance = "R1 a b 1k";
    runner.SendComponent(&instance, "", "nmosp");
    runner.setModelsPath("");

    std::string errorMessage;
    EXPECT_FALSE(runner.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("RunnerCommand must not be empty"), std::string::npos);
    EXPECT_NE(errorMessage.find("WorkingInputFilename must not be empty"), std::string::npos);
    EXPECT_NE(errorMessage.find("WorkingOutputFilename must not be empty"), std::string::npos);
    EXPECT_NE(errorMessage.find("ModelsPath must not be empty"), std::string::npos);
}

TEST(SimulatorRuntimeTest, SPICERunnerCheckAcceptsMinimalValidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SPICERunnerProbe runner(model, "SPICERunnerCheckValid");
    runner.setRunnerCommand("ngspice");
    runner.setWorkingInputFilename("input_valid.cir");
    runner.setWorkingOutputFilename("output_valid.log");

    std::string errorMessage;
    EXPECT_TRUE(runner.CheckProbe(errorMessage)) << errorMessage;
}

TEST(SimulatorRuntimeTest, SPICERunnerShowIncludesOperationalObservability) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SPICERunnerProbe runner(model, "SPICERunnerShow");
    runner.setRunnerCommand("xyce");
    runner.setModelsPath("models/");
    runner.setWorkingInputFilename("show_input.cir");
    runner.setWorkingOutputFilename("show_output.log");
    std::string instance = "Rshow in out 1k";
    runner.SendComponent(&instance);
    runner.PlotV("out");
    runner.MeasurePeak("p1", "max", "v", "out", 0.0f, 1.0f);

    const std::string shown = runner.show();
    EXPECT_NE(shown.find("runnerCommand=\"xyce\""), std::string::npos);
    EXPECT_NE(shown.find("modelsPath=\"models/\""), std::string::npos);
    EXPECT_NE(shown.find("workingInputFilename=\"show_input.cir\""), std::string::npos);
    EXPECT_NE(shown.find("workingOutputFilename=\"show_output.log\""), std::string::npos);
    EXPECT_NE(shown.find("instances=1"), std::string::npos);
    EXPECT_NE(shown.find("plots=1"), std::string::npos);
    EXPECT_NE(shown.find("measures=1"), std::string::npos);
}

TEST(SimulatorRuntimeTest, SPICERunnerPersistenceRoundTripPreservesOperationalFields) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SPICERunnerProbe source(model, "SPICERunnerPersistSource");
    source.setRunnerCommand("xyce");
    source.setModelsPath("persist_models/");
    source.setWorkingInputFilename("persist_input.cir");
    source.setWorkingOutputFilename("persist_output.log");
    source.setWorkingDirectory("persist_workdir");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    SPICERunnerProbe loaded(model, "SPICERunnerPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getRunnerCommand(), "xyce");
    EXPECT_EQ(loaded.getModelsPath(), "persist_models/");
    EXPECT_EQ(loaded.getWorkingInputFilename(), "persist_input.cir");
    EXPECT_EQ(loaded.getWorkingOutputFilename(), "persist_output.log");
    EXPECT_EQ(loaded.getWorkingDirectory(), "persist_workdir");
}

TEST(SimulatorRuntimeTest, SPICERunnerCompileSpiceFileStillBuildsExpectedNetlistSegments) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    SPICERunnerProbe runner(model, "SPICERunnerCompile");
    runner.setModelsPath("my_models/");
    std::string instance = "R1 in out 1k";
    runner.SendComponent(&instance, ".subckt my_sub in out\nRsub in out 2k\n.ends", "my_model");
    runner.ConfigSim(1.0, 0.1);

    const std::string compiled = runner.CompileSpiceFile();
    EXPECT_NE(compiled.find(".include my_models/my_model.cir"), std::string::npos);
    EXPECT_NE(compiled.find(".subckt my_sub in out"), std::string::npos);
    EXPECT_NE(compiled.find("R1 in out 1k"), std::string::npos);
    EXPECT_NE(compiled.find("tran"), std::string::npos);
    EXPECT_NE(compiled.find(".end"), std::string::npos);
}

TEST(SimulatorRuntimeTest, SPICERunnerRunUsesConfiguredOperationalFilenamesInCommand) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    const std::string workingDir = Util::RunningPath() + Util::DirSeparator() + "spice_runner_runtime";
    ::mkdir(workingDir.c_str(), 0755);

    SPICERunnerProbe runner(model, "SPICERunnerRunCommand");
    runner.setRunnerCommand("true");
    runner.setWorkingDirectory(workingDir);
    runner.setWorkingInputFilename("runtime_input_test.cir");
    runner.setWorkingOutputFilename("runtime_output_test.log");
    runner.Run();

    const std::string command = runner.getLastRunCommand();
    EXPECT_NE(command.find("runtime_input_test.cir"), std::string::npos);
    EXPECT_NE(command.find("runtime_output_test.log"), std::string::npos);
    EXPECT_NE(command.find(" -b -o "), std::string::npos);

    const std::string inputPath = workingDir + Util::DirSeparator() + "runtime_input_test.cir";
    EXPECT_TRUE(Util::FileExists(inputPath));

    Util::FileDelete(inputPath);
    const std::string outputPath = workingDir + Util::DirSeparator() + "runtime_output_test.log";
    Util::FileDelete(outputPath);
    ::rmdir(workingDir.c_str());
}

static void createSimpleBioRunnerNetwork(Model* model, const std::string& networkName) {
    // Keep the network self-contained so the runner can resolve and simulate it deterministically.
    auto* speciesA = new BioSpecies(model, "A");
    speciesA->setInitialAmount(10.0);
    speciesA->setAmount(10.0);

    auto* speciesB = new BioSpecies(model, "B");
    speciesB->setInitialAmount(0.0);
    speciesB->setAmount(0.0);

    auto* rateConstant = new BioParameter(model, "k");
    rateConstant->setValue(0.25);

    auto* reaction = new BioReaction(model, "A_to_B");
    reaction->addReactant("A", 1.0);
    reaction->addProduct("B", 1.0);
    reaction->setRateConstantParameterName("k");

    auto* network = new BioNetwork(model, networkName);
    network->addSpecies("A");
    network->addSpecies("B");
    network->addReaction("A_to_B");
    network->setStartTime(0.0);
    network->setStopTime(1.0);
    network->setStepSize(0.1);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerDefaultsExposeStructuralConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "BioSimulatorDefaults");
    EXPECT_EQ(runner.getBackend(), "RoadRunnerEmbedded");
    EXPECT_EQ(runner.getModelSourceType(), "SBMLString");
    EXPECT_EQ(runner.getModelSource(), "");
    EXPECT_EQ(runner.getCommand(), "");
    EXPECT_EQ(runner.getLastStatus(), "Idle");
    EXPECT_EQ(runner.getLastErrorMessage(), "");
    EXPECT_EQ(runner.getLastResponsePayload(), "");
    EXPECT_EQ(runner.getLastResponseFilename(), "");
    EXPECT_EQ(runner.getTargetBioNetworkName(), "");
    EXPECT_EQ(runner.getWorkingDirectory(), "");
    EXPECT_EQ(runner.getWorkingInputFilename(), "biosim_input.xml");
    EXPECT_EQ(runner.getWorkingOutputFilename(), "biosim_output.json");
    EXPECT_EQ(runner.getEndpointOrLibrary(), "");
    EXPECT_EQ(runner.getTimeoutSeconds(), 30u);
    EXPECT_TRUE(runner.getAutoValidateModel());
    EXPECT_GE(runner.getSimulationControls()->size(), 14u);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerPluginInformationDeclaresLibSBMLDependency) {
    std::unique_ptr<GenesysKernel::PluginInformation> info(BioSimulatorRunner::GetPluginInformation());

    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->getPluginTypename(), Util::TypeOf<BioSimulatorRunner>());
    ASSERT_TRUE(info->hasSystemDependencies());
    ASSERT_NE(info->getSystemDependencies(), nullptr);

    bool foundLibSBML = false;
    for (const SystemDependency& dependency : *info->getSystemDependencies()) {
        if (dependency.getOS() == SystemDependency::OS::Linux && dependency.getName() == "libSBML") {
            foundLibSBML = true;
            EXPECT_EQ(dependency.getInstallCommand(), "sudo apt install libsbml5-dev -y");
            EXPECT_EQ(dependency.getCheckCommand(), "pkg-config --exists libsbml");
        }
    }
    EXPECT_TRUE(foundLibSBML);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerSettersAndGettersPreserveValues) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "BioSimulatorSetGet");
    runner.setBackend("CopasiSEExternal");
    runner.setModelSourceType("SBMLFile");
    runner.setModelSource("model.xml");
    runner.setCommand("simulate(0,10,5)");
    runner.setWorkingDirectory("biosim_work");
    runner.setWorkingInputFilename("custom_input.xml");
    runner.setWorkingOutputFilename("custom_output.json");
    runner.setEndpointOrLibrary("/opt/copasi/CopasiSE");
    runner.setTargetBioNetworkName("NetworkA");
    runner.setTimeoutSeconds(45u);
    runner.setAutoValidateModel(false);

    EXPECT_EQ(runner.getBackend(), "CopasiSEExternal");
    EXPECT_EQ(runner.getModelSourceType(), "SBMLFile");
    EXPECT_EQ(runner.getModelSource(), "model.xml");
    EXPECT_EQ(runner.getCommand(), "simulate(0,10,5)");
    EXPECT_EQ(runner.getWorkingDirectory(), "biosim_work");
    EXPECT_EQ(runner.getWorkingInputFilename(), "custom_input.xml");
    EXPECT_EQ(runner.getWorkingOutputFilename(), "custom_output.json");
    EXPECT_EQ(runner.getEndpointOrLibrary(), "/opt/copasi/CopasiSE");
    EXPECT_EQ(runner.getTargetBioNetworkName(), "NetworkA");
    EXPECT_EQ(runner.getTimeoutSeconds(), 45u);
    EXPECT_FALSE(runner.getAutoValidateModel());
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerCheckRejectsInvalidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe emptyFields(model, "BioSimulatorCheckEmpty");
    emptyFields.setBackend("");
    emptyFields.setModelSourceType("");
    emptyFields.setTimeoutSeconds(0u);
    emptyFields.setWorkingInputFilename("");
    emptyFields.setWorkingOutputFilename("");

    std::string emptyFieldsError;
    EXPECT_FALSE(emptyFields.CheckProbe(emptyFieldsError));
    EXPECT_NE(emptyFieldsError.find("non-empty backend"), std::string::npos);
    EXPECT_NE(emptyFieldsError.find("non-empty modelSourceType"), std::string::npos);
    EXPECT_NE(emptyFieldsError.find("timeoutSeconds greater than zero"), std::string::npos);
    EXPECT_NE(emptyFieldsError.find("non-empty workingInputFilename"), std::string::npos);
    EXPECT_NE(emptyFieldsError.find("non-empty workingOutputFilename"), std::string::npos);

    BioSimulatorRunnerProbe invalidType(model, "BioSimulatorCheckInvalidType");
    invalidType.setModelSourceType("CellMLString");
    std::string invalidTypeError;
    EXPECT_FALSE(invalidType.CheckProbe(invalidTypeError));
    EXPECT_NE(invalidTypeError.find("unsupported modelSourceType"), std::string::npos);

    BioSimulatorRunnerProbe missingFileSource(model, "BioSimulatorCheckMissingFile");
    missingFileSource.setModelSourceType("SBMLFile");
    missingFileSource.setModelSource("");
    std::string missingFileSourceError;
    EXPECT_FALSE(missingFileSource.CheckProbe(missingFileSourceError));
    EXPECT_NE(missingFileSourceError.find("must define modelSource when modelSourceType is SBMLFile"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerCheckAcceptsMinimalValidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "BioSimulatorCheckValid");
    std::string errorMessage;
    EXPECT_TRUE(runner.CheckProbe(errorMessage)) << errorMessage;
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerPersistenceRoundTripPreservesMainFields) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe source(model, "BioSimulatorPersistSource");
    source.setBackend("VCellRest");
    source.setModelSourceType("SBMLFile");
    source.setModelSource("persist_model.xml");
    source.setCommand("steadyState()");
    source.setLastStatus("Completed");
    source.setLastErrorMessage("none");
    source.setLastResponsePayload("{\"ok\":true}");
    source.setLastResponseFilename("persist_response.json");
    source.setWorkingDirectory("persist_workdir");
    source.setWorkingInputFilename("persist_input.xml");
    source.setWorkingOutputFilename("persist_output.json");
    source.setEndpointOrLibrary("https://example.invalid/stub");
    source.setTargetBioNetworkName("PersistedNetwork");
    source.setTimeoutSeconds(75u);
    source.setAutoValidateModel(false);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    BioSimulatorRunnerProbe loaded(model, "BioSimulatorPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getBackend(), "VCellRest");
    EXPECT_EQ(loaded.getModelSourceType(), "SBMLFile");
    EXPECT_EQ(loaded.getModelSource(), "persist_model.xml");
    EXPECT_EQ(loaded.getCommand(), "steadyState()");
    EXPECT_EQ(loaded.getLastStatus(), "Completed");
    EXPECT_EQ(loaded.getLastErrorMessage(), "none");
    EXPECT_EQ(loaded.getLastResponsePayload(), "{\"ok\":true}");
    EXPECT_EQ(loaded.getLastResponseFilename(), "persist_response.json");
    EXPECT_EQ(loaded.getWorkingDirectory(), "persist_workdir");
    EXPECT_EQ(loaded.getWorkingInputFilename(), "persist_input.xml");
    EXPECT_EQ(loaded.getWorkingOutputFilename(), "persist_output.json");
    EXPECT_EQ(loaded.getEndpointOrLibrary(), "https://example.invalid/stub");
    EXPECT_EQ(loaded.getTargetBioNetworkName(), "PersistedNetwork");
    EXPECT_EQ(loaded.getTimeoutSeconds(), 75u);
    EXPECT_FALSE(loaded.getAutoValidateModel());
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerShowIncludesMainObservabilityFields) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "BioSimulatorShow");
    runner.setBackend("CopasiSEExternal");
    runner.setModelSourceType("SBMLFile");
    runner.setCommand("simulate(0,1,2)");
    runner.setLastStatus("Completed");
    runner.setWorkingDirectory("show_work");
    runner.setWorkingInputFilename("show_input.xml");
    runner.setWorkingOutputFilename("show_output.json");
    runner.setEndpointOrLibrary("copasi");
    runner.setTargetBioNetworkName("ShowNetwork");
    runner.setTimeoutSeconds(12u);

    const std::string shown = runner.show();
    EXPECT_NE(shown.find("backend=\"CopasiSEExternal\""), std::string::npos);
    EXPECT_NE(shown.find("modelSourceType=\"SBMLFile\""), std::string::npos);
    EXPECT_NE(shown.find("command=\"simulate(0,1,2)\""), std::string::npos);
    EXPECT_NE(shown.find("lastStatus=\"Completed\""), std::string::npos);
    EXPECT_NE(shown.find("workingDirectory=\"show_work\""), std::string::npos);
    EXPECT_NE(shown.find("workingInputFilename=\"show_input.xml\""), std::string::npos);
    EXPECT_NE(shown.find("workingOutputFilename=\"show_output.json\""), std::string::npos);
    EXPECT_NE(shown.find("endpointOrLibrary=\"copasi\""), std::string::npos);
    EXPECT_NE(shown.find("targetBioNetworkName=\"ShowNetwork\""), std::string::npos);
    EXPECT_NE(shown.find("timeoutSeconds=12"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerUnknownCommandFailsPredictably) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "BioSimulatorUnknownCommand");
    runner.setCommand("unknown()");

    std::string errorMessage;
    EXPECT_FALSE(runner.executeCommand(errorMessage));
    EXPECT_EQ(runner.getLastStatus(), "Failed");
    EXPECT_NE(errorMessage.find("Unknown BioSimulatorRunner command"), std::string::npos);
    EXPECT_EQ(runner.getLastErrorMessage(), errorMessage);
    EXPECT_EQ(runner.getLastResponsePayload(), "");
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerValidateModelWithEmptySourceFailsCoherently) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "BioSimulatorValidateEmpty");
    runner.setCommand("validateModel()");
    runner.setModelSource("");

    std::string errorMessage;
    EXPECT_FALSE(runner.executeCommand(errorMessage));
    EXPECT_EQ(runner.getLastStatus(), "Failed");
    EXPECT_NE(errorMessage.find("requires either a BioNetwork or a non-empty modelSource"), std::string::npos);
    EXPECT_EQ(runner.getLastResponsePayload(), "");
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerValidateModelProducesStubPayload) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "BioSimulatorValidateStub");
    runner.setModelSource("<sbml/>");
    runner.setCommand("validateModel()");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Completed");
    EXPECT_EQ(runner.getLastErrorMessage(), "");
    EXPECT_NE(runner.getLastResponsePayload().find("\"resultType\":\"source_validation\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"modelSourceType\":\"SBMLString\""), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerReportCommandSummarizesStaticNetworkState) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    createSimpleBioRunnerNetwork(model, "RunnerReportStaticNetwork");

    BioSimulatorRunnerProbe runner(model, "BioSimulatorReportStatic");
    runner.setTargetBioNetworkName("RunnerReportStaticNetwork");
    runner.setCommand("report()");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Completed");
    EXPECT_EQ(runner.getLastErrorMessage(), "");
    EXPECT_NE(runner.getLastResponsePayload().find("BioNetwork Analysis Report"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("Species membership"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("Reaction membership"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("Stoichiometry matrix"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("<no simulation result available>"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerReportCommandIncludesDynamicAnalysisAfterSimulation) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    createSimpleBioRunnerNetwork(model, "RunnerReportDynamicNetwork");

    BioSimulatorRunnerProbe runner(model, "BioSimulatorReportDynamic");
    runner.setTargetBioNetworkName("RunnerReportDynamicNetwork");
    runner.setCommand("simulate(0,1,10)");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;

    runner.setCommand("report()");
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Completed");
    EXPECT_NE(runner.getLastResponsePayload().find("Reaction rates"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("Steady-state"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("Sensitivity"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("lastSampleTime"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("samples:"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerReportJsonCommandSummarizesStaticNetworkState) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    createSimpleBioRunnerNetwork(model, "RunnerReportJsonStaticNetwork");

    BioSimulatorRunnerProbe runner(model, "BioSimulatorReportJsonStatic");
    runner.setTargetBioNetworkName("RunnerReportJsonStaticNetwork");
    runner.setCommand("reportJson()");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Completed");
    EXPECT_NE(runner.getLastResponsePayload().find("\"resultType\":\"bio_network_report_json\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"hasSimulationResult\":false"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"speciesCount\":2"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"reactionCount\":1"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"speciesNames\":[\"A\",\"B\"]"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"reactionNames\":[\"A_to_B\"]"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerReportJsonCommandIncludesLastSampleAfterSimulation) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    createSimpleBioRunnerNetwork(model, "RunnerReportJsonDynamicNetwork");

    BioSimulatorRunnerProbe runner(model, "BioSimulatorReportJsonDynamic");
    runner.setTargetBioNetworkName("RunnerReportJsonDynamicNetwork");
    runner.setCommand("simulate(0,1,10)");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;

    runner.setCommand("reportJson()");
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Completed");
    EXPECT_NE(runner.getLastResponsePayload().find("\"hasSimulationResult\":true"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"sampleCount\":"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"lastSample\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"time\":1"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"name\":\"A\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"name\":\"B\""), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerSimulateProducesDeterministicStubPayload) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "BioSimulatorSimulateStub");
    createSimpleBioRunnerNetwork(model, "RunnerNetwork");
    runner.setTargetBioNetworkName("RunnerNetwork");
    runner.setCommand("simulate(0,10,101)");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Completed");
    EXPECT_EQ(runner.getLastResponseFilename(), "biosim_output.json");
    EXPECT_NE(runner.getLastResponsePayload().find("\"resultType\":\"bio_time_course\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"targetBioNetworkName\":\"RunnerNetwork\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"start\":0"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"stop\":10"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"steps\":101"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"sampleCount\":"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerSteadyStateProducesStubPayload) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "BioSimulatorSteadyStateStub");
    createSimpleBioRunnerNetwork(model, "RunnerSteadyStateNetwork");
    runner.setTargetBioNetworkName("RunnerSteadyStateNetwork");
    runner.setCommand("steadyState()");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Completed");
    EXPECT_NE(runner.getLastResponsePayload().find("\"resultType\":\"steady_state\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"targetBioNetworkName\":\"RunnerSteadyStateNetwork\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"steady\":"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerGetValueProducesStubPayload) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "BioSimulatorGetValueStub");
    auto* species = new BioSpecies(model, "S1");
    species->setInitialAmount(7.5);
    species->setAmount(7.5);
    runner.setCommand("getValue(\"S1\")");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Completed");
    EXPECT_NE(runner.getLastResponsePayload().find("\"resultType\":\"value_query\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"definitionType\":\"BioSpecies\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"symbol\":\"S1\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"value\":7.5"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerSetValueProducesStubPayload) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "BioSimulatorSetValueStub");
    auto* species = new BioSpecies(model, "S1");
    species->setInitialAmount(1.0);
    species->setAmount(1.0);
    runner.setCommand("setValue(\"S1\", 2.5)");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Completed");
    EXPECT_NE(runner.getLastResponsePayload().find("\"resultType\":\"value_update\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"definitionType\":\"BioSpecies\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"symbol\":\"S1\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"value\":2.5"), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"updated\":true"), std::string::npos);
    EXPECT_DOUBLE_EQ(species->getAmount(), 2.5);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerResetClearsTransientState) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "BioSimulatorReset");
    runner.setLastStatus("Completed");
    runner.setLastErrorMessage("previous error");
    runner.setLastResponsePayload("{\"previous\":true}");
    runner.setLastResponseFilename("previous.json");
    runner.setCommand("reset()");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Idle");
    EXPECT_EQ(runner.getLastErrorMessage(), "");
    EXPECT_EQ(runner.getLastResponsePayload(), "");
    EXPECT_EQ(runner.getLastResponseFilename(), "");
    EXPECT_EQ(errorMessage, "");
}

TEST(SimulatorRuntimeTest, BioSimulateComponentRunsAssignedBioNetwork) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpecies a(model, "A");
    a.setInitialAmount(10.0);
    a.setAmount(10.0);
    BioSpecies b(model, "B");
    b.setInitialAmount(0.0);
    b.setAmount(0.0);

    BioReaction reaction(model, "A_to_B");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setRateConstant(0.2);

    BioNetwork network(model, "Net");
    network.addSpecies("A");
    network.addSpecies("B");
    network.addReaction("A_to_B");
    network.setStartTime(0.0);
    network.setStopTime(10.0);
    network.setStepSize(0.1);

    BioSimulateProbe component(model, "BioSimulateComp");
    component.setBioNetwork(&network);
    component.setUseNetworkTimeWindow(true);

    std::string checkError;
    ASSERT_TRUE(component.CheckProbe(checkError)) << checkError;

    component.DispatchEventProbe(nullptr);
    EXPECT_TRUE(component.getLastSucceeded());
    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_LT(a.getAmount(), 10.0);
    EXPECT_GT(b.getAmount(), 0.0);
}

TEST(SimulatorRuntimeTest, BioSteadyStateComponentStoresLastCheckOutput) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpecies a(model, "A");
    a.setInitialAmount(5.0);
    a.setAmount(5.0);

    BioReaction noop(model, "Noop");
    noop.addReactant("A", 1.0);
    noop.addProduct("A", 1.0);
    noop.setRateConstant(0.0);

    BioNetwork network(model, "SteadyNet");
    network.addSpecies("A");
    network.addReaction("Noop");
    network.setStartTime(0.0);
    network.setStopTime(1.0);
    network.setStepSize(0.1);

    BioSteadyStateProbe component(model, "BioSteadyComp");
    component.setBioNetwork(&network);
    component.setTolerance(1e-8);
    component.setRunSimulationBeforeCheck(true);

    std::string checkError;
    ASSERT_TRUE(component.CheckProbe(checkError)) << checkError;

    component.DispatchEventProbe(nullptr);
    EXPECT_TRUE(component.getLastSteady());
    EXPECT_NEAR(component.getLastMaxAbsoluteDerivative(), 0.0, 1e-12);
}

TEST(SimulatorRuntimeTest, BioRunnerCommandComponentExecutesRunnerCommand) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSimulatorRunnerProbe runner(model, "Runner");
    runner.setModelSourceType("SBMLString");
    runner.setModelSource("<sbml><model id=\"m\"/></sbml>");

    BioRunnerCommandProbe component(model, "BioRunnerComp");
    component.setRunner(&runner);
    component.setCommand("validateModel()");

    std::string checkError;
    ASSERT_TRUE(component.CheckProbe(checkError)) << checkError;

    component.DispatchEventProbe(nullptr);
    EXPECT_TRUE(component.getLastSucceeded());
    EXPECT_EQ(component.getLastStatus(), "Completed");
    EXPECT_NE(component.getLastMessage().find("\"resultType\":\"source_validation\""), std::string::npos);
}

TEST(SimulatorRuntimeTest, GeneticExpressionStepComponentUpdatesProductSpecies) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe regulator(model, "LacI");
    regulator.setAmount(0.0);
    BioSpeciesProbe product(model, "GFP");
    product.setAmount(0.0);

    GeneticCircuitPartProbe promoter(model, "pLac");
    promoter.setPartType("Promoter");
    promoter.setProductSpeciesName("GFP");
    promoter.setCopyNumber(2.0);
    promoter.setBasalExpressionRate(0.5);
    promoter.setDegradationRate(0.0);

    GeneticRegulationProbe regulation(model, "LacI_represses_pLac");
    regulation.setRegulatorSpeciesName("LacI");
    regulation.setTargetPartName("pLac");
    regulation.setRegulationType("Repression");
    regulation.setHillCoefficient(2.0);
    regulation.setDissociationConstant(1.0);
    regulation.setMaxFoldChange(1.0);
    regulation.setLeakiness(0.0);

    GeneticCircuitProbe circuit(model, "Reporter");
    circuit.addPart("pLac");
    circuit.addRegulation("LacI_represses_pLac");

    GeneticExpressionStepProbe component(model, "ExpressionStep");
    component.setGeneticCircuit(&circuit);
    component.setTimeStep(1.0);
    component.setApplyRegulation(true);

    std::string checkError;
    ASSERT_TRUE(component.CheckProbe(checkError)) << checkError;

    component.DispatchEventProbe(nullptr);
    EXPECT_TRUE(component.getLastSucceeded());
    EXPECT_DOUBLE_EQ(component.getLastTotalExpression(), 1.0);
    EXPECT_DOUBLE_EQ(product.getAmount(), 1.0);
}

TEST(SimulatorRuntimeTest, MetabolicFluxBalanceComponentEvaluatesObjectiveReaction) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe intermediate(model, "B");

    MetabolicReactionProbe source(model, "Source");
    source.addProduct("B", 1.0);
    source.setLowerBound(0.0);
    source.setUpperBound(42.0);

    MetabolicReactionProbe growth(model, "Growth");
    growth.addReactant("B", 1.0);
    growth.setLowerBound(0.0);
    growth.setUpperBound(42.0);

    MetabolicNetworkProbe network(model, "CellNetwork");
    network.addReaction("Source");
    network.addReaction("Growth");
    network.setObjectiveReactionName("Growth");
    network.setObjectiveSense("Maximize");

    MetabolicFluxBalanceProbe component(model, "FluxBalance");
    component.setMetabolicNetwork(&network);

    std::string checkError;
    ASSERT_TRUE(component.CheckProbe(checkError)) << checkError;

    component.DispatchEventProbe(nullptr);
    EXPECT_TRUE(component.getLastSucceeded());
    EXPECT_DOUBLE_EQ(component.getLastObjectiveValue(), 42.0);
    ASSERT_EQ(component.getLastFluxes().size(), 2u);
    EXPECT_DOUBLE_EQ(component.getLastFluxes().at("Source"), 42.0);
    EXPECT_DOUBLE_EQ(component.getLastFluxes().at("Growth"), 42.0);
    EXPECT_NE(component.getLastMessage().find("\"Source\":42"), std::string::npos);
    EXPECT_NE(component.getLastMessage().find("\"Growth\":42"), std::string::npos);
}

TEST(SimulatorRuntimeTest, MetabolicFluxBalanceComponentRespectsSteadyStateConstraints) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe intermediate(model, "B");

    MetabolicReactionProbe uptake(model, "Uptake");
    uptake.addProduct("B", 1.0);
    uptake.setLowerBound(0.0);
    uptake.setUpperBound(5.0);

    MetabolicReactionProbe drain(model, "Drain");
    drain.addReactant("B", 1.0);
    drain.setLowerBound(0.0);
    drain.setUpperBound(100.0);

    MetabolicNetworkProbe network(model, "BalancedNetwork");
    network.addReaction("Uptake");
    network.addReaction("Drain");
    network.setObjectiveReactionName("Drain");
    network.setObjectiveSense("Maximize");

    MetabolicFluxBalanceProbe component(model, "FluxBalanceConstrained");
    component.setMetabolicNetwork(&network);

    std::string checkError;
    ASSERT_TRUE(component.CheckProbe(checkError)) << checkError;

    component.DispatchEventProbe(nullptr);
    EXPECT_TRUE(component.getLastSucceeded());
    EXPECT_DOUBLE_EQ(component.getLastObjectiveValue(), 5.0);
    ASSERT_EQ(component.getLastFluxes().size(), 2u);
    EXPECT_DOUBLE_EQ(component.getLastFluxes().at("Uptake"), 5.0);
    EXPECT_DOUBLE_EQ(component.getLastFluxes().at("Drain"), 5.0);
    EXPECT_NE(component.getLastMessage().find("\"Uptake\":5"), std::string::npos);
    EXPECT_NE(component.getLastMessage().find("\"Drain\":5"), std::string::npos);
}

TEST(SimulatorRuntimeTest, MetabolicStateProjectionBridgesFluxBalanceIntoWholeCellState) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "FluxProjectionEntity");
    auto* create = new Create(model, "FluxProjectionCreate");
    auto* fluxBalance = new MetabolicFluxBalance(model, "FluxBalanceComponent");
    auto* projection = new MetabolicStateProjectionComponent(model, "FluxProjection");
    auto* dispose = new Dispose(model, "FluxProjectionDispose");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(fluxBalance, nullptr);
    ASSERT_NE(projection, nullptr);
    ASSERT_NE(dispose, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("1");
    create->setMaxCreations(1);
    create->connectTo(fluxBalance);
    fluxBalance->connectTo(projection);
    projection->connectTo(dispose);

    auto* atpIntermediate = new BioSpecies(model, "ATP_i");
    ASSERT_NE(atpIntermediate, nullptr);
    atpIntermediate->setInitialAmount(0.0);
    atpIntermediate->setAmount(0.0);

    MetabolicReactionProbe uptake(model, "ATP_Uptake");
    uptake.addProduct("ATP_i", 1.0);
    uptake.setLowerBound(0.0);
    uptake.setUpperBound(4.0);

    MetabolicReactionProbe maintenance(model, "ATP_Maintenance");
    maintenance.addReactant("ATP_i", 1.0);
    maintenance.setLowerBound(1.0);
    maintenance.setUpperBound(1.0);

    MetabolicReactionProbe biomass(model, "BiomassFlux");
    biomass.addReactant("ATP_i", 1.0);
    biomass.setLowerBound(0.0);
    biomass.setUpperBound(100.0);

    MetabolicNetworkProbe network(model, "FluxProjectionNetwork");
    network.addReaction("ATP_Uptake");
    network.addReaction("ATP_Maintenance");
    network.addReaction("BiomassFlux");
    network.setObjectiveReactionName("BiomassFlux");
    network.setObjectiveSense("Maximize");
    network.setCompartment("cytosol");

    auto* state = new WholeCellState(model, "FluxProjectionState");
    ASSERT_NE(state, nullptr);

    fluxBalance->setMetabolicNetwork(&network);
    projection->setWholeCellState(state);
    projection->setFluxBalanceComponent(fluxBalance);
    projection->setObjectiveAsPathwayActivity("biomass_objective");
    projection->addMetaboliteProjection("ATP_Uptake", "ATP", 0.5);
    projection->addCompartmentMetaboliteProjection("ATP_Uptake", "cytosol", "ATP_c", 0.5);
    projection->addPathwayProjection("BiomassFlux", "biomass_flux");

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(1.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    model->getSimulation()->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_TRUE(fluxBalance->getLastSucceeded());
    EXPECT_TRUE(projection->getLastSucceeded());
    EXPECT_DOUBLE_EQ(fluxBalance->getLastObjectiveValue(), 3.0);
    EXPECT_DOUBLE_EQ(state->getMetaboliteAmount("ATP"), 2.0);
    EXPECT_DOUBLE_EQ(state->getCompartmentMetaboliteAmount("cytosol", "ATP_c"), 2.0);
    EXPECT_DOUBLE_EQ(state->getPathwayActivity("biomass_objective"), 3.0);
    EXPECT_DOUBLE_EQ(state->getPathwayActivity("biomass_flux"), 3.0);
}

TEST(SimulatorRuntimeTest, MetabolicStateProjectionSupportsAccumulationAndTurnoverModes) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "FluxAccumulationEntity");
    auto* create = new Create(model, "FluxAccumulationCreate");
    auto* fluxBalance = new MetabolicFluxBalance(model, "FluxAccumulationBalance");
    auto* projection = new MetabolicStateProjectionComponent(model, "FluxAccumulationProjection");
    auto* dispose = new Dispose(model, "FluxAccumulationDispose");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(fluxBalance, nullptr);
    ASSERT_NE(projection, nullptr);
    ASSERT_NE(dispose, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("1");
    create->setMaxCreations(2);
    create->connectTo(fluxBalance);
    fluxBalance->connectTo(projection);
    projection->connectTo(dispose);

    auto* atpIntermediate = new BioSpecies(model, "ATP_pool");
    ASSERT_NE(atpIntermediate, nullptr);
    atpIntermediate->setInitialAmount(0.0);
    atpIntermediate->setAmount(0.0);

    MetabolicReactionProbe uptake(model, "ATP_UptakeAccum");
    uptake.addProduct("ATP_pool", 1.0);
    uptake.setLowerBound(0.0);
    uptake.setUpperBound(4.0);

    MetabolicReactionProbe maintenance(model, "ATP_MaintenanceAccum");
    maintenance.addReactant("ATP_pool", 1.0);
    maintenance.setLowerBound(1.0);
    maintenance.setUpperBound(1.0);

    MetabolicReactionProbe biomass(model, "BiomassFluxAccum");
    biomass.addReactant("ATP_pool", 1.0);
    biomass.setLowerBound(0.0);
    biomass.setUpperBound(100.0);

    MetabolicNetworkProbe network(model, "FluxAccumulationNetwork");
    network.addReaction("ATP_UptakeAccum");
    network.addReaction("ATP_MaintenanceAccum");
    network.addReaction("BiomassFluxAccum");
    network.setObjectiveReactionName("BiomassFluxAccum");
    network.setObjectiveSense("Maximize");
    network.setCompartment("cytosol");

    auto* state = new WholeCellState(model, "FluxAccumulationState");
    ASSERT_NE(state, nullptr);

    fluxBalance->setMetabolicNetwork(&network);
    projection->setWholeCellState(state);
    projection->setFluxBalanceComponent(fluxBalance);
    projection->setObjectiveAsPathwayActivity("biomass_objective", 1.0, 0.0,
        MetabolicStateProjectionComponent::ProjectionUpdateMode::Accumulate);
    projection->addMetaboliteProjection("ATP_UptakeAccum", "ATP_pool_proxy", 0.5, 0.0,
        MetabolicStateProjectionComponent::ProjectionUpdateMode::Accumulate);
    projection->addCompartmentMetaboliteProjection("ATP_UptakeAccum", "cytosol", "ATP_c", 0.5, 0.0,
        MetabolicStateProjectionComponent::ProjectionUpdateMode::Turnover, 0.5);

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(2.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    model->getSimulation()->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_TRUE(fluxBalance->getLastSucceeded());
    EXPECT_TRUE(projection->getLastSucceeded());
    EXPECT_DOUBLE_EQ(fluxBalance->getLastObjectiveValue(), 3.0);
    EXPECT_DOUBLE_EQ(state->getMetaboliteAmount("ATP_pool_proxy"), 4.0);
    EXPECT_DOUBLE_EQ(state->getCompartmentMetaboliteAmount("cytosol", "ATP_c"), 3.0);
    EXPECT_DOUBLE_EQ(state->getPathwayActivity("biomass_objective"), 6.0);
}

TEST(SimulatorRuntimeTest, CompartmentExchangeComponentMovesMetaboliteBetweenPools) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "ExchangeEntity");
    auto* create = new Create(model, "ExchangeCreate");
    auto* exchange = new CompartmentExchangeComponent(model, "ExchangeComponent");
    auto* dispose = new Dispose(model, "ExchangeDispose");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(exchange, nullptr);
    ASSERT_NE(dispose, nullptr);

    auto* state = new WholeCellState(model, "ExchangeState");
    ASSERT_NE(state, nullptr);
    state->setCompartmentMetaboliteAmount("extracellular", "ATP_ext", 10.0);
    state->setCompartmentMetaboliteAmount("cytosol", "ATP_c", 0.0);
    state->setPathwayActivity("transport_flux", 1.0);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("1");
    create->setMaxCreations(2);
    create->connectTo(exchange);
    exchange->connectTo(dispose);

    exchange->setWholeCellState(state);
    exchange->setSourceRegion("extracellular");
    exchange->setSourceMetaboliteKey("ATP_ext");
    exchange->setTargetRegion("cytosol");
    exchange->setTargetMetaboliteKey("ATP_c");
    exchange->setExchangeFraction(0.25);

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(2.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    model->getSimulation()->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_DOUBLE_EQ(state->getCompartmentMetaboliteAmount("extracellular", "ATP_ext"), 5.625);
    EXPECT_DOUBLE_EQ(state->getCompartmentMetaboliteAmount("cytosol", "ATP_c"), 4.375);
    EXPECT_DOUBLE_EQ(exchange->getLastTransferAmount(), 1.875);
}

TEST(SimulatorRuntimeTest, CompartmentExchangeComponentSupportsMultipleExchangeRules) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "ExchangeMultiEntity");
    auto* create = new Create(model, "ExchangeMultiCreate");
    auto* exchange = new CompartmentExchangeComponent(model, "ExchangeMultiComponent");
    auto* dispose = new Dispose(model, "ExchangeMultiDispose");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(exchange, nullptr);
    ASSERT_NE(dispose, nullptr);

    auto* state = new WholeCellState(model, "ExchangeMultiState");
    ASSERT_NE(state, nullptr);
    state->setCompartmentMetaboliteAmount("extracellular", "GLC_ext", 8.0);
    state->setCompartmentMetaboliteAmount("extracellular", "O2_ext", 4.0);
    state->setCompartmentMetaboliteAmount("cytosol", "GLC_c", 0.0);
    state->setCompartmentMetaboliteAmount("mitochondria", "O2_m", 0.0);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("1");
    create->setMaxCreations(1);
    create->connectTo(exchange);
    exchange->connectTo(dispose);

    exchange->setWholeCellState(state);
    exchange->addExchangeRule("glucose_import", "extracellular", "GLC_ext", "cytosol", "GLC_c", 0.25);
    exchange->addExchangeRule("oxygen_import", "extracellular", "O2_ext", "mitochondria", "O2_m", 0.50);

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(1.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    model->getSimulation()->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_DOUBLE_EQ(state->getCompartmentMetaboliteAmount("extracellular", "GLC_ext"), 6.0);
    EXPECT_DOUBLE_EQ(state->getCompartmentMetaboliteAmount("cytosol", "GLC_c"), 2.0);
    EXPECT_DOUBLE_EQ(state->getCompartmentMetaboliteAmount("extracellular", "O2_ext"), 2.0);
    EXPECT_DOUBLE_EQ(state->getCompartmentMetaboliteAmount("mitochondria", "O2_m"), 2.0);
    EXPECT_DOUBLE_EQ(exchange->getLastTransferAmount(), 4.0);
}

TEST(SimulatorRuntimeTest, GeneticCircuitSimulateComponentRunsMultipleExpressionSteps) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe product(model, "GFP");
    product.setAmount(0.0);

    GeneticCircuitPartProbe promoter(model, "pConst");
    promoter.setPartType("Promoter");
    promoter.setProductSpeciesName("GFP");
    promoter.setCopyNumber(1.0);
    promoter.setBasalExpressionRate(2.0);
    promoter.setDegradationRate(0.0);

    GeneticCircuitProbe circuit(model, "ConstitutiveReporter");
    circuit.addPart("pConst");

    GeneticCircuitSimulateProbe component(model, "CircuitSimulate");
    component.setGeneticCircuit(&circuit);
    component.setStartTime(0.0);
    component.setStopTime(2.0);
    component.setStepSize(1.0);

    std::string checkError;
    ASSERT_TRUE(component.CheckProbe(checkError)) << checkError;

    component.DispatchEventProbe(nullptr);
    EXPECT_TRUE(component.getLastSucceeded());
    EXPECT_EQ(component.getLastSampleCount(), 3u);
    EXPECT_DOUBLE_EQ(component.getLastTotalExpression(), 6.0);
    EXPECT_DOUBLE_EQ(product.getAmount(), 6.0);
}

TEST(SimulatorRuntimeTest, GeneticCircuitSimulateStandaloneHelperRunsMultipleExpressionSteps) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe product(model, "GFP");
    product.setAmount(0.0);

    GeneticCircuitPartProbe promoter(model, "pConst");
    promoter.setPartType("Promoter");
    promoter.setProductSpeciesName("GFP");
    promoter.setCopyNumber(1.0);
    promoter.setBasalExpressionRate(2.0);
    promoter.setDegradationRate(0.0);

    GeneticCircuitProbe circuit(model, "ConstitutiveReporter");
    circuit.addPart("pConst");

    GeneticCircuitSimulationSummary summary;
    std::string errorMessage;
    EXPECT_TRUE(GeneticCircuitSimulate::simulateCircuit(model, &circuit, 0.0, 2.0, 1.0, true, &summary, errorMessage)) << errorMessage;
    EXPECT_TRUE(summary.succeeded);
    EXPECT_EQ(summary.sampleCount, 3u);
    EXPECT_DOUBLE_EQ(summary.totalExpression, 6.0);
    EXPECT_DOUBLE_EQ(product.getAmount(), 6.0);
    EXPECT_NE(summary.message.find("ConstitutiveReporter"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerImportSBMLCreatesNativeBioDefinitions) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    const std::string sbml = R"(<?xml version="1.0" encoding="UTF-8"?>
<sbml level="3" version="2">
  <model id="M1" name="ImportedNetwork" genesysStartTime="0" genesysStopTime="12" genesysStepSize="0.5">
    <listOfSpecies>
      <species id="S1" initialAmount="10" />
      <species id="S2" initialAmount="0" />
    </listOfSpecies>
    <listOfParameters>
      <parameter id="k1" value="0.2" />
    </listOfParameters>
    <listOfReactions>
      <reaction id="R1" reversible="false" genesysRateConstantParameter="k1">
        <listOfReactants>
          <speciesReference species="S1" stoichiometry="1" />
        </listOfReactants>
        <listOfProducts>
          <speciesReference species="S2" stoichiometry="1" />
        </listOfProducts>
        <kineticLaw formula="k1 * S1">
          <math>k1 * S1</math>
        </kineticLaw>
      </reaction>
    </listOfReactions>
  </model>
</sbml>)";

    BioSimulatorRunnerProbe runner(model, "BioSimulatorImportSBML");
    runner.setModelSourceType("SBMLString");
    runner.setModelSource(sbml);
    runner.setCommand("importSBML(\"SBMLNet\")");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Completed");
    EXPECT_NE(runner.getLastResponsePayload().find("\"resultType\":\"sbml_import\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"networkName\":\"SBMLNet\""), std::string::npos);

    auto* network = dynamic_cast<BioNetwork*>(model->getDataManager()->getDataDefinition(Util::TypeOf<BioNetwork>(), "SBMLNet"));
    ASSERT_NE(network, nullptr);
    EXPECT_DOUBLE_EQ(network->getStartTime(), 0.0);
    EXPECT_DOUBLE_EQ(network->getStopTime(), 12.0);
    EXPECT_DOUBLE_EQ(network->getStepSize(), 0.5);
    EXPECT_EQ(network->getSpeciesNames().size(), 2u);
    EXPECT_EQ(network->getReactionNames().size(), 1u);

    auto* importedS1 = dynamic_cast<BioSpecies*>(model->getDataManager()->getDataDefinition(Util::TypeOf<BioSpecies>(), "S1"));
    auto* importedK1 = dynamic_cast<BioParameter*>(model->getDataManager()->getDataDefinition(Util::TypeOf<BioParameter>(), "k1"));
    auto* importedR1 = dynamic_cast<BioReaction*>(model->getDataManager()->getDataDefinition(Util::TypeOf<BioReaction>(), "R1"));
    ASSERT_NE(importedS1, nullptr);
    ASSERT_NE(importedK1, nullptr);
    ASSERT_NE(importedR1, nullptr);
    EXPECT_DOUBLE_EQ(importedS1->getInitialAmount(), 10.0);
    EXPECT_DOUBLE_EQ(importedK1->getValue(), 0.2);
    EXPECT_EQ(importedR1->getRateConstantParameterName(), "k1");
    EXPECT_EQ(importedR1->getKineticLawExpression(), "k1 * S1");
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerExportSBMLReturnsSBMLStringPayload) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* a = new BioSpecies(model, "A");
    a->setInitialAmount(5.0);
    a->setAmount(5.0);

    auto* b = new BioSpecies(model, "B");
    b->setInitialAmount(0.0);
    b->setAmount(0.0);

    auto* k1 = new BioParameter(model, "k1");
    k1->setValue(0.15);

    auto* reaction = new BioReaction(model, "A_to_B");
    reaction->addReactant("A", 1.0);
    reaction->addProduct("B", 1.0);
    reaction->setRateConstantParameterName("k1");

    auto* network = new BioNetwork(model, "RoundTripNet");
    network->setStartTime(0.0);
    network->setStopTime(8.0);
    network->setStepSize(0.2);
    network->addSpecies("A");
    network->addSpecies("B");
    network->addReaction("A_to_B");

    BioSimulatorRunnerProbe runner(model, "BioSimulatorExportSBML");
    runner.setModelSourceType("SBMLString");
    runner.setModelSource("");
    runner.setCommand("exportSBML(\"RoundTripNet\")");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Completed");
    EXPECT_NE(runner.getLastResponsePayload().find("\"resultType\":\"sbml_export\""), std::string::npos);
    EXPECT_NE(runner.getLastResponsePayload().find("\"networkName\":\"RoundTripNet\""), std::string::npos);
    EXPECT_NE(runner.getModelSource().find("<sbml"), std::string::npos);
    EXPECT_NE(runner.getModelSource().find("genesysStepSize=\"0.2\""), std::string::npos);
    EXPECT_NE(runner.getModelSource().find("<reaction id=\"A_to_B\""), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioSimulatorRunnerExportThenImportSBMLRoundTripsCoreBioCounts) {
    Simulator sourceSimulator;
    Model* sourceModel = sourceSimulator.getModelManager()->newModel();
    ASSERT_NE(sourceModel, nullptr);

    auto* s1 = new BioSpecies(sourceModel, "S1");
    s1->setInitialAmount(7.0);
    s1->setAmount(7.0);

    auto* s2 = new BioSpecies(sourceModel, "S2");
    s2->setInitialAmount(0.0);
    s2->setAmount(0.0);

    auto* kp = new BioParameter(sourceModel, "k_decay");
    kp->setValue(0.07);

    auto* decay = new BioReaction(sourceModel, "Decay");
    decay->addReactant("S1", 1.0);
    decay->addProduct("S2", 1.0);
    decay->setRateConstantParameterName("k_decay");

    auto* sourceNetwork = new BioNetwork(sourceModel, "ExportNet");
    sourceNetwork->addSpecies("S1");
    sourceNetwork->addSpecies("S2");
    sourceNetwork->addReaction("Decay");

    BioSimulatorRunnerProbe exporter(sourceModel, "BioSimulatorExporter");
    exporter.setModelSourceType("SBMLString");
    exporter.setModelSource("");
    exporter.setCommand("exportSBML(\"ExportNet\")");

    std::string exportError;
    ASSERT_TRUE(exporter.executeCommand(exportError)) << exportError;
    const std::string exportedSbml = exporter.getModelSource();
    ASSERT_FALSE(exportedSbml.empty());

    Simulator targetSimulator;
    Model* targetModel = targetSimulator.getModelManager()->newModel();
    ASSERT_NE(targetModel, nullptr);

    BioSimulatorRunnerProbe importer(targetModel, "BioSimulatorImporter");
    importer.setModelSourceType("SBMLString");
    importer.setModelSource(exportedSbml);
    importer.setCommand("importSBML(\"ImportedFromExport\")");

    std::string importError;
    EXPECT_TRUE(importer.executeCommand(importError)) << importError;
    EXPECT_EQ(importer.getLastStatus(), "Completed");

    auto* importedNetwork = dynamic_cast<BioNetwork*>(
        targetModel->getDataManager()->getDataDefinition(Util::TypeOf<BioNetwork>(), "ImportedFromExport"));
    ASSERT_NE(importedNetwork, nullptr);
    EXPECT_EQ(importedNetwork->getSpeciesNames().size(), 2u);
    EXPECT_EQ(importedNetwork->getReactionNames().size(), 1u);
    EXPECT_NE(targetModel->getDataManager()->getDataDefinition(Util::TypeOf<BioSpecies>(), "S1"), nullptr);
    EXPECT_NE(targetModel->getDataManager()->getDataDefinition(Util::TypeOf<BioSpecies>(), "S2"), nullptr);
    EXPECT_NE(targetModel->getDataManager()->getDataDefinition(Util::TypeOf<BioReaction>(), "Decay"), nullptr);
}

TEST(SimulatorRuntimeTest, MassActionOdeSystemEvaluatesIrreversibleReaction) {
    MassActionOdeSystem system(
            {
                    {"A", 10.0, false, false},
                    {"B", 0.0, false, false}
            },
            {
                    {"A_to_B", 0.5, {{0u, 1.0}}, {{1u, 1.0}}}
            });

    const double y[] = {10.0, 0.0};
    double dydt[] = {0.0, 0.0};
    system.evaluate(0.0, y, dydt);

    EXPECT_DOUBLE_EQ(dydt[0], -5.0);
    EXPECT_DOUBLE_EQ(dydt[1], 5.0);
}

TEST(SimulatorRuntimeTest, RungeKutta4OdeSolverAdvancesMassActionDecay) {
    MassActionOdeSystem system(
            {
                    {"A", 10.0, false, false},
                    {"B", 0.0, false, false}
            },
            {
                    {"A_to_B", 0.1, {{0u, 1.0}}, {{1u, 1.0}}}
            });
    RungeKutta4OdeSolver solver;

    double y0[] = {10.0, 0.0};
    double y1[] = {0.0, 0.0};
    ASSERT_TRUE(solver.advance(system, 0.0, 1.0, y0, y1));

    EXPECT_NEAR(y1[0], 10.0 * std::exp(-0.1), 1e-5);
    EXPECT_NEAR(y1[1], 10.0 - 10.0 * std::exp(-0.1), 1e-5);
}

TEST(SimulatorRuntimeTest, BioSpeciesPersistenceAndReplicationResetPreserveAmounts) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe source(model, "S1");
    source.setInitialAmount(3.5);
    source.setAmount(1.25);
    source.setConstant(true);
    source.setBoundaryCondition(true);
    source.setUnit("mmol");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    BioSpeciesProbe loaded(model, "LoadedS1");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getName(), "S1");
    EXPECT_DOUBLE_EQ(loaded.getInitialAmount(), 3.5);
    EXPECT_DOUBLE_EQ(loaded.getAmount(), 1.25);
    EXPECT_TRUE(loaded.isConstant());
    EXPECT_TRUE(loaded.isBoundaryCondition());
    EXPECT_EQ(loaded.getUnit(), "mmol");

    loaded.setAmount(0.0);
    loaded.InitBetweenReplicationsProbe();
    EXPECT_DOUBLE_EQ(loaded.getAmount(), 3.5);
}

TEST(SimulatorRuntimeTest, BioReactionResolvesRateConstantFromBioParameter) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    BioSpeciesProbe b(model, "B");
    BioParameter k(model, "k1");
    k.setValue(0.25);

    BioReactionProbe reaction(model, "A_to_B");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setRateConstant(99.0);
    reaction.setRateConstantParameterName("k1");

    std::string errorMessage;
    EXPECT_TRUE(reaction.CheckProbe(errorMessage)) << errorMessage;
    EXPECT_DOUBLE_EQ(reaction.resolveRateConstant(), 0.25);
}

TEST(SimulatorRuntimeTest, BioReactionRejectsMissingRateParameterReference) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    BioSpeciesProbe b(model, "B");

    BioReactionProbe reaction(model, "A_to_B");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setRateConstantParameterName("missingK");

    std::string errorMessage;
    EXPECT_FALSE(reaction.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("missingK"), std::string::npos);
    EXPECT_NE(errorMessage.find("BioParameter"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioNetworkSimulatesReversibleMassActionReaction) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setInitialAmount(10.0);
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setInitialAmount(0.0);
    b.setAmount(0.0);

    BioReactionProbe reaction(model, "A_to_B");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setRateConstant(0.1);
    reaction.setReverseRateConstant(0.05);
    reaction.setReversible(true);

    std::string errorMessage;
    ASSERT_TRUE(reaction.CheckProbe(errorMessage)) << errorMessage;

    BioNetworkProbe network(model, "ReversibleNetwork");
    ASSERT_TRUE(network.simulate(0.0, 1.0, 0.001, errorMessage)) << errorMessage;

    const double total = 10.0;
    const double forwardRate = 0.1;
    const double reverseRate = 0.05;
    const double equilibriumA = reverseRate * total / (forwardRate + reverseRate);
    const double expectedA = equilibriumA + (10.0 - equilibriumA) * std::exp(-(forwardRate + reverseRate));
    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_NEAR(a.getAmount(), expectedA, 1e-4);
    EXPECT_NEAR(b.getAmount(), total - expectedA, 1e-4);
}

TEST(SimulatorRuntimeTest, BioNetworkSimulatesReversibleCustomKineticLawExpression) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setInitialAmount(10.0);
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setInitialAmount(0.0);
    b.setAmount(0.0);
    BioParameter kf(model, "kf");
    kf.setValue(0.1);
    BioParameter kr(model, "kr");
    kr.setValue(0.05);

    BioReactionProbe reaction(model, "A_to_B");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setKineticLawExpression("kf * A");
    reaction.setReverseKineticLawExpression("kr * B");
    reaction.setReversible(true);

    std::string errorMessage;
    ASSERT_TRUE(reaction.CheckProbe(errorMessage)) << errorMessage;

    BioNetworkProbe network(model, "ReversibleCustomKineticLawNetwork");
    network.addSpecies("A");
    network.addSpecies("B");
    network.addReaction("A_to_B");
    ASSERT_TRUE(network.simulate(0.0, 1.0, 0.001, errorMessage)) << errorMessage;

    const double total = 10.0;
    const double forwardRate = 0.1;
    const double reverseRate = 0.05;
    const double equilibriumA = reverseRate * total / (forwardRate + reverseRate);
    const double expectedA = equilibriumA + (10.0 - equilibriumA) * std::exp(-(forwardRate + reverseRate));
    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_NEAR(a.getAmount(), expectedA, 1e-4);
    EXPECT_NEAR(b.getAmount(), total - expectedA, 1e-4);
}

TEST(SimulatorRuntimeTest, BioReactionRejectsMissingReverseRateParameterReference) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    BioSpeciesProbe b(model, "B");

    BioReactionProbe reaction(model, "A_to_B");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setRateConstant(0.1);
    reaction.setReverseRateConstantParameterName("missingKr");
    reaction.setReversible(true);

    std::string errorMessage;
    EXPECT_FALSE(reaction.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("missingKr"), std::string::npos);
    EXPECT_NE(errorMessage.find("reverse BioParameter"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioReactionRejectsEmptyStoichiometricEffect) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioReactionProbe reaction(model, "NoStoichiometry");
    reaction.setRateConstant(0.1);

    std::string errorMessage;
    EXPECT_FALSE(reaction.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("at least one reactant or product"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioReactionPersistencePreservesKineticLawExpression) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    BioSpeciesProbe b(model, "B");
    BioSpeciesProbe enzyme(model, "E");

    BioReactionProbe source(model, "MichaelisMenten");
    source.addReactant("A", 1.0);
    source.addProduct("B", 1.0);
    source.addModifier("E");
    source.setKineticLawExpression("vmax * A / (km + A)");
    source.setReverseKineticLawExpression("kr * B");
    source.setReverseRateConstant(0.25);
    source.setReversible(true);

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    BioReactionProbe loaded(model, "LoadedReaction");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getKineticLawExpression(), "vmax * A / (km + A)");
    ASSERT_EQ(loaded.getModifiers().size(), 1u);
    EXPECT_EQ(loaded.getModifiers()[0], "E");
    EXPECT_EQ(loaded.getReverseKineticLawExpression(), "kr * B");
    EXPECT_DOUBLE_EQ(loaded.getReverseRateConstant(), 0.25);
    EXPECT_TRUE(loaded.isReversible());
}

TEST(SimulatorRuntimeTest, BioNetworkSimulatesFirstOrderMassActionReaction) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setInitialAmount(10.0);
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setInitialAmount(0.0);
    b.setAmount(0.0);

    BioReactionProbe reaction(model, "A_to_B");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setRateConstant(0.1);

    BioNetworkProbe network(model, "NativeMassAction");
    std::string errorMessage;
    ASSERT_TRUE(network.simulate(0.0, 1.0, 0.01, errorMessage)) << errorMessage;

    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_NEAR(a.getAmount(), 10.0 * std::exp(-0.1), 1e-4);
    EXPECT_NEAR(b.getAmount(), 10.0 - 10.0 * std::exp(-0.1), 1e-4);
    EXPECT_NE(network.getLastResponsePayload().find("\"A\""), std::string::npos);
    EXPECT_NE(network.getLastResponsePayload().find("\"B\""), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioNetworkRecordsSpeciesTimeCourseDataset) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setInitialAmount(10.0);
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setInitialAmount(0.0);
    b.setAmount(0.0);

    BioReactionProbe reaction(model, "A_to_B");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setRateConstant(0.1);

    BioNetworkProbe network(model, "RecordedNetwork");
    std::string errorMessage;
    ASSERT_TRUE(network.simulate(0.0, 1.0, 0.25, errorMessage)) << errorMessage;

    const BioSimulationResult& result = network.getLastSimulationResult();
    ASSERT_EQ(result.sampleCount(), 5u);
    ASSERT_EQ(result.getSpeciesNames().size(), 2u);
    EXPECT_TRUE(result.hasSpecies("A"));
    EXPECT_TRUE(result.hasSpecies("B"));
    EXPECT_DOUBLE_EQ(result.getSamples().front().time, 0.0);
    EXPECT_DOUBLE_EQ(result.getSamples().back().time, 1.0);

    SimulationResultsDataset dataset;
    ASSERT_TRUE(network.getSpeciesTimeCourseDataset("A", &dataset, &errorMessage)) << errorMessage;
    ASSERT_TRUE(dataset.timeDependent);
    ASSERT_EQ(dataset.observations.size(), 5u);
    EXPECT_EQ(dataset.sourceDescription, "RecordedNetwork");
    EXPECT_EQ(dataset.expressionName, "A");
    EXPECT_DOUBLE_EQ(dataset.observations.front().time, 0.0);
    EXPECT_DOUBLE_EQ(dataset.observations.front().value, 10.0);
    EXPECT_DOUBLE_EQ(dataset.observations.back().time, 1.0);
    EXPECT_NEAR(dataset.observations.back().value, 10.0 * std::exp(-0.1), 1e-4);

    EXPECT_FALSE(network.getSpeciesTimeCourseDataset("MissingSpecies", &dataset, &errorMessage));
    EXPECT_NE(errorMessage.find("MissingSpecies"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioNetworkBuildsStoichiometryMatrixForAnalysis) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setInitialAmount(10.0);
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setInitialAmount(0.0);
    b.setAmount(0.0);

    BioReactionProbe reaction(model, "A_to_B");
    reaction.addReactant("A", 2.0);
    reaction.addProduct("B", 1.0);
    reaction.setRateConstant(0.1);

    BioNetworkProbe network(model, "AnalysisNetwork");
    BioStoichiometryMatrix matrix;
    std::string errorMessage;
    ASSERT_TRUE(network.getStoichiometryMatrix(&matrix, &errorMessage)) << errorMessage;

    ASSERT_EQ(matrix.speciesNames.size(), 2u);
    ASSERT_EQ(matrix.reactionNames.size(), 1u);
    EXPECT_EQ(matrix.speciesNames[0], "A");
    EXPECT_EQ(matrix.speciesNames[1], "B");
    EXPECT_EQ(matrix.reactionNames[0], "A_to_B");
    EXPECT_DOUBLE_EQ(matrix.coefficient(0, 0), -2.0);
    EXPECT_DOUBLE_EQ(matrix.coefficient(1, 0), 1.0);
}

TEST(SimulatorRuntimeTest, BioNetworkReportsReactionRateTimeCourseForAnalysis) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setInitialAmount(10.0);
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setInitialAmount(0.0);
    b.setAmount(0.0);

    BioReactionProbe reaction(model, "A_to_B");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setRateConstant(0.1);

    BioNetworkProbe network(model, "ReactionRateNetwork");
    std::string errorMessage;
    ASSERT_TRUE(network.simulate(0.0, 1.0, 0.25, errorMessage)) << errorMessage;

    BioReactionRateTimeCourse timeCourse;
    ASSERT_TRUE(network.getReactionRateTimeCourse(&timeCourse, &errorMessage)) << errorMessage;
    ASSERT_EQ(timeCourse.reactionNames.size(), 1u);
    ASSERT_EQ(timeCourse.samples.size(), 5u);
    EXPECT_EQ(timeCourse.reactionNames[0], "A_to_B");
    EXPECT_DOUBLE_EQ(timeCourse.samples.front().time, 0.0);
    EXPECT_DOUBLE_EQ(timeCourse.samples.front().forwardRates[0], 1.0);
    EXPECT_DOUBLE_EQ(timeCourse.samples.front().reverseRates[0], 0.0);
    EXPECT_DOUBLE_EQ(timeCourse.samples.front().netRates[0], 1.0);
    EXPECT_LT(timeCourse.samples.back().netRates[0], timeCourse.samples.front().netRates[0]);

    SimulationResultsDataset dataset;
    ASSERT_TRUE(timeCourse.toDataset("A_to_B", BioReactionRateKind::Net, &dataset, &errorMessage)) << errorMessage;
    ASSERT_TRUE(dataset.timeDependent);
    ASSERT_EQ(dataset.observations.size(), 5u);
    EXPECT_EQ(dataset.expressionName, "A_to_B.netRate");
    EXPECT_DOUBLE_EQ(dataset.observations.front().value, 1.0);
}

TEST(SimulatorRuntimeTest, BioNetworkChecksSteadyStateForAnalysis) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setInitialAmount(5.0);
    a.setAmount(5.0);
    BioSpeciesProbe b(model, "B");
    b.setInitialAmount(10.0);
    b.setAmount(10.0);

    BioReactionProbe reaction(model, "A_reversible_B");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setRateConstant(0.2);
    reaction.setReverseRateConstant(0.1);
    reaction.setReversible(true);

    BioNetworkProbe network(model, "SteadyNetwork");
    MassActionOdeSystem system;
    std::string errorMessage;
    ASSERT_TRUE(network.buildOdeSystemForAnalysis(&system, errorMessage)) << errorMessage;

    BioSimulationSample sample;
    sample.time = 0.0;
    sample.species.push_back({"A", 5.0});
    sample.species.push_back({"B", 10.0});

    BioSteadyStateCheck check;
    ASSERT_TRUE(BioSimulationAnalysis::checkSteadyState(system, sample, 1e-12, &check, &errorMessage)) << errorMessage;
    EXPECT_TRUE(check.steady);
    EXPECT_DOUBLE_EQ(check.maxAbsoluteDerivative, 0.0);
    ASSERT_EQ(check.derivatives.size(), 2u);
    EXPECT_EQ(check.derivatives[0].speciesName, "A");
    EXPECT_DOUBLE_EQ(check.derivatives[0].derivative, 0.0);
    EXPECT_EQ(check.derivatives[1].speciesName, "B");
    EXPECT_DOUBLE_EQ(check.derivatives[1].derivative, 0.0);
}

TEST(SimulatorRuntimeTest, BioNetworkScansLocalParameterSensitivityForAnalysis) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setInitialAmount(10.0);
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setInitialAmount(0.0);
    b.setAmount(0.0);

    BioReactionProbe reaction(model, "A_to_B");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setRateConstant(0.1);

    BioNetworkProbe network(model, "SensitivityNetwork");
    std::string errorMessage;
    ASSERT_TRUE(network.simulate(0.0, 0.25, 0.25, errorMessage)) << errorMessage;

    BioSensitivityScan scan;
    ASSERT_TRUE(network.scanLocalParameterSensitivity(1e-4, 1e-6, &scan, &errorMessage)) << errorMessage;
    ASSERT_EQ(scan.speciesNames.size(), 2u);
    ASSERT_EQ(scan.entries.size(), 1u);
    EXPECT_EQ(scan.entries[0].parameterName, "A_to_B.rateConstant");
    EXPECT_DOUBLE_EQ(scan.entries[0].baseValue, 0.1);
    ASSERT_EQ(scan.entries[0].derivativeSensitivities.size(), 2u);
    EXPECT_EQ(scan.entries[0].derivativeSensitivities[0].speciesName, "A");
    EXPECT_EQ(scan.entries[0].derivativeSensitivities[1].speciesName, "B");
    EXPECT_NEAR(scan.entries[0].derivativeSensitivities[0].derivative, -a.getAmount(), 1e-9);
    EXPECT_NEAR(scan.entries[0].derivativeSensitivities[1].derivative, a.getAmount(), 1e-9);
    EXPECT_NEAR(scan.entries[0].maxAbsoluteSensitivity, a.getAmount(), 1e-9);
}

TEST(SimulatorRuntimeTest, BioNetworkSimulatesZeroOrderSynthesisReaction) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe product(model, "P");
    product.setInitialAmount(0.0);
    product.setAmount(0.0);

    BioReactionProbe reaction(model, "SynthesisToP");
    reaction.addProduct("P", 1.0);
    reaction.setRateConstant(2.0);

    BioNetworkProbe network(model, "SynthesisNetwork");
    std::string errorMessage;
    ASSERT_TRUE(network.simulate(0.0, 1.0, 0.01, errorMessage)) << errorMessage;

    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_NEAR(product.getAmount(), 2.0, 1e-9);
}

TEST(SimulatorRuntimeTest, BioNetworkSimulatesDegradationReactionWithoutProducts) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe substrate(model, "S");
    substrate.setInitialAmount(10.0);
    substrate.setAmount(10.0);

    BioReactionProbe reaction(model, "SDegradation");
    reaction.addReactant("S", 1.0);
    reaction.setRateConstant(0.1);

    BioNetworkProbe network(model, "DegradationNetwork");
    std::string errorMessage;
    ASSERT_TRUE(network.simulate(0.0, 1.0, 0.01, errorMessage)) << errorMessage;

    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_NEAR(substrate.getAmount(), 10.0 * std::exp(-0.1), 1e-4);
}

TEST(SimulatorRuntimeTest, BioNetworkUsesExplicitSpeciesAndReactionMembership) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setInitialAmount(10.0);
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setInitialAmount(0.0);
    b.setAmount(0.0);
    BioSpeciesProbe c(model, "C");
    c.setInitialAmount(10.0);
    c.setAmount(10.0);

    BioReactionProbe aToB(model, "A_to_B");
    aToB.addReactant("A", 1.0);
    aToB.addProduct("B", 1.0);
    aToB.setRateConstant(0.1);

    BioReactionProbe cToB(model, "C_to_B");
    cToB.addReactant("C", 1.0);
    cToB.addProduct("B", 1.0);
    cToB.setRateConstant(0.5);

    BioNetworkProbe network(model, "ScopedNetwork");
    network.addSpecies("A");
    network.addSpecies("B");
    network.addReaction("A_to_B");

    std::string errorMessage;
    ASSERT_TRUE(network.simulate(0.0, 1.0, 0.01, errorMessage)) << errorMessage;

    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_NEAR(a.getAmount(), 10.0 * std::exp(-0.1), 1e-4);
    EXPECT_NEAR(b.getAmount(), 10.0 - 10.0 * std::exp(-0.1), 1e-4);
    EXPECT_DOUBLE_EQ(c.getAmount(), 10.0);
    EXPECT_NE(network.getLastResponsePayload().find("\"A\""), std::string::npos);
    EXPECT_NE(network.getLastResponsePayload().find("\"B\""), std::string::npos);
    EXPECT_EQ(network.getLastResponsePayload().find("\"C\""), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioNetworkSimulatesParserBackedKineticLawExpression) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setInitialAmount(10.0);
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setInitialAmount(0.0);
    b.setAmount(0.0);
    BioParameter k(model, "k");
    k.setValue(0.01);

    BioReactionProbe reaction(model, "SecondOrderAtoB");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setRateConstant(0.0);
    reaction.setKineticLawExpression("k * pow(A, 2)");

    BioNetworkProbe network(model, "KineticLawNetwork");
    network.addSpecies("A");
    network.addSpecies("B");
    network.addReaction("SecondOrderAtoB");

    std::string errorMessage;
    ASSERT_TRUE(network.simulate(0.0, 1.0, 0.01, errorMessage)) << errorMessage;

    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_NEAR(a.getAmount(), 10.0 / (1.0 + 0.01 * 10.0), 1e-3);
    EXPECT_NEAR(b.getAmount(), 10.0 - (10.0 / (1.0 + 0.01 * 10.0)), 1e-3);
}

TEST(SimulatorRuntimeTest, BioNetworkSimulatesKineticLawWithModifierSpecies) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe substrate(model, "S");
    substrate.setInitialAmount(10.0);
    substrate.setAmount(10.0);
    BioSpeciesProbe product(model, "P");
    product.setInitialAmount(0.0);
    product.setAmount(0.0);
    BioSpeciesProbe enzyme(model, "E");
    enzyme.setInitialAmount(2.0);
    enzyme.setAmount(2.0);

    BioParameter k(model, "k");
    k.setValue(0.05);

    BioReactionProbe reaction(model, "CatalyzedConversion");
    reaction.addReactant("S", 1.0);
    reaction.addProduct("P", 1.0);
    reaction.addModifier("E");
    reaction.setKineticLawExpression("k * E * S");

    BioNetworkProbe network(model, "ModifierNetwork");
    network.addSpecies("S");
    network.addSpecies("P");
    network.addSpecies("E");
    network.addReaction("CatalyzedConversion");

    std::string errorMessage;
    ASSERT_TRUE(network.simulate(0.0, 1.0, 0.01, errorMessage)) << errorMessage;

    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_NEAR(substrate.getAmount(), 10.0 * std::exp(-0.05 * 2.0), 1e-4);
    EXPECT_NEAR(product.getAmount(), 10.0 - 10.0 * std::exp(-0.05 * 2.0), 1e-4);
    EXPECT_DOUBLE_EQ(enzyme.getAmount(), 2.0);
}

TEST(SimulatorRuntimeTest, BioNetworkMvpReversibleEnzymeExampleProducesAnalysisArtifacts) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe substrate(model, "Substrate");
    substrate.setInitialAmount(12.0);
    substrate.setAmount(12.0);
    BioSpeciesProbe product(model, "Product");
    product.setInitialAmount(0.0);
    product.setAmount(0.0);
    BioSpeciesProbe enzyme(model, "Enzyme");
    enzyme.setInitialAmount(1.5);
    enzyme.setAmount(1.5);
    enzyme.setConstant(true);

    BioParameter kForward(model, "kForward");
    kForward.setValue(0.09);
    BioParameter kReverse(model, "kReverse");
    kReverse.setValue(0.03);

    BioReactionProbe conversion(model, "Substrate_to_Product");
    conversion.addReactant("Substrate", 1.0);
    conversion.addProduct("Product", 1.0);
    conversion.addModifier("Enzyme");
    conversion.setKineticLawExpression("kForward * Enzyme * Substrate");
    conversion.setReverseKineticLawExpression("kReverse * Enzyme * Product");
    conversion.setReversible(true);

    BioNetworkProbe network(model, "BioNetworkMvp");
    network.addSpecies("Substrate");
    network.addSpecies("Product");
    network.addSpecies("Enzyme");
    network.addReaction("Substrate_to_Product");

    std::string errorMessage;
    ASSERT_TRUE(network.simulate(0.0, 6.0, 0.02, errorMessage)) << errorMessage;

    const double kf = kForward.getValue() * enzyme.getAmount();
    const double kr = kReverse.getValue() * enzyme.getAmount();
    const double total = 12.0;
    const double expectedSubstrate = (total * kr / (kf + kr)) +
            (12.0 - (total * kr / (kf + kr))) * std::exp(-(kf + kr) * 6.0);
    const double expectedProduct = total - expectedSubstrate;

    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_NEAR(substrate.getAmount(), expectedSubstrate, 1e-3);
    EXPECT_NEAR(product.getAmount(), expectedProduct, 1e-3);
    EXPECT_DOUBLE_EQ(enzyme.getAmount(), 1.5);
    EXPECT_NEAR(substrate.getAmount() + product.getAmount(), total, 1e-6);

    const BioSimulationResult& result = network.getLastSimulationResult();
    ASSERT_FALSE(result.empty());
    EXPECT_EQ(result.getNetworkName(), "BioNetworkMvp");
    EXPECT_EQ(result.getSpeciesNames().size(), 3u);
    EXPECT_GT(result.sampleCount(), 250u);

    SimulationResultsDataset substrateDataset;
    ASSERT_TRUE(network.getSpeciesTimeCourseDataset("Substrate", &substrateDataset, &errorMessage)) << errorMessage;
    ASSERT_EQ(substrateDataset.observations.size(), result.sampleCount());
    EXPECT_TRUE(substrateDataset.timeDependent);
    EXPECT_DOUBLE_EQ(substrateDataset.observations.front().time, 0.0);
    EXPECT_DOUBLE_EQ(substrateDataset.observations.front().value, 12.0);
    EXPECT_NEAR(substrateDataset.observations.back().value, expectedSubstrate, 1e-3);

    BioStoichiometryMatrix matrix;
    ASSERT_TRUE(network.getStoichiometryMatrix(&matrix, &errorMessage)) << errorMessage;
    ASSERT_EQ(matrix.speciesNames.size(), 3u);
    ASSERT_EQ(matrix.reactionNames.size(), 1u);
    EXPECT_EQ(matrix.reactionNames[0], "Substrate_to_Product");
    EXPECT_DOUBLE_EQ(matrix.coefficient(0, 0), -1.0);
    EXPECT_DOUBLE_EQ(matrix.coefficient(1, 0), 1.0);
    EXPECT_DOUBLE_EQ(matrix.coefficient(2, 0), 0.0);

    BioReactionRateTimeCourse rates;
    ASSERT_TRUE(network.getReactionRateTimeCourse(&rates, &errorMessage)) << errorMessage;
    ASSERT_EQ(rates.samples.size(), result.sampleCount());
    ASSERT_FALSE(rates.samples.front().netRates.empty());
    ASSERT_FALSE(rates.samples.back().netRates.empty());
    EXPECT_GT(rates.samples.front().netRates[0], rates.samples.back().netRates[0]);
    EXPECT_GT(rates.samples.back().netRates[0], 0.0);

    BioSteadyStateCheck steady;
    ASSERT_TRUE(network.checkLastSampleSteadyState(0.05, &steady, &errorMessage)) << errorMessage;
    EXPECT_FALSE(steady.steady);
    EXPECT_GT(steady.maxAbsoluteDerivative, steady.tolerance);

    BioSensitivityScan sensitivity;
    ASSERT_TRUE(network.scanLocalParameterSensitivity(0.01, 1.0e-6, &sensitivity, &errorMessage)) << errorMessage;
    EXPECT_EQ(sensitivity.speciesNames.size(), 3u);
    ASSERT_EQ(sensitivity.entries.size(), 2u);
    EXPECT_EQ(sensitivity.entries[0].parameterName, "kForward");
    EXPECT_EQ(sensitivity.entries[1].parameterName, "kReverse");
    EXPECT_GT(sensitivity.entries[0].maxAbsoluteSensitivity, 0.0);
    EXPECT_GT(sensitivity.entries[1].maxAbsoluteSensitivity, 0.0);
}

TEST(SimulatorRuntimeTest, BioNetworkAutoScheduleAdvancesWithKernelInternalEvents) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "AutoScheduleEntity");
    auto* create = new Create(model, "AutoScheduleCreate");
    auto* owner = new AssignProbe(model, "AutoScheduleOwner");
    auto* dispose = new Dispose(model, "AutoScheduleDispose");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(owner, nullptr);
    ASSERT_NE(dispose, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(2.0);
    create->setTimeBetweenCreationsExpression("2");
    create->setMaxCreations(1);
    create->connectTo(owner);
    owner->connectTo(dispose);

    BioSpeciesProbe substrate(model, "AutoA");
    substrate.setInitialAmount(10.0);
    substrate.setAmount(10.0);
    BioSpeciesProbe product(model, "AutoB");
    product.setInitialAmount(0.0);
    product.setAmount(0.0);

    BioReactionProbe reaction(model, "AutoA_to_AutoB");
    reaction.addReactant("AutoA", 1.0);
    reaction.addProduct("AutoB", 1.0);
    reaction.setRateConstant(0.1);

    BioNetworkProbe network(model, "AutoScheduledNetwork");
    network.addSpecies("AutoA");
    network.addSpecies("AutoB");
    network.addReaction("AutoA_to_AutoB");
    network.setStartTime(0.0);
    network.setStopTime(1.0);
    network.setStepSize(0.25);
    network.setAutoSchedule(true);
    owner->AttachEditableDataDefinitionProbe("BioNetwork", &network);

    ModelSimulation* simulation = model->getSimulation();
    simulation->setNumberOfReplications(1);
    simulation->setReplicationLength(1.0, Util::TimeUnit::second);
    simulation->setShowReportsAfterReplication(false);
    simulation->setShowReportsAfterSimulation(false);

    ASSERT_TRUE(model->check());
    simulation->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_DOUBLE_EQ(network.getCurrentTime(), 1.0);
    EXPECT_DOUBLE_EQ(simulation->getSimulatedTime(), 1.0);
    EXPECT_NEAR(substrate.getAmount(), 10.0 * std::exp(-0.1), 1e-4);
    EXPECT_NEAR(product.getAmount(), 10.0 - 10.0 * std::exp(-0.1), 1e-4);

    const BioSimulationResult& result = network.getLastSimulationResult();
    ASSERT_EQ(result.sampleCount(), 5u);
    EXPECT_DOUBLE_EQ(result.getSamples().front().time, 0.0);
    EXPECT_DOUBLE_EQ(result.getSamples().back().time, 1.0);
}

TEST(SimulatorRuntimeTest, BioStateProjectionBridgesBioNetworkIntoWholeCellState) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "BridgeEntity");
    auto* create = new Create(model, "BridgeCreate");
    auto* bioSimulate = new BioSimulate(model, "BridgeBioSimulate");
    auto* projection = new BioStateProjectionComponent(model, "BridgeProjection");
    auto* transcription = new StochasticTranscription(model, "BridgeTranscription");
    auto* translation = new StochasticTranslation(model, "BridgeTranslation");
    auto* dispose = new Dispose(model, "BridgeDispose");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(bioSimulate, nullptr);
    ASSERT_NE(projection, nullptr);
    ASSERT_NE(transcription, nullptr);
    ASSERT_NE(translation, nullptr);
    ASSERT_NE(dispose, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("1");
    create->setMaxCreations(1);
    create->connectTo(bioSimulate);
    bioSimulate->connectTo(projection);
    projection->connectTo(transcription);
    transcription->connectTo(translation);
    translation->connectTo(dispose);

    BioSpeciesProbe nutrient(model, "BridgeNutrient");
    nutrient.setInitialAmount(100.0);
    nutrient.setAmount(100.0);
    BioSpeciesProbe energy(model, "EnergyPool");
    energy.setInitialAmount(0.0);
    energy.setAmount(0.0);

    BioParameter uptakeRate(model, "BridgeUptakeRate");
    uptakeRate.setValue(0.05);

    BioReactionProbe uptakeReaction(model, "BridgeUptakeReaction");
    uptakeReaction.addReactant("BridgeNutrient", 1.0);
    uptakeReaction.addProduct("EnergyPool", 1.0);
    uptakeReaction.setKineticLawExpression("BridgeUptakeRate * BridgeNutrient");

    BioNetworkProbe network(model, "BridgeMetabolism");
    network.addSpecies("BridgeNutrient");
    network.addSpecies("EnergyPool");
    network.addReaction("BridgeUptakeReaction");
    network.setStartTime(0.0);
    network.setStopTime(10.0);
    network.setStepSize(1.0);
    bioSimulate->setBioNetwork(&network);

    auto* state = new WholeCellState(model, "BridgeCellState");
    ASSERT_NE(state, nullptr);
    state->setMoleculeCount("mRNA_geneA", 0);
    state->setMoleculeCount("prot_geneA", 0);
    state->setMoleculeCount("RNAP_free", 0);
    state->setMoleculeCount("ribosome_free", 0);

    projection->setWholeCellState(state);
    projection->addMetaboliteProjection("EnergyPool", "ATP", 1.0);
    projection->addMoleculeProjection("EnergyPool", "RNAP_free", 0.25);
    projection->addMoleculeProjection("EnergyPool", "ribosome_free", 0.5);

    transcription->setWholeCellState(state);
    transcription->setElongationRate(50.0);
    transcription->setMeanGeneLength(900.0);
    transcription->setBindingProbability(0.25);
    transcription->setTimeWindow(60.0);
    transcription->setMRNASpeciesPrefix("mRNA_");
    transcription->setRnapCountKey("RNAP_free");
    transcription->setRandomSeed(101u);

    translation->setWholeCellState(state);
    translation->setElongationRate(16.0);
    translation->setMeanProteinLength(300.0);
    translation->setTimeWindow(60.0);
    translation->setMRNASpeciesPrefix("mRNA_");
    translation->setProteinSpeciesPrefix("prot_");
    translation->setRibosomeCountKey("ribosome_free");
    translation->setRandomSeed(202u);

    EXPECT_NE(simulator.getPluginManager()->find(Util::TypeOf<BioStateProjectionComponent>()), nullptr);

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(1.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    model->getSimulation()->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_TRUE(projection->getLastSucceeded());

    const double expectedEnergy = energy.getAmount();
    ASSERT_GT(expectedEnergy, 0.0);
    EXPECT_NEAR(state->getMetaboliteAmount("ATP"), expectedEnergy, 1e-9);
    EXPECT_EQ(state->getMoleculeCount("RNAP_free"), static_cast<int>(std::llround(expectedEnergy * 0.25)));
    EXPECT_EQ(state->getMoleculeCount("ribosome_free"), static_cast<int>(std::llround(expectedEnergy * 0.5)));
    EXPECT_GT(state->getMoleculeCount("mRNA_geneA"), 0);
    EXPECT_GT(state->getMoleculeCount("prot_geneA"), 0);
}

TEST(SimulatorRuntimeTest, CellCycleCheckpointComponentSynchronizesWholeCellClockAndLifecycle) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "CheckpointEntity");
    auto* create = new Create(model, "CheckpointCreate");
    auto* checkpoint = new CellCycleCheckpointComponent(model, "Checkpoint");
    auto* dispose = new Dispose(model, "CheckpointDispose");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(checkpoint, nullptr);
    ASSERT_NE(dispose, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("60", Util::TimeUnit::second);
    create->setMaxCreations(2);
    create->connectTo(checkpoint);
    checkpoint->connectTo(dispose);

    auto* state = new WholeCellState(model, "CheckpointState");
    ASSERT_NE(state, nullptr);
    state->setMetaboliteAmount("ATP", 1.5);
    state->setCellMass(1.0e-15);

    checkpoint->setWholeCellState(state);
    checkpoint->setDeltaT(60.0);
    checkpoint->setStarvationAtpThreshold(0.5);
    checkpoint->setDivisionMassThreshold(1.5e-15);
    checkpoint->setAdvanceWholeCellClock(true);

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(60.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    model->getSimulation()->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_DOUBLE_EQ(state->getCurrentTime(), 120.0);
    EXPECT_EQ(state->getStepCount(), 2);
    EXPECT_EQ(state->getLifecyclePhase(), "growth");
    EXPECT_TRUE(state->isViable());
}

TEST(SimulatorRuntimeTest, CellFateDecisionComponentRoutesStarvedAndDeadCellsToDedicatedOutputs) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "FateEntity");
    auto* create = new Create(model, "FateCreate");
    auto* checkpoint = new CellCycleCheckpointComponent(model, "FateCheckpoint");
    auto* fate = new CellFateDecisionComponent(model, "FateDecision");
    auto* normalSink = new Dispose(model, "FateNormalSink");
    auto* divisionSink = new Dispose(model, "FateDivisionSink");
    auto* starvedSink = new Dispose(model, "FateStarvedSink");
    auto* deadSink = new Dispose(model, "FateDeadSink");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(checkpoint, nullptr);
    ASSERT_NE(fate, nullptr);
    ASSERT_NE(normalSink, nullptr);
    ASSERT_NE(divisionSink, nullptr);
    ASSERT_NE(starvedSink, nullptr);
    ASSERT_NE(deadSink, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("60", Util::TimeUnit::second);
    create->setMaxCreations(3);
    create->connectTo(checkpoint);
    checkpoint->connectTo(fate);
    fate->connectTo(normalSink);
    fate->connectTo(divisionSink);
    fate->connectTo(starvedSink);
    fate->connectTo(deadSink);

    auto* state = new WholeCellState(model, "FateState");
    ASSERT_NE(state, nullptr);
    state->setMetaboliteAmount("ATP", 0.0);
    state->setCellMass(1.0e-15);

    checkpoint->setWholeCellState(state);
    checkpoint->setDeltaT(60.0);
    checkpoint->setEnergyMetaboliteKey("ATP");
    checkpoint->setStarvationAtpThreshold(0.5);
    checkpoint->setLethalStarvationSteps(2u);
    checkpoint->setAdvanceWholeCellClock(true);

    fate->setWholeCellState(state);

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(120.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    model->getSimulation()->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_EQ(state->getLifecyclePhase(), "dead");
    EXPECT_FALSE(state->isViable());
    EXPECT_EQ(fate->getLastRoutedPort(), 3u);
}

TEST(SimulatorRuntimeTest, PathwayStressResponseComponentCanArrestRuntimeWholeCellFlow) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "PathwayStressEntity");
    auto* create = new Create(model, "PathwayStressCreate");
    auto* checkpoint = new CellCycleCheckpointComponent(model, "PathwayStressCheckpoint");
    auto* response = new PathwayStressResponseComponent(model, "PathwayStressResponse");
    auto* fate = new CellFateDecisionComponent(model, "PathwayStressFate");
    auto* normalSink = new Dispose(model, "PathwayStressNormalSink");
    auto* divisionSink = new Dispose(model, "PathwayStressDivisionSink");
    auto* stressSink = new Dispose(model, "PathwayStressStressSink");
    auto* deadSink = new Dispose(model, "PathwayStressDeadSink");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(checkpoint, nullptr);
    ASSERT_NE(response, nullptr);
    ASSERT_NE(fate, nullptr);
    ASSERT_NE(normalSink, nullptr);
    ASSERT_NE(divisionSink, nullptr);
    ASSERT_NE(stressSink, nullptr);
    ASSERT_NE(deadSink, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("60", Util::TimeUnit::second);
    create->setMaxCreations(2);
    create->connectTo(checkpoint);
    checkpoint->connectTo(response);
    response->connectTo(fate);
    fate->connectTo(normalSink);
    fate->connectTo(divisionSink);
    fate->connectTo(stressSink);
    fate->connectTo(deadSink);

    auto* state = new WholeCellState(model, "PathwayStressState");
    ASSERT_NE(state, nullptr);
    state->setMetaboliteAmount("ATP", 2.0);
    state->setPathwayActivity("biomass_objective", 0.5);
    state->setLifecyclePhase("growth");
    state->setViable(true);

    checkpoint->setWholeCellState(state);
    checkpoint->setDeltaT(60.0);
    checkpoint->setEnergyMetaboliteKey("ATP");
    checkpoint->setStarvationAtpThreshold(0.25);
    checkpoint->setAdvanceWholeCellClock(true);

    response->setWholeCellState(state);
    response->setMonitoredPathwayKey("biomass_objective");
    response->setStressThreshold(1.0);
    response->setArrestAfterSteps(2u);
    response->setDeathAfterSteps(4u);
    response->setArrestPhase("arrested");
    response->setRecoveryPhase("growth");

    fate->setWholeCellState(state);

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(120.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    model->getSimulation()->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_EQ(state->getLifecyclePhase(), "arrested");
    EXPECT_TRUE(state->isViable());
    EXPECT_EQ(response->getStressStreak(), 2u);
    EXPECT_EQ(fate->getLastRoutedPort(), 2u);
}

TEST(SimulatorRuntimeTest, EukaryoticCellCycleComponentCoordinatesRuntimeLifecycleAndDivision) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "EukCycleEntity");
    auto* create = new Create(model, "EukCycleCreate");
    auto* cycle = new EukaryoticCellCycleComponent(model, "EukCycleComponent");
    auto* fate = new CellFateDecisionComponent(model, "EukCycleFate");
    auto* division = new CellDivisionEvent(model, "EukCycleDivision");
    auto* steadySink = new Dispose(model, "EukCycleSteadySink");
    auto* divisionSink = new Dispose(model, "EukCycleDivisionSink");
    auto* arrestedSink = new Dispose(model, "EukCycleArrestedSink");
    auto* deadSink = new Dispose(model, "EukCycleDeadSink");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(cycle, nullptr);
    ASSERT_NE(fate, nullptr);
    ASSERT_NE(division, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("60", Util::TimeUnit::second);
    create->setMaxCreations(5);
    create->connectTo(cycle);
    cycle->connectTo(fate);
    fate->connectTo(steadySink);
    fate->connectTo(division);
    fate->connectTo(arrestedSink);
    fate->connectTo(deadSink);
    division->connectTo(steadySink);
    division->connectTo(divisionSink);

    auto* cytosol = new BioCompartment(model, "cytosol");
    auto* nucleus = new BioCompartment(model, "nucleus");
    auto* mitochondria = new BioCompartment(model, "mitochondria");
    auto* bud = new BioCompartment(model, "bud");
    ASSERT_NE(cytosol, nullptr);
    ASSERT_NE(nucleus, nullptr);
    ASSERT_NE(mitochondria, nullptr);
    ASSERT_NE(bud, nullptr);
    nucleus->setParentCompartmentName("cytosol");
    mitochondria->setParentCompartmentName("cytosol");
    bud->setParentCompartmentName("cytosol");

    auto* state = new WholeCellState(model, "EukCycleState");
    ASSERT_NE(state, nullptr);
    state->setCellMass(1.0e-15);
    state->setMetaboliteAmount("ATP", 3.0);
    state->setCompartmentMetaboliteAmount("cytosol", "ATP_c", 2.0);
    state->setCompartmentMetaboliteAmount("mitochondria", "ATP_m", 2.0);
    state->setCompartmentMetaboliteAmount("bud", "ATP_bud", 1.0);
    state->setPathwayActivity("biomass_flux", 8.0);
    state->setPathwayActivity("respiration_flux", 4.0);

    cycle->setWholeCellState(state);
    cycle->setDeltaT(60.0);
    cycle->setBudProgressRate(0.60);
    cycle->setDnaReplicationRate(0.60);
    cycle->setSpindleAssemblyRate(0.60);
    cycle->setMitoticExitRate(0.60);

    fate->setWholeCellState(state);

    division->setWholeCellState(state);
    division->setDivisionMassThreshold(0.0);
    division->setFtsZThreshold(0.0);
    division->setRandomSeed(701u);

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(300.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    model->getSimulation()->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_DOUBLE_EQ(state->getCurrentTime(), 300.0);
    EXPECT_EQ(state->getGenerationCount(), 1);
    EXPECT_EQ(division->getDivisionCount(), 1);
    EXPECT_EQ(state->getLifecyclePhase(), "post_division");
    EXPECT_GT(state->getPathwayActivity("bud_growth_progress"), 1.0);
    EXPECT_GT(state->getPathwayActivity("dna_replication_progress"), 1.0);
    EXPECT_GT(state->getPathwayActivity("spindle_assembly_progress"), 1.0);
    EXPECT_GT(state->getPathwayActivity("mitotic_exit_progress"), 1.0);
}

TEST(SimulatorRuntimeTest, WholeCellMvpCombinesMetabolismExpressionGrowthAndDivision) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "MiniWholeCellEntity");
    auto* create = new Create(model, "MiniWholeCellClock");
    auto* bioSimulate = new BioSimulate(model, "MiniWholeCellMetabolism");
    auto* projection = new BioStateProjectionComponent(model, "MiniWholeCellProjection");
    auto* allocation = new ResourceAllocationComponent(model, "MiniWholeCellAllocation");
    auto* transcription = new StochasticTranscription(model, "MiniWholeCellTranscription");
    auto* translation = new StochasticTranslation(model, "MiniWholeCellTranslation");
    auto* growth = new CellGrowthComponent(model, "MiniWholeCellGrowth");
    auto* checkpoint = new CellCycleCheckpointComponent(model, "MiniWholeCellCheckpoint");
    auto* fate = new CellFateDecisionComponent(model, "MiniWholeCellFate");
    auto* division = new CellDivisionEvent(model, "MiniWholeCellDivision");
    auto* steadySink = new Dispose(model, "MiniWholeCellSteadySink");
    auto* divisionSink = new Dispose(model, "MiniWholeCellDivisionSink");
    auto* starvedSink = new Dispose(model, "MiniWholeCellStarvedSink");
    auto* deadSink = new Dispose(model, "MiniWholeCellDeadSink");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(bioSimulate, nullptr);
    ASSERT_NE(projection, nullptr);
    ASSERT_NE(allocation, nullptr);
    ASSERT_NE(transcription, nullptr);
    ASSERT_NE(translation, nullptr);
    ASSERT_NE(growth, nullptr);
    ASSERT_NE(checkpoint, nullptr);
    ASSERT_NE(fate, nullptr);
    ASSERT_NE(division, nullptr);
    ASSERT_NE(steadySink, nullptr);
    ASSERT_NE(divisionSink, nullptr);
    ASSERT_NE(starvedSink, nullptr);
    ASSERT_NE(deadSink, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("60", Util::TimeUnit::second);
    create->setMaxCreations(8);
    create->connectTo(bioSimulate);
    bioSimulate->connectTo(projection);
    projection->connectTo(allocation);
    allocation->connectTo(transcription);
    transcription->connectTo(translation);
    translation->connectTo(growth);
    growth->connectTo(checkpoint);
    checkpoint->connectTo(fate);
    fate->connectTo(steadySink);
    fate->connectTo(division);
    fate->connectTo(starvedSink);
    fate->connectTo(deadSink);
    division->connectTo(steadySink);
    division->connectTo(divisionSink);

    BioSpeciesProbe nutrient(model, "MiniWholeCellNutrient");
    nutrient.setInitialAmount(200.0);
    nutrient.setAmount(200.0);
    BioSpeciesProbe energy(model, "MiniWholeCellEnergy");
    energy.setInitialAmount(0.0);
    energy.setAmount(0.0);

    BioParameter uptakeRate(model, "MiniWholeCellUptakeRate");
    uptakeRate.setValue(0.03);

    BioReactionProbe uptakeReaction(model, "MiniWholeCellUptakeReaction");
    uptakeReaction.addReactant("MiniWholeCellNutrient", 1.0);
    uptakeReaction.addProduct("MiniWholeCellEnergy", 1.0);
    uptakeReaction.setKineticLawExpression("MiniWholeCellUptakeRate * MiniWholeCellNutrient");

    BioNetworkProbe network(model, "MiniWholeCellBioNetwork");
    network.addSpecies("MiniWholeCellNutrient");
    network.addSpecies("MiniWholeCellEnergy");
    network.addReaction("MiniWholeCellUptakeReaction");
    network.setStartTime(0.0);
    network.setStopTime(60.0);
    network.setStepSize(5.0);
    bioSimulate->setBioNetwork(&network);

    auto* state = new WholeCellState(model, "MiniWholeCellState");
    ASSERT_NE(state, nullptr);
    state->setCellMass(1.0e-15);
    state->setCellVolume(1.0e-3);
    state->setMoleculeCount("mRNA_geneA", 0);
    state->setMoleculeCount("mRNA_geneB", 0);
    state->setMoleculeCount("prot_geneA", 0);
    state->setMoleculeCount("prot_geneB", 0);
    state->setMoleculeCount("RNAP_free", 0);
    state->setMoleculeCount("ribosome_free", 0);
    state->setMetaboliteAmount("ATP", 0.0);

    projection->setWholeCellState(state);
    projection->addMetaboliteProjection("MiniWholeCellEnergy", "ATP", 0.02);
    projection->addMoleculeProjection("MiniWholeCellEnergy", "RNAP_free", 0.05);
    projection->addMoleculeProjection("MiniWholeCellEnergy", "ribosome_free", 0.08);

    allocation->setWholeCellState(state);
    allocation->setRnapCountKey("RNAP_free");
    allocation->setRibosomeCountKey("ribosome_free");
    allocation->setMRNASpeciesPrefix("mRNA_");
    allocation->setProteinSpeciesPrefix("prot_");

    transcription->setWholeCellState(state);
    transcription->setElongationRate(50.0);
    transcription->setMeanGeneLength(900.0);
    transcription->setBindingProbability(0.40);
    transcription->setTimeWindow(60.0);
    transcription->setMRNASpeciesPrefix("mRNA_");
    transcription->setRnapCountKey("RNAP_free");
    transcription->setRandomSeed(110u);

    translation->setWholeCellState(state);
    translation->setElongationRate(16.0);
    translation->setMeanProteinLength(300.0);
    translation->setTimeWindow(60.0);
    translation->setMRNASpeciesPrefix("mRNA_");
    translation->setProteinSpeciesPrefix("prot_");
    translation->setRibosomeCountKey("ribosome_free");
    translation->setRandomSeed(220u);

    growth->setWholeCellState(state);
    growth->setGrowthRate(0.0025);
    growth->setDeltaT(60.0);
    growth->setDensity(1000.0);
    growth->setEnergyMetaboliteKey("ATP");
    growth->setEnergyHalfSaturation(1.0);

    checkpoint->setWholeCellState(state);
    checkpoint->setDeltaT(60.0);
    checkpoint->setEnergyMetaboliteKey("ATP");
    checkpoint->setStarvationAtpThreshold(0.25);
    checkpoint->setDivisionMassThreshold(1.8e-15);
    checkpoint->setAdvanceWholeCellClock(true);

    fate->setWholeCellState(state);

    division->setWholeCellState(state);
    division->setDivisionMassThreshold(1.8e-15);
    division->setFtsZThreshold(0.0);
    division->setRandomSeed(330u);

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(480.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    model->getSimulation()->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_TRUE(projection->getLastSucceeded());
    EXPECT_GT(energy.getAmount(), 0.0);
    EXPECT_GT(state->getMetaboliteAmount("ATP"), 0.0);
    EXPECT_GT(state->getMoleculeCount("RNAP_free"), 0);
    EXPECT_GT(state->getMoleculeCount("ribosome_free"), 0);
    EXPECT_GE(state->getMoleculeCount("mRNA_geneA") + state->getMoleculeCount("mRNA_geneB"), 1);
    EXPECT_GE(state->getMoleculeCount("prot_geneA") + state->getMoleculeCount("prot_geneB"), 1);
    EXPECT_DOUBLE_EQ(state->getCurrentTime(), 480.0);
    EXPECT_EQ(state->getGenerationCount(), division->getDivisionCount());
    EXPECT_EQ(state->getLifecyclePhase(), "growth");
    EXPECT_GT(state->getLastDivisionTime(), 0.0);
    EXPECT_GE(division->getDivisionCount(), 1);
    EXPECT_LT(state->getCellMass(), 1.8e-15);
}

TEST(SimulatorRuntimeTest, FluxBalanceWholeCellMvpCombinesFbaExpressionGrowthAndDivision) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "FbaWholeCellEntity");
    auto* create = new Create(model, "FbaWholeCellClock");
    auto* fluxBalance = new MetabolicFluxBalance(model, "FbaWholeCellFluxBalance");
    auto* projection = new MetabolicStateProjectionComponent(model, "FbaWholeCellProjection");
    auto* allocation = new ResourceAllocationComponent(model, "FbaWholeCellAllocation");
    auto* transcription = new StochasticTranscription(model, "FbaWholeCellTranscription");
    auto* translation = new StochasticTranslation(model, "FbaWholeCellTranslation");
    auto* growth = new CellGrowthComponent(model, "FbaWholeCellGrowth");
    auto* checkpoint = new CellCycleCheckpointComponent(model, "FbaWholeCellCheckpoint");
    auto* fate = new CellFateDecisionComponent(model, "FbaWholeCellFate");
    auto* division = new CellDivisionEvent(model, "FbaWholeCellDivision");
    auto* steadySink = new Dispose(model, "FbaWholeCellSteadySink");
    auto* divisionSink = new Dispose(model, "FbaWholeCellDivisionSink");
    auto* starvedSink = new Dispose(model, "FbaWholeCellStarvedSink");
    auto* deadSink = new Dispose(model, "FbaWholeCellDeadSink");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(fluxBalance, nullptr);
    ASSERT_NE(projection, nullptr);
    ASSERT_NE(allocation, nullptr);
    ASSERT_NE(transcription, nullptr);
    ASSERT_NE(translation, nullptr);
    ASSERT_NE(growth, nullptr);
    ASSERT_NE(checkpoint, nullptr);
    ASSERT_NE(fate, nullptr);
    ASSERT_NE(division, nullptr);
    ASSERT_NE(steadySink, nullptr);
    ASSERT_NE(divisionSink, nullptr);
    ASSERT_NE(starvedSink, nullptr);
    ASSERT_NE(deadSink, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("60", Util::TimeUnit::second);
    create->setMaxCreations(8);
    create->connectTo(fluxBalance);
    fluxBalance->connectTo(projection);
    projection->connectTo(allocation);
    allocation->connectTo(transcription);
    transcription->connectTo(translation);
    translation->connectTo(growth);
    growth->connectTo(checkpoint);
    checkpoint->connectTo(fate);
    fate->connectTo(steadySink);
    fate->connectTo(division);
    fate->connectTo(starvedSink);
    fate->connectTo(deadSink);
    division->connectTo(steadySink);
    division->connectTo(divisionSink);

    auto* atpIntermediate = new BioSpecies(model, "FbaATP_i");
    ASSERT_NE(atpIntermediate, nullptr);
    atpIntermediate->setInitialAmount(0.0);
    atpIntermediate->setAmount(0.0);

    MetabolicReactionProbe uptake(model, "FbaATPUptake");
    uptake.addProduct("FbaATP_i", 1.0);
    uptake.setLowerBound(0.0);
    uptake.setUpperBound(4.0);

    MetabolicReactionProbe maintenance(model, "FbaATPMaintenance");
    maintenance.addReactant("FbaATP_i", 1.0);
    maintenance.setLowerBound(1.0);
    maintenance.setUpperBound(1.0);

    MetabolicReactionProbe biomass(model, "FbaBiomassFlux");
    biomass.addReactant("FbaATP_i", 1.0);
    biomass.setLowerBound(0.0);
    biomass.setUpperBound(100.0);

    MetabolicNetworkProbe network(model, "FbaWholeCellNetwork");
    network.addReaction("FbaATPUptake");
    network.addReaction("FbaATPMaintenance");
    network.addReaction("FbaBiomassFlux");
    network.setObjectiveReactionName("FbaBiomassFlux");
    network.setObjectiveSense("Maximize");
    network.setCompartment("cytosol");

    auto* state = new WholeCellState(model, "FbaWholeCellState");
    ASSERT_NE(state, nullptr);
    state->setCellMass(1.0e-15);
    state->setCellVolume(1.0e-3);
    state->setMoleculeCount("mRNA_geneA", 0);
    state->setMoleculeCount("mRNA_geneB", 0);
    state->setMoleculeCount("prot_geneA", 0);
    state->setMoleculeCount("prot_geneB", 0);
    state->setMoleculeCount("RNAP_free", 4);
    state->setMoleculeCount("ribosome_free", 6);
    state->setMetaboliteAmount("ATP", 0.0);

    fluxBalance->setMetabolicNetwork(&network);

    projection->setWholeCellState(state);
    projection->setFluxBalanceComponent(fluxBalance);
    projection->setObjectiveAsPathwayActivity("biomass_objective");
    projection->addMetaboliteProjection("FbaATPUptake", "ATP", 0.25, 0.0,
        MetabolicStateProjectionComponent::ProjectionUpdateMode::Accumulate);
    projection->addCompartmentMetaboliteProjection("FbaATPUptake", "cytosol", "ATP_c", 0.5, 0.0,
        MetabolicStateProjectionComponent::ProjectionUpdateMode::Turnover, 0.25);
    projection->addPathwayProjection("FbaBiomassFlux", "biomass_flux");

    allocation->setWholeCellState(state);
    allocation->setRnapCountKey("RNAP_free");
    allocation->setRibosomeCountKey("ribosome_free");
    allocation->setMRNASpeciesPrefix("mRNA_");
    allocation->setProteinSpeciesPrefix("prot_");

    transcription->setWholeCellState(state);
    transcription->setElongationRate(50.0);
    transcription->setMeanGeneLength(900.0);
    transcription->setBindingProbability(0.30);
    transcription->setTimeWindow(60.0);
    transcription->setMRNASpeciesPrefix("mRNA_");
    transcription->setRnapCountKey("RNAP_free");
    transcription->setRandomSeed(401u);

    translation->setWholeCellState(state);
    translation->setElongationRate(16.0);
    translation->setMeanProteinLength(300.0);
    translation->setTimeWindow(60.0);
    translation->setMRNASpeciesPrefix("mRNA_");
    translation->setProteinSpeciesPrefix("prot_");
    translation->setRibosomeCountKey("ribosome_free");
    translation->setRandomSeed(402u);

    growth->setWholeCellState(state);
    growth->setGrowthRate(0.0025);
    growth->setDeltaT(60.0);
    growth->setDensity(1000.0);
    growth->setEnergyMetaboliteKey("ATP");
    growth->setEnergyHalfSaturation(1.0);

    checkpoint->setWholeCellState(state);
    checkpoint->setDeltaT(60.0);
    checkpoint->setEnergyMetaboliteKey("ATP");
    checkpoint->setStarvationAtpThreshold(0.25);
    checkpoint->setCompartmentEnergyRegion("cytosol");
    checkpoint->setCompartmentEnergyMetaboliteKey("ATP_c");
    checkpoint->setCompartmentStarvationThreshold(0.5);
    checkpoint->setCriticalPathwayActivityKey("biomass_objective");
    checkpoint->setCriticalPathwayActivityThreshold(2.5);
    checkpoint->setDivisionMassThreshold(1.8e-15);
    checkpoint->setAdvanceWholeCellClock(true);

    fate->setWholeCellState(state);

    division->setWholeCellState(state);
    division->setDivisionMassThreshold(1.8e-15);
    division->setFtsZThreshold(0.0);
    division->setRandomSeed(403u);

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(480.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    model->getSimulation()->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_TRUE(fluxBalance->getLastSucceeded());
    EXPECT_TRUE(projection->getLastSucceeded());
    EXPECT_DOUBLE_EQ(state->getMetaboliteAmount("ATP"), 8.0);
    EXPECT_DOUBLE_EQ(state->getCompartmentMetaboliteAmount("cytosol", "ATP_c"), 7.1990966796875);
    EXPECT_DOUBLE_EQ(state->getPathwayActivity("biomass_objective"), 3.0);
    EXPECT_DOUBLE_EQ(state->getPathwayActivity("biomass_flux"), 3.0);
    EXPECT_GE(state->getMoleculeCount("mRNA_geneA") + state->getMoleculeCount("mRNA_geneB"), 1);
    EXPECT_GE(state->getMoleculeCount("prot_geneA") + state->getMoleculeCount("prot_geneB"), 1);
    EXPECT_DOUBLE_EQ(state->getCurrentTime(), 480.0);
    EXPECT_EQ(state->getGenerationCount(), division->getDivisionCount());
    EXPECT_EQ(state->getLifecyclePhase(), "growth");
    EXPECT_TRUE(state->isViable());
    EXPECT_GE(division->getDivisionCount(), 1);
}

TEST(SimulatorRuntimeTest, YeastDidacticWholeCellMvpCombinesGemInspiredMetabolismTransportAndLifecycle) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "YeastWholeCellEntity");
    auto* create = new Create(model, "YeastWholeCellClock");
    auto* fluxBalance = new MetabolicFluxBalance(model, "YeastWholeCellFluxBalance");
    auto* projection = new MetabolicStateProjectionComponent(model, "YeastWholeCellProjection");
    auto* exchange = new CompartmentExchangeComponent(model, "YeastWholeCellExchange");
    auto* allocation = new ResourceAllocationComponent(model, "YeastWholeCellAllocation");
    auto* transcription = new StochasticTranscription(model, "YeastWholeCellTranscription");
    auto* translation = new StochasticTranslation(model, "YeastWholeCellTranslation");
    auto* growth = new CellGrowthComponent(model, "YeastWholeCellGrowth");
    auto* checkpoint = new CellCycleCheckpointComponent(model, "YeastWholeCellCheckpoint");
    auto* fate = new CellFateDecisionComponent(model, "YeastWholeCellFate");
    auto* division = new CellDivisionEvent(model, "YeastWholeCellDivision");
    auto* steadySink = new Dispose(model, "YeastWholeCellSteadySink");
    auto* divisionSink = new Dispose(model, "YeastWholeCellDivisionSink");
    auto* starvedSink = new Dispose(model, "YeastWholeCellStarvedSink");
    auto* deadSink = new Dispose(model, "YeastWholeCellDeadSink");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(fluxBalance, nullptr);
    ASSERT_NE(projection, nullptr);
    ASSERT_NE(exchange, nullptr);
    ASSERT_NE(allocation, nullptr);
    ASSERT_NE(transcription, nullptr);
    ASSERT_NE(translation, nullptr);
    ASSERT_NE(growth, nullptr);
    ASSERT_NE(checkpoint, nullptr);
    ASSERT_NE(fate, nullptr);
    ASSERT_NE(division, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(0.0);
    create->setTimeBetweenCreationsExpression("60", Util::TimeUnit::second);
    create->setMaxCreations(8);
    create->connectTo(fluxBalance);
    fluxBalance->connectTo(projection);
    projection->connectTo(exchange);
    exchange->connectTo(allocation);
    allocation->connectTo(transcription);
    transcription->connectTo(translation);
    translation->connectTo(growth);
    growth->connectTo(checkpoint);
    checkpoint->connectTo(fate);
    fate->connectTo(steadySink);
    fate->connectTo(division);
    fate->connectTo(starvedSink);
    fate->connectTo(deadSink);
    division->connectTo(steadySink);
    division->connectTo(divisionSink);

    auto* glucoseCytosol = new BioSpecies(model, "YeastGLC_c_i");
    auto* oxygenMito = new BioSpecies(model, "YeastO2_m_i");
    auto* atpPool = new BioSpecies(model, "YeastATP_i");
    auto* ethanolCytosol = new BioSpecies(model, "YeastEtOH_c_i");
    ASSERT_NE(glucoseCytosol, nullptr);
    ASSERT_NE(oxygenMito, nullptr);
    ASSERT_NE(atpPool, nullptr);
    ASSERT_NE(ethanolCytosol, nullptr);
    glucoseCytosol->setInitialAmount(0.0);
    glucoseCytosol->setAmount(0.0);
    oxygenMito->setInitialAmount(0.0);
    oxygenMito->setAmount(0.0);
    atpPool->setInitialAmount(0.0);
    atpPool->setAmount(0.0);
    ethanolCytosol->setInitialAmount(0.0);
    ethanolCytosol->setAmount(0.0);

    MetabolicReactionProbe glucoseImport(model, "YeastGlucoseTransportFlux");
    glucoseImport.addProduct("YeastGLC_c_i", 1.0);
    glucoseImport.setLowerBound(6.0);
    glucoseImport.setUpperBound(6.0);

    MetabolicReactionProbe oxygenImport(model, "YeastOxygenTransportFlux");
    oxygenImport.addProduct("YeastO2_m_i", 1.0);
    oxygenImport.setLowerBound(0.0);
    oxygenImport.setUpperBound(2.0);

    MetabolicReactionProbe fermentation(model, "YeastFermentationFlux");
    fermentation.addReactant("YeastGLC_c_i", 1.0);
    fermentation.addProduct("YeastATP_i", 1.0);
    fermentation.addProduct("YeastEtOH_c_i", 1.0);
    fermentation.setLowerBound(0.0);
    fermentation.setUpperBound(100.0);

    MetabolicReactionProbe respiration(model, "YeastRespirationFlux");
    respiration.addReactant("YeastGLC_c_i", 1.0);
    respiration.addReactant("YeastO2_m_i", 1.0);
    respiration.addProduct("YeastATP_i", 3.0);
    respiration.setLowerBound(0.0);
    respiration.setUpperBound(100.0);

    MetabolicReactionProbe maintenance(model, "YeastMaintenanceFlux");
    maintenance.addReactant("YeastATP_i", 1.0);
    maintenance.setLowerBound(1.0);
    maintenance.setUpperBound(1.0);

    MetabolicReactionProbe ethanolExport(model, "YeastEthanolExportFlux");
    ethanolExport.addReactant("YeastEtOH_c_i", 1.0);
    ethanolExport.setLowerBound(0.0);
    ethanolExport.setUpperBound(100.0);

    MetabolicReactionProbe biomass(model, "YeastBiomassFlux");
    biomass.addReactant("YeastATP_i", 1.0);
    biomass.setLowerBound(0.0);
    biomass.setUpperBound(100.0);

    MetabolicNetworkProbe network(model, "YeastDidacticNetwork");
    network.addReaction("YeastGlucoseTransportFlux");
    network.addReaction("YeastOxygenTransportFlux");
    network.addReaction("YeastFermentationFlux");
    network.addReaction("YeastRespirationFlux");
    network.addReaction("YeastMaintenanceFlux");
    network.addReaction("YeastEthanolExportFlux");
    network.addReaction("YeastBiomassFlux");
    network.setObjectiveReactionName("YeastBiomassFlux");
    network.setObjectiveSense("Maximize");
    network.setCompartment("cell");

    auto* state = new WholeCellState(model, "YeastDidacticState");
    ASSERT_NE(state, nullptr);
    state->setCellMass(1.0e-15);
    state->setCellVolume(1.0e-3);
    state->setMoleculeCount("mRNA_HXT", 0);
    state->setMoleculeCount("mRNA_PFK", 0);
    state->setMoleculeCount("mRNA_ADH1", 0);
    state->setMoleculeCount("prot_HXT", 0);
    state->setMoleculeCount("prot_PFK", 0);
    state->setMoleculeCount("prot_ADH1", 0);
    state->setMoleculeCount("RNAP_free", 6);
    state->setMoleculeCount("ribosome_free", 8);
    state->setMetaboliteAmount("ATP", 0.0);
    state->setLifecyclePhase("newborn");

    fluxBalance->setMetabolicNetwork(&network);

    projection->setWholeCellState(state);
    projection->setFluxBalanceComponent(fluxBalance);
    projection->setObjectiveAsPathwayActivity("biomass_objective");
    projection->addCompartmentMetaboliteProjection("YeastGlucoseTransportFlux", "extracellular", "GLC_ext", 0.20, 0.0,
        MetabolicStateProjectionComponent::ProjectionUpdateMode::Accumulate);
    projection->addCompartmentMetaboliteProjection("YeastOxygenTransportFlux", "extracellular", "O2_ext", 0.25, 0.0,
        MetabolicStateProjectionComponent::ProjectionUpdateMode::Accumulate);
    projection->addCompartmentMetaboliteProjection("YeastFermentationFlux", "cytosol", "EtOH_c", 0.20, 0.0,
        MetabolicStateProjectionComponent::ProjectionUpdateMode::Accumulate);
    projection->addMetaboliteProjection("YeastFermentationFlux", "ATP", 0.15, 0.0,
        MetabolicStateProjectionComponent::ProjectionUpdateMode::Accumulate);
    projection->addCompartmentMetaboliteProjection("YeastFermentationFlux", "cytosol", "ATP_c", 0.15, 0.0,
        MetabolicStateProjectionComponent::ProjectionUpdateMode::Turnover, 0.20);
    projection->addMetaboliteProjection("YeastRespirationFlux", "ATP", 0.40, 0.0,
        MetabolicStateProjectionComponent::ProjectionUpdateMode::Accumulate);
    projection->addCompartmentMetaboliteProjection("YeastRespirationFlux", "mitochondria", "ATP_m", 0.50, 0.0,
        MetabolicStateProjectionComponent::ProjectionUpdateMode::Turnover, 0.20);
    projection->addPathwayProjection("YeastGlucoseTransportFlux", "glucose_transport_flux");
    projection->addPathwayProjection("YeastOxygenTransportFlux", "oxygen_transport_flux");
    projection->addPathwayProjection("YeastFermentationFlux", "fermentation_flux");
    projection->addPathwayProjection("YeastRespirationFlux", "respiration_flux");
    projection->addPathwayProjection("YeastEthanolExportFlux", "ethanol_export_flux");
    projection->addPathwayProjection("YeastBiomassFlux", "biomass_flux");

    exchange->setWholeCellState(state);
    exchange->addExchangeRule("glucose_import", "extracellular", "GLC_ext", "cytosol", "GLC_c", 1.0, 0.0,
        "glucose_transport_flux", 0.20, 2.0, true);
    exchange->addExchangeRule("oxygen_import", "extracellular", "O2_ext", "mitochondria", "O2_m", 1.0, 0.0,
        "oxygen_transport_flux", 0.50, 1.0, true);
    exchange->addExchangeRule("ethanol_export", "cytosol", "EtOH_c", "extracellular", "EtOH_ext", 1.0, 0.0,
        "ethanol_export_flux", 0.25, 1.5, true);

    allocation->setWholeCellState(state);
    allocation->setRnapCountKey("RNAP_free");
    allocation->setRibosomeCountKey("ribosome_free");
    allocation->setMRNASpeciesPrefix("mRNA_");
    allocation->setProteinSpeciesPrefix("prot_");

    transcription->setWholeCellState(state);
    transcription->setElongationRate(55.0);
    transcription->setMeanGeneLength(1200.0);
    transcription->setBindingProbability(0.35);
    transcription->setTimeWindow(60.0);
    transcription->setMRNASpeciesPrefix("mRNA_");
    transcription->setRnapCountKey("RNAP_free");
    transcription->setRandomSeed(601u);

    translation->setWholeCellState(state);
    translation->setElongationRate(18.0);
    translation->setMeanProteinLength(420.0);
    translation->setTimeWindow(60.0);
    translation->setMRNASpeciesPrefix("mRNA_");
    translation->setProteinSpeciesPrefix("prot_");
    translation->setRibosomeCountKey("ribosome_free");
    translation->setRandomSeed(602u);

    growth->setWholeCellState(state);
    growth->setGrowthRate(0.0027);
    growth->setDeltaT(60.0);
    growth->setDensity(1000.0);
    growth->setEnergyMetaboliteKey("ATP");
    growth->setEnergyHalfSaturation(1.5);

    checkpoint->setWholeCellState(state);
    checkpoint->setDeltaT(60.0);
    checkpoint->setEnergyMetaboliteKey("ATP");
    checkpoint->setStarvationAtpThreshold(0.50);
    checkpoint->setCompartmentEnergyRegion("cytosol");
    checkpoint->setCompartmentEnergyMetaboliteKey("ATP_c");
    checkpoint->setCompartmentStarvationThreshold(0.40);
    checkpoint->setCriticalPathwayActivityKey("biomass_objective");
    checkpoint->setCriticalPathwayActivityThreshold(6.0);
    checkpoint->setDivisionMassThreshold(1.75e-15);
    checkpoint->setAdvanceWholeCellClock(true);

    fate->setWholeCellState(state);

    division->setWholeCellState(state);
    division->setDivisionMassThreshold(1.75e-15);
    division->setFtsZThreshold(0.0);
    division->setRandomSeed(603u);

    model->getSimulation()->setNumberOfReplications(1);
    model->getSimulation()->setReplicationLength(480.0, Util::TimeUnit::second);
    model->getSimulation()->setReplicationReportBaseTimeUnit(Util::TimeUnit::second);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    model->getSimulation()->start();

    ASSERT_TRUE(model->getTracer()->errorMessages()->empty()) << JoinTraceErrors(model);
    EXPECT_TRUE(fluxBalance->getLastSucceeded());
    EXPECT_TRUE(projection->getLastSucceeded());
    EXPECT_EQ(exchange->getExchangeRuleCount(), 3u);
    EXPECT_DOUBLE_EQ(fluxBalance->getLastObjectiveValue(), 9.0);
    EXPECT_GT(state->getMetaboliteAmount("ATP"), 0.0);
    EXPECT_GT(state->getCompartmentMetaboliteAmount("cytosol", "GLC_c"), 0.0);
    EXPECT_GT(state->getCompartmentMetaboliteAmount("mitochondria", "O2_m"), 0.0);
    EXPECT_GT(state->getCompartmentMetaboliteAmount("extracellular", "EtOH_ext"), 0.0);
    EXPECT_DOUBLE_EQ(state->getPathwayActivity("fermentation_flux"), 4.0);
    EXPECT_DOUBLE_EQ(state->getPathwayActivity("respiration_flux"), 2.0);
    EXPECT_DOUBLE_EQ(state->getPathwayActivity("biomass_flux"), 9.0);
    EXPECT_DOUBLE_EQ(state->getCurrentTime(), 480.0);
    EXPECT_TRUE(state->isViable());
    EXPECT_EQ(state->getLifecyclePhase(), "growth");
    EXPECT_GE(division->getDivisionCount(), 1);
}

TEST(SimulatorRuntimeTest, BioNetworkExplicitMembersSurviveModelCheckWhenNetworkIsReferenced) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* entityType = new EntityType(model, "BioCheckEntity");
    auto* create = new Create(model, "BioCheckCreate");
    auto* owner = new AssignProbe(model, "BioCheckOwner");
    auto* dispose = new Dispose(model, "BioCheckDispose");
    ASSERT_NE(entityType, nullptr);
    ASSERT_NE(create, nullptr);
    ASSERT_NE(owner, nullptr);
    ASSERT_NE(dispose, nullptr);

    create->setEntityType(entityType);
    create->setFirstCreation(2.0);
    create->setTimeBetweenCreationsExpression("2");
    create->setMaxCreations(1);
    create->connectTo(owner);
    owner->connectTo(dispose);

    BioSpeciesProbe substrate(model, "CheckedSubstrate");
    substrate.setInitialAmount(5.0);
    substrate.setAmount(5.0);
    BioSpeciesProbe product(model, "CheckedProduct");
    product.setInitialAmount(0.0);
    product.setAmount(0.0);
    BioSpeciesProbe enzyme(model, "CheckedEnzyme");
    enzyme.setInitialAmount(2.0);
    enzyme.setAmount(2.0);
    enzyme.setConstant(true);

    BioParameter kForward(model, "CheckedKForward");
    kForward.setValue(0.25);

    BioReactionProbe reaction(model, "CheckedReaction");
    reaction.addReactant("CheckedSubstrate", 1.0);
    reaction.addProduct("CheckedProduct", 1.0);
    reaction.addModifier("CheckedEnzyme");
    reaction.setKineticLawExpression("CheckedKForward * CheckedEnzyme * CheckedSubstrate");

    BioNetworkProbe network(model, "CheckedNetwork");
    network.addSpecies("CheckedSubstrate");
    network.addSpecies("CheckedProduct");
    network.addSpecies("CheckedEnzyme");
    network.addReaction("CheckedReaction");
    network.setStartTime(0.0);
    network.setStopTime(1.0);
    network.setStepSize(0.1);
    owner->AttachEditableDataDefinitionProbe("BioNetwork", &network);

    ASSERT_TRUE(model->check()) << JoinTraceErrors(model);
    EXPECT_NE(model->getDataManager()->getDataDefinition(Util::TypeOf<BioNetwork>(), "CheckedNetwork"), nullptr);
    EXPECT_NE(model->getDataManager()->getDataDefinition(Util::TypeOf<BioReaction>(), "CheckedReaction"), nullptr);
    EXPECT_NE(model->getDataManager()->getDataDefinition(Util::TypeOf<BioSpecies>(), "CheckedSubstrate"), nullptr);
    EXPECT_NE(model->getDataManager()->getDataDefinition(Util::TypeOf<BioSpecies>(), "CheckedProduct"), nullptr);
    EXPECT_NE(model->getDataManager()->getDataDefinition(Util::TypeOf<BioSpecies>(), "CheckedEnzyme"), nullptr);
    EXPECT_NE(model->getDataManager()->getDataDefinition(Util::TypeOf<BioParameter>(), "CheckedKForward"), nullptr);

    std::string errorMessage;
    ASSERT_TRUE(network.CheckProbe(errorMessage)) << errorMessage;
    ASSERT_TRUE(network.simulate(errorMessage)) << errorMessage;
    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_LT(substrate.getAmount(), 5.0);
    EXPECT_GT(product.getAmount(), 0.0);
    EXPECT_DOUBLE_EQ(enzyme.getAmount(), 2.0);
}

TEST(SimulatorRuntimeTest, BioNetworkRejectsKineticLawSpeciesOutsideMembership) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setAmount(0.0);
    BioSpeciesProbe c(model, "C");
    c.setAmount(2.0);

    BioReactionProbe reaction(model, "ModifierReaction");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.addModifier("C");
    reaction.setKineticLawExpression("C * A");

    std::string reactionError;
    ASSERT_TRUE(reaction.CheckProbe(reactionError)) << reactionError;

    BioNetworkProbe network(model, "ScopedKineticLawNetwork");
    network.addSpecies("A");
    network.addSpecies("B");
    network.addReaction("ModifierReaction");

    std::string errorMessage;
    EXPECT_FALSE(network.simulate(0.0, 1.0, 0.1, errorMessage));
    EXPECT_NE(errorMessage.find("C"), std::string::npos);
    EXPECT_NE(errorMessage.find("modifier"), std::string::npos);
    EXPECT_EQ(network.getLastStatus(), "Failed");
}

TEST(SimulatorRuntimeTest, BioReactionRejectsKineticLawSpeciesOutsideFormalParticipants) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setAmount(0.0);
    BioSpeciesProbe c(model, "C");
    c.setAmount(2.0);

    BioReactionProbe reaction(model, "UnscopedKineticSpeciesReaction");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setKineticLawExpression("C * A");

    std::string errorMessage;
    EXPECT_FALSE(reaction.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("C"), std::string::npos);
    EXPECT_NE(errorMessage.find("reactant, product, or modifier"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioNetworkRejectsKineticLawSpeciesOutsideReactionParticipants) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setAmount(0.0);
    BioSpeciesProbe c(model, "C");
    c.setAmount(2.0);

    BioReactionProbe reaction(model, "NetworkScopedButReactionUnscoped");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setKineticLawExpression("C * A");

    BioNetworkProbe network(model, "FormalParticipantNetwork");
    network.addSpecies("A");
    network.addSpecies("B");
    network.addSpecies("C");
    network.addReaction("NetworkScopedButReactionUnscoped");

    std::string errorMessage;
    EXPECT_FALSE(network.simulate(0.0, 1.0, 0.1, errorMessage));
    EXPECT_NE(errorMessage.find("C"), std::string::npos);
    EXPECT_NE(errorMessage.find("reactant, product, or modifier"), std::string::npos);
    EXPECT_EQ(network.getLastStatus(), "Failed");
}

TEST(SimulatorRuntimeTest, BioReactionRejectsReverseKineticLawSpeciesOutsideFormalParticipants) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setAmount(0.0);
    BioSpeciesProbe c(model, "C");
    c.setAmount(2.0);

    BioReactionProbe reaction(model, "UnscopedReverseKineticSpeciesReaction");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setKineticLawExpression("A");
    reaction.setReverseKineticLawExpression("C * B");
    reaction.setReversible(true);

    std::string errorMessage;
    EXPECT_FALSE(reaction.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("C"), std::string::npos);
    EXPECT_NE(errorMessage.find("reverseKineticLawExpression"), std::string::npos);
    EXPECT_NE(errorMessage.find("reactant, product, or modifier"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioNetworkRejectsReverseKineticLawSpeciesOutsideReactionParticipants) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setAmount(10.0);
    BioSpeciesProbe b(model, "B");
    b.setAmount(0.0);
    BioSpeciesProbe c(model, "C");
    c.setAmount(2.0);

    BioReactionProbe reaction(model, "NetworkScopedButReverseReactionUnscoped");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.setKineticLawExpression("A");
    reaction.setReverseKineticLawExpression("C * B");
    reaction.setReversible(true);

    BioNetworkProbe network(model, "ReverseFormalParticipantNetwork");
    network.addSpecies("A");
    network.addSpecies("B");
    network.addSpecies("C");
    network.addReaction("NetworkScopedButReverseReactionUnscoped");

    std::string errorMessage;
    EXPECT_FALSE(network.simulate(0.0, 1.0, 0.1, errorMessage));
    EXPECT_NE(errorMessage.find("C"), std::string::npos);
    EXPECT_NE(errorMessage.find("reverseKineticLawExpression"), std::string::npos);
    EXPECT_NE(errorMessage.find("reactant, product, or modifier"), std::string::npos);
    EXPECT_EQ(network.getLastStatus(), "Failed");
}

TEST(SimulatorRuntimeTest, BioReactionRejectsMissingModifierSpecies) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    BioSpeciesProbe b(model, "B");

    BioReactionProbe reaction(model, "MissingModifierReaction");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("B", 1.0);
    reaction.addModifier("MissingE");

    std::string errorMessage;
    EXPECT_FALSE(reaction.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("MissingE"), std::string::npos);
    EXPECT_NE(errorMessage.find("modifier"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioNetworkPersistencePreservesExplicitMembership) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioNetworkProbe source(model, "PersistedScopedNetwork");
    source.addSpecies("A");
    source.addSpecies("B");
    source.addReaction("A_to_B");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    BioNetworkProbe loaded(model, "LoadedScopedNetwork");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));

    ASSERT_EQ(loaded.getSpeciesNames().size(), 2u);
    EXPECT_EQ(loaded.getSpeciesNames()[0], "A");
    EXPECT_EQ(loaded.getSpeciesNames()[1], "B");
    ASSERT_EQ(loaded.getReactionNames().size(), 1u);
    EXPECT_EQ(loaded.getReactionNames()[0], "A_to_B");
}

TEST(SimulatorRuntimeTest, BioNetworkRejectsMissingExplicitMembers) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioNetworkProbe network(model, "InvalidScopedNetwork");
    network.addSpecies("MissingA");
    network.addReaction("MissingReaction");

    std::string errorMessage;
    EXPECT_FALSE(network.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("MissingA"), std::string::npos);
    EXPECT_NE(errorMessage.find("MissingReaction"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioNetworkPreservesBoundaryAndConstantSpeciesDuringSimulation) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe source(model, "Source");
    source.setInitialAmount(10.0);
    source.setAmount(10.0);
    source.setBoundaryCondition(true);

    BioSpeciesProbe product(model, "Product");
    product.setInitialAmount(0.0);
    product.setAmount(0.0);
    product.setConstant(true);

    BioReactionProbe reaction(model, "Source_to_Product");
    reaction.addReactant("Source", 1.0);
    reaction.addProduct("Product", 1.0);
    reaction.setRateConstant(0.5);

    BioNetworkProbe network(model, "BoundaryConstantNetwork");
    std::string errorMessage;
    ASSERT_TRUE(network.simulate(0.0, 1.0, 0.1, errorMessage)) << errorMessage;

    EXPECT_EQ(network.getLastStatus(), "Completed");
    EXPECT_DOUBLE_EQ(source.getAmount(), 10.0);
    EXPECT_DOUBLE_EQ(product.getAmount(), 0.0);
    EXPECT_NE(network.getLastResponsePayload().find("\"Source\":10"), std::string::npos);
    EXPECT_NE(network.getLastResponsePayload().find("\"Product\":0"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioNetworkRejectsMissingSpeciesReferences) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe a(model, "A");
    a.setAmount(10.0);
    BioReactionProbe reaction(model, "InvalidReaction");
    reaction.addReactant("A", 1.0);
    reaction.addProduct("MissingB", 1.0);
    reaction.setRateConstant(0.1);

    BioNetworkProbe network(model, "InvalidNetwork");
    std::string errorMessage;
    EXPECT_FALSE(network.simulate(0.0, 1.0, 0.1, errorMessage));
    EXPECT_NE(errorMessage.find("MissingB"), std::string::npos);
    EXPECT_EQ(network.getLastStatus(), "Failed");
}

TEST(SimulatorRuntimeTest, GeneticCircuitPartPersistenceAndValidation) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe gfp(model, "GFP");

    GeneticCircuitPartProbe source(model, "pLac");
    source.setPartType("Promoter");
    source.setSequence("TTTACACTTTATGCTTCCGGCTCGTATAATGTGTGGA");
    source.setProductSpeciesName("GFP");
    source.setCopyNumber(15.0);
    source.setBasalExpressionRate(0.05);
    source.setDegradationRate(0.01);

    std::string errorMessage;
    ASSERT_TRUE(source.CheckProbe(errorMessage)) << errorMessage;

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    GeneticCircuitPartProbe loaded(model, "loadedPart");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getName(), "pLac");
    EXPECT_EQ(loaded.getPartType(), "Promoter");
    EXPECT_EQ(loaded.getProductSpeciesName(), "GFP");
    EXPECT_DOUBLE_EQ(loaded.getCopyNumber(), 15.0);
    EXPECT_DOUBLE_EQ(loaded.getBasalExpressionRate(), 0.05);
}

TEST(SimulatorRuntimeTest, GeneticCircuitPartShowClassifiesRoleAndSequenceLength) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    GeneticCircuitPartProbe part(model, "pLac");
    part.setPartType("TATA box");
    part.setSequence("TTTACACTTTATGCTTCCGGCTCGTATAATGTGTGGA");
    part.setCopyNumber(2.0);
    part.setBasalExpressionRate(0.5);
    part.setDegradationRate(0.01);

    const std::string shown = part.show();
    EXPECT_NE(shown.find("role=\"Pre-gene regulatory\""), std::string::npos);
    EXPECT_NE(shown.find("sequenceLength=37"), std::string::npos);
    EXPECT_NE(shown.find("partType=\"TATA box\""), std::string::npos);
}

TEST(SimulatorRuntimeTest, GeneticCircuitShowSummarizesPartRolesAndRegulatoryLinks) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe lacI(model, "LacI");
    BioSpeciesProbe gfp(model, "GFP");

    GeneticCircuitPartProbe promoter(model, "pLac");
    promoter.setPartType("Promoter");
    promoter.setProductSpeciesName("GFP");

    GeneticCircuitPartProbe rbs(model, "RBS1");
    rbs.setPartType("RBS");
    rbs.setProductSpeciesName("GFP");

    GeneticCircuitPartProbe cds(model, "GFP_cds");
    cds.setPartType("CDS");
    cds.setProductSpeciesName("GFP");

    GeneticCircuitPartProbe terminator(model, "T1");
    terminator.setPartType("Terminator");

    GeneticRegulationProbe regulation(model, "LacI_represses_pLac");
    regulation.setRegulatorSpeciesName("LacI");
    regulation.setTargetPartName("pLac");
    regulation.setRegulationType("Repression");
    regulation.setHillCoefficient(2.0);
    regulation.setDissociationConstant(1.0);
    regulation.setMaxFoldChange(1.0);
    regulation.setLeakiness(0.0);

    GeneticCircuitProbe circuit(model, "Reporter");
    circuit.addPart("pLac");
    circuit.addPart("RBS1");
    circuit.addPart("GFP_cds");
    circuit.addPart("T1");
    circuit.addRegulation("LacI_represses_pLac");

    const std::string shown = circuit.show();
    EXPECT_NE(shown.find("partCount=4"), std::string::npos);
    EXPECT_NE(shown.find("regulationCount=1"), std::string::npos);
    EXPECT_NE(shown.find("Pre-gene regulatory=1"), std::string::npos);
    EXPECT_NE(shown.find("Translation initiation=1"), std::string::npos);
    EXPECT_NE(shown.find("Coding=1"), std::string::npos);
    EXPECT_NE(shown.find("Termination=1"), std::string::npos);
    EXPECT_NE(shown.find("LacI->pLac:Repression"), std::string::npos);
}

TEST(SimulatorRuntimeTest, GeneticRegulationRejectsMissingReferencesAndPersists) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe lacI(model, "LacI");
    GeneticCircuitPartProbe target(model, "pTet");
    target.setPartType("Promoter");

    GeneticRegulationProbe regulation(model, "LacI_represses_pTet");
    regulation.setRegulatorSpeciesName("LacI");
    regulation.setTargetPartName("pTet");
    regulation.setRegulationType("Repression");
    regulation.setHillCoefficient(2.0);
    regulation.setDissociationConstant(12.5);
    regulation.setMaxFoldChange(25.0);
    regulation.setLeakiness(0.05);

    std::string errorMessage;
    ASSERT_TRUE(regulation.CheckProbe(errorMessage)) << errorMessage;

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    regulation.SaveInstanceProbe(&fields, true);

    GeneticRegulationProbe loaded(model, "loadedRegulation");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getName(), "LacI_represses_pTet");
    EXPECT_EQ(loaded.getRegulationType(), "Repression");
    EXPECT_DOUBLE_EQ(loaded.getHillCoefficient(), 2.0);

    GeneticRegulationProbe invalid(model, "InvalidRegulation");
    invalid.setRegulatorSpeciesName("MissingTF");
    invalid.setTargetPartName("MissingPart");
    invalid.setRegulationType("Unsupported");
    invalid.setHillCoefficient(0.0);
    invalid.setDissociationConstant(0.0);
    invalid.setLeakiness(2.0);

    errorMessage.clear();
    EXPECT_FALSE(invalid.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("MissingTF"), std::string::npos);
    EXPECT_NE(errorMessage.find("MissingPart"), std::string::npos);
    EXPECT_NE(errorMessage.find("regulationType"), std::string::npos);
}

TEST(SimulatorRuntimeTest, MetabolicReactionValidatesBoundsAndPersistence) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe glucose(model, "Glucose");
    BioSpeciesProbe pyruvate(model, "Pyruvate");

    MetabolicReactionProbe source(model, "GlycolysisStep");
    source.addReactant("Glucose", 1.0);
    source.addProduct("Pyruvate", 2.0);
    source.setLowerBound(0.0);
    source.setUpperBound(1000.0);
    source.setObjectiveCoefficient(0.0);
    source.setGeneRule("geneA and geneB");

    std::string errorMessage;
    ASSERT_TRUE(source.CheckProbe(errorMessage)) << errorMessage;

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    MetabolicReactionProbe loaded(model, "loadedMetabolicReaction");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    ASSERT_EQ(loaded.getReactants().size(), 1u);
    ASSERT_EQ(loaded.getProducts().size(), 1u);
    EXPECT_EQ(loaded.getReactants()[0].speciesName, "Glucose");
    EXPECT_EQ(loaded.getProducts()[0].speciesName, "Pyruvate");
    EXPECT_DOUBLE_EQ(loaded.getProducts()[0].stoichiometry, 2.0);
    EXPECT_DOUBLE_EQ(loaded.getUpperBound(), 1000.0);
    EXPECT_EQ(loaded.getGeneRule(), "geneA and geneB");

    MetabolicReactionProbe invalid(model, "InvalidMetabolicReaction");
    invalid.addReactant("MissingMetabolite", 1.0);
    invalid.setLowerBound(10.0);
    invalid.setUpperBound(5.0);
    invalid.setReversible(false);

    errorMessage.clear();
    EXPECT_FALSE(invalid.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("MissingMetabolite"), std::string::npos);
    EXPECT_NE(errorMessage.find("upperBound >= lowerBound"), std::string::npos);
}

TEST(SimulatorRuntimeTest, GeneticCircuitValidatesMembershipAndPersistence) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe gfp(model, "GFP");
    BioSpeciesProbe lacI(model, "LacI");

    GeneticCircuitPartProbe promoter(model, "pLac");
    promoter.setPartType("Promoter");
    promoter.setProductSpeciesName("GFP");

    GeneticCircuitPartProbe cds(model, "lacI_cds");
    cds.setPartType("CDS");
    cds.setProductSpeciesName("LacI");

    GeneticRegulationProbe regulation(model, "LacI_represses_pLac");
    regulation.setRegulatorSpeciesName("LacI");
    regulation.setTargetPartName("pLac");
    regulation.setRegulationType("Repression");

    GeneticCircuitProbe source(model, "ToggleHalf");
    source.addPart("pLac");
    source.addPart("lacI_cds");
    source.addRegulation("LacI_represses_pLac");
    source.setHostOrganism("E.coli");
    source.setCompartment("cytosol");

    std::string errorMessage;
    ASSERT_TRUE(source.CheckProbe(errorMessage)) << errorMessage;

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    GeneticCircuitProbe loaded(model, "LoadedCircuit");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    ASSERT_EQ(loaded.getPartNames().size(), 2u);
    ASSERT_EQ(loaded.getRegulationNames().size(), 1u);
    EXPECT_EQ(loaded.getPartNames()[0], "pLac");
    EXPECT_EQ(loaded.getRegulationNames()[0], "LacI_represses_pLac");
    EXPECT_EQ(loaded.getHostOrganism(), "E.coli");
    EXPECT_EQ(loaded.getCompartment(), "cytosol");

    GeneticCircuitProbe invalid(model, "InvalidCircuit");
    invalid.addPart("MissingPart");
    invalid.addRegulation("MissingRegulation");
    errorMessage.clear();
    EXPECT_FALSE(invalid.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("MissingPart"), std::string::npos);
    EXPECT_NE(errorMessage.find("MissingRegulation"), std::string::npos);
}

TEST(SimulatorRuntimeTest, MetabolicNetworkValidatesMembershipAndPersistence) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    BioSpeciesProbe glucose(model, "Glucose");
    BioSpeciesProbe oxygen(model, "Oxygen");
    BioSpeciesProbe biomass(model, "Biomass");

    MetabolicReactionProbe glycolysis(model, "Glycolysis");
    glycolysis.addReactant("Glucose", 1.0);
    glycolysis.addProduct("Biomass", 1.0);

    MetabolicReactionProbe respiration(model, "Respiration");
    respiration.addReactant("Oxygen", 1.0);
    respiration.addProduct("Biomass", 1.0);

    MetabolicNetworkProbe source(model, "CoreMetabolism");
    source.addReaction("Glycolysis");
    source.addReaction("Respiration");
    source.addExchangeSpecies("Glucose");
    source.addExchangeSpecies("Oxygen");
    source.setObjectiveReactionName("Glycolysis");
    source.setObjectiveSense("Maximize");
    source.setCompartment("cytosol");

    std::string errorMessage;
    ASSERT_TRUE(source.CheckProbe(errorMessage)) << errorMessage;

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    MetabolicNetworkProbe loaded(model, "LoadedMetabolicNetwork");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    ASSERT_EQ(loaded.getReactionNames().size(), 2u);
    ASSERT_EQ(loaded.getExchangeSpeciesNames().size(), 2u);
    EXPECT_EQ(loaded.getReactionNames()[0], "Glycolysis");
    EXPECT_EQ(loaded.getExchangeSpeciesNames()[1], "Oxygen");
    EXPECT_EQ(loaded.getObjectiveReactionName(), "Glycolysis");
    EXPECT_EQ(loaded.getObjectiveSense(), "Maximize");

    MetabolicNetworkProbe invalid(model, "InvalidMetabolicNetwork");
    invalid.addReaction("MissingReaction");
    invalid.addExchangeSpecies("MissingSpecies");
    invalid.setObjectiveReactionName("MissingObjective");
    invalid.setObjectiveSense("Unsupported");
    errorMessage.clear();
    EXPECT_FALSE(invalid.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("MissingReaction"), std::string::npos);
    EXPECT_NE(errorMessage.find("MissingSpecies"), std::string::npos);
    EXPECT_NE(errorMessage.find("MissingObjective"), std::string::npos);
    EXPECT_NE(errorMessage.find("objectiveSense"), std::string::npos);
}

TEST(SimulatorRuntimeTest, BioPluginsAreAvailableThroughDummyConnector) {
    PluginConnectorDummyImpl1 connector;

    std::unique_ptr<Plugin> speciesPlugin(connector.connect("biospecies.so"));
    std::unique_ptr<Plugin> parameterPlugin(connector.connect("bioparameter.so"));
    std::unique_ptr<Plugin> reactionPlugin(connector.connect("bioreaction.so"));
    std::unique_ptr<Plugin> networkPlugin(connector.connect("bionetwork.so"));
    std::unique_ptr<Plugin> simulatePlugin(connector.connect("biosimulate.so"));
    std::unique_ptr<Plugin> projectionPlugin(connector.connect("biostateprojectioncomponent.so"));
    std::unique_ptr<Plugin> metabolicReactionPlugin(connector.connect("metabolicreaction.so"));
    std::unique_ptr<Plugin> metabolicNetworkPlugin(connector.connect("metabolicnetwork.so"));
    std::unique_ptr<Plugin> fluxBalancePlugin(connector.connect("metabolicfluxbalance.so"));
    std::unique_ptr<Plugin> metabolicProjectionPlugin(connector.connect("metabolicstateprojectioncomponent.so"));
    std::unique_ptr<Plugin> checkpointPlugin(connector.connect("cellcyclecheckpointcomponent.so"));
    std::unique_ptr<Plugin> fatePlugin(connector.connect("cellfatedecisioncomponent.so"));
    std::unique_ptr<Plugin> exchangePlugin(connector.connect("compartmentexchangecomponent.so"));
    std::unique_ptr<Plugin> compartmentPlugin(connector.connect("biocompartment.so"));
    std::unique_ptr<Plugin> eukaryoticCyclePlugin(connector.connect("eukaryoticcellcyclecomponent.so"));
    std::unique_ptr<Plugin> pathwayStressPlugin(connector.connect("pathwaystressresponsecomponent.so"));

    ASSERT_NE(speciesPlugin, nullptr);
    ASSERT_NE(parameterPlugin, nullptr);
    ASSERT_NE(reactionPlugin, nullptr);
    ASSERT_NE(networkPlugin, nullptr);
    ASSERT_NE(simulatePlugin, nullptr);
    ASSERT_NE(projectionPlugin, nullptr);
    ASSERT_NE(metabolicReactionPlugin, nullptr);
    ASSERT_NE(metabolicNetworkPlugin, nullptr);
    ASSERT_NE(fluxBalancePlugin, nullptr);
    ASSERT_NE(metabolicProjectionPlugin, nullptr);
    ASSERT_NE(checkpointPlugin, nullptr);
    ASSERT_NE(fatePlugin, nullptr);
    ASSERT_NE(exchangePlugin, nullptr);
    ASSERT_NE(compartmentPlugin, nullptr);
    ASSERT_NE(eukaryoticCyclePlugin, nullptr);
    ASSERT_NE(pathwayStressPlugin, nullptr);
    EXPECT_EQ(speciesPlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<BioSpecies>());
    EXPECT_EQ(parameterPlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<BioParameter>());
    EXPECT_EQ(reactionPlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<BioReaction>());
    EXPECT_EQ(networkPlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<BioNetwork>());
    EXPECT_EQ(simulatePlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<BioSimulate>());
    EXPECT_EQ(projectionPlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<BioStateProjectionComponent>());
    EXPECT_EQ(metabolicReactionPlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<MetabolicReaction>());
    EXPECT_EQ(metabolicNetworkPlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<MetabolicNetwork>());
    EXPECT_EQ(fluxBalancePlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<MetabolicFluxBalance>());
    EXPECT_EQ(metabolicProjectionPlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<MetabolicStateProjectionComponent>());
    EXPECT_EQ(checkpointPlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<CellCycleCheckpointComponent>());
    EXPECT_EQ(fatePlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<CellFateDecisionComponent>());
    EXPECT_EQ(exchangePlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<CompartmentExchangeComponent>());
    EXPECT_EQ(compartmentPlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<BioCompartment>());
    EXPECT_EQ(eukaryoticCyclePlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<EukaryoticCellCycleComponent>());
    EXPECT_EQ(pathwayStressPlugin->getPluginInfo()->getPluginTypename(), Util::TypeOf<PathwayStressResponseComponent>());
}

bool RscriptAvailableForRuntimeTest() {
    return std::system("Rscript --version >/dev/null 2>&1") == 0;
}

void CleanupRRunnerArtifacts(const RSimulatorRunner& runner) {
    Util::FileDelete(runner.getLastScriptFilename());
    Util::FileDelete(runner.getLastResponseFilename());
    const std::string response = runner.getLastResponseFilename();
    const std::string suffix = ".stdout";
    if (response.size() >= suffix.size() && response.substr(response.size() - suffix.size()) == suffix) {
        Util::FileDelete(response.substr(0, response.size() - suffix.size()) + ".stderr");
    }
}

TEST(SimulatorRuntimeTest, RSimulatorRunnerDefaultsExposeConfigurationAndResults) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RSimulatorRunnerProbe runner(model, "RDefaults");

    EXPECT_EQ(runner.getRExecutable(), "Rscript");
    EXPECT_EQ(runner.getWorkingDirectory(), "");
    EXPECT_EQ(runner.getPreludeScript(), "");
    EXPECT_EQ(runner.getCommand(), "");
    EXPECT_EQ(runner.getLastStatus(), "Idle");
    EXPECT_EQ(runner.getLastExitCode(), -1);
    EXPECT_EQ(runner.getLastStdout(), "");
    EXPECT_EQ(runner.getLastStderr(), "");
    EXPECT_EQ(runner.getLastResponsePayload(), "");
    EXPECT_EQ(runner.getLastScriptFilename(), "");
    EXPECT_EQ(runner.getLastResponseFilename(), "");
    EXPECT_GE(runner.getSimulationControls()->size(), 11u);
}

TEST(SimulatorRuntimeTest, RSimulatorRunnerPluginInformationDeclaresRDependency) {
    std::unique_ptr<GenesysKernel::PluginInformation> info(RSimulatorRunner::GetPluginInformation());

    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->getPluginTypename(), Util::TypeOf<RSimulatorRunner>());
    EXPECT_EQ(info->getCategory(), "ExternalIntegration");
    EXPECT_NE(info->getDescriptionHelp().find("Rscript --vanilla"), std::string::npos);
    ASSERT_TRUE(info->hasSystemDependencies());
    ASSERT_NE(info->getSystemDependencies(), nullptr);

    bool foundR = false;
    for (const SystemDependency& dependency : *info->getSystemDependencies()) {
        if (dependency.getOS() == SystemDependency::OS::Linux && dependency.getName() == "R") {
            foundR = true;
            EXPECT_EQ(dependency.getInstallCommand(), "sudo apt install -y r-base");
            EXPECT_EQ(dependency.getCheckCommand(), "Rscript --version");
        }
    }
    EXPECT_TRUE(foundR);
}

TEST(SimulatorRuntimeTest, RSimulatorRunnerCheckRejectsInvalidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RSimulatorRunnerProbe emptyFields(model, "RCheckEmpty");
    emptyFields.setRExecutable("");
    emptyFields.setCommand("");

    std::string emptyFieldsError;
    EXPECT_FALSE(emptyFields.CheckProbe(emptyFieldsError));
    EXPECT_NE(emptyFieldsError.find("non-empty RExecutable"), std::string::npos);
    EXPECT_NE(emptyFieldsError.find("non-empty command"), std::string::npos);

    RSimulatorRunnerProbe missingWorkingDir(model, "RCheckMissingWorkingDir");
    missingWorkingDir.setCommand("cat('ok')");
    missingWorkingDir.setWorkingDirectory("/definitely/missing/genesys/r/workdir");
    std::string workingDirError;
    EXPECT_FALSE(missingWorkingDir.CheckProbe(workingDirError));
    EXPECT_NE(workingDirError.find("workingDirectory must exist"), std::string::npos);
}

TEST(SimulatorRuntimeTest, RSimulatorRunnerPersistenceRoundTripPreservesConfigurationAndResults) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RSimulatorRunnerProbe source(model, "RPersistSource");
    source.setRExecutable("/usr/bin/Rscript");
    source.setWorkingDirectory("/tmp");
    source.setPreludeScript("x <- 40");
    source.setCommand("cat(x + 2, '\\n')");
    source.setLastStatus("Completed");
    source.setLastExitCode(0);
    source.setLastStdout("42\n");
    source.setLastStderr("");
    source.setLastResponsePayload("42\n");
    source.setLastScriptFilename("/tmp/genesys_r_test.R");
    source.setLastResponseFilename("/tmp/genesys_r_test.stdout");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    RSimulatorRunnerProbe loaded(model, "RPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getRExecutable(), "/usr/bin/Rscript");
    EXPECT_EQ(loaded.getWorkingDirectory(), "/tmp");
    EXPECT_EQ(loaded.getPreludeScript(), "x <- 40");
    EXPECT_EQ(loaded.getCommand(), "cat(x + 2, '\\n')");
    EXPECT_EQ(loaded.getLastStatus(), "Completed");
    EXPECT_EQ(loaded.getLastExitCode(), 0);
    EXPECT_EQ(loaded.getLastStdout(), "42\n");
    EXPECT_EQ(loaded.getLastStderr(), "");
    EXPECT_EQ(loaded.getLastResponsePayload(), "42\n");
    EXPECT_EQ(loaded.getLastScriptFilename(), "/tmp/genesys_r_test.R");
    EXPECT_EQ(loaded.getLastResponseFilename(), "/tmp/genesys_r_test.stdout");
}

TEST(SimulatorRuntimeTest, RSimulatorRunnerShowIncludesObservabilityFields) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RSimulatorRunnerProbe runner(model, "RShow");
    runner.setWorkingDirectory("/tmp");
    runner.setCommand("cat('ok')");
    runner.setPreludeScript("x <- 1");
    runner.setLastStatus("Completed");
    runner.setLastExitCode(0);
    runner.setLastStdout("ok");
    runner.setLastStderr("");
    runner.setLastResponsePayload("ok");
    runner.setLastScriptFilename("/tmp/rshow.R");
    runner.setLastResponseFilename("/tmp/rshow.stdout");

    const std::string shown = runner.show();
    EXPECT_NE(shown.find("rExecutable=\"Rscript\""), std::string::npos);
    EXPECT_NE(shown.find("workingDirectory=\"/tmp\""), std::string::npos);
    EXPECT_NE(shown.find("lastStatus=\"Completed\""), std::string::npos);
    EXPECT_NE(shown.find("lastExitCode=0"), std::string::npos);
    EXPECT_NE(shown.find("lastScriptFilename=\"/tmp/rshow.R\""), std::string::npos);
}

TEST(SimulatorRuntimeTest, RSimulatorRunnerMissingExecutableFailsCleanly) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RSimulatorRunnerProbe runner(model, "RMissingExecutable");
    runner.setRExecutable("definitely_missing_Rscript_binary_for_genesys_tests");
    runner.setCommand("cat('unreachable')");

    std::string errorMessage;
    EXPECT_FALSE(runner.executeCommand(errorMessage));
    EXPECT_EQ(runner.getLastStatus(), "Failed");
    EXPECT_EQ(runner.getLastExitCode(), -1);
    EXPECT_NE(errorMessage.find("was not found"), std::string::npos);
    EXPECT_EQ(runner.getLastStdout(), "");
    EXPECT_EQ(runner.getLastResponsePayload(), "");
}

TEST(SimulatorRuntimeTest, RSimulatorRunnerExecutesSimpleScriptWhenRscriptIsAvailable) {
    if (!RscriptAvailableForRuntimeTest()) {
        GTEST_SKIP() << "Rscript is not available on this machine.";
    }

    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RSimulatorRunnerProbe runner(model, "RExecuteSimple");
    runner.setPreludeScript("x <- 40");
    runner.setCommand("cat(x + 2, '\\n')");

    std::string errorMessage;
    EXPECT_TRUE(runner.executeCommand(errorMessage)) << errorMessage;
    EXPECT_EQ(runner.getLastStatus(), "Completed");
    EXPECT_EQ(runner.getLastExitCode(), 0);
    EXPECT_NE(runner.getLastStdout().find("42"), std::string::npos);
    EXPECT_EQ(runner.getLastResponsePayload(), runner.getLastStdout());
    EXPECT_TRUE(Util::FileExists(runner.getLastScriptFilename()));
    EXPECT_TRUE(Util::FileExists(runner.getLastResponseFilename()));

    CleanupRRunnerArtifacts(runner);
}

TEST(SimulatorRuntimeTest, RSimulatorRunnerCapturesRFailureWhenRscriptIsAvailable) {
    if (!RscriptAvailableForRuntimeTest()) {
        GTEST_SKIP() << "Rscript is not available on this machine.";
    }

    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RSimulatorRunnerProbe runner(model, "RExecuteFailure");
    runner.setCommand("stop('genesys expected R failure')");

    std::string errorMessage;
    EXPECT_FALSE(runner.executeCommand(errorMessage));
    EXPECT_EQ(runner.getLastStatus(), "Failed");
    EXPECT_NE(runner.getLastExitCode(), 0);
    EXPECT_NE(runner.getLastStderr().find("genesys expected R failure"), std::string::npos);
    EXPECT_NE(errorMessage.find("genesys expected R failure"), std::string::npos);

    CleanupRRunnerArtifacts(runner);
}

TEST(SimulatorRuntimeTest, RSimulatorDefaultsExposeEditableCommandList) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RSimulatorProbe component(model, "RComponentDefaults");

    EXPECT_EQ(component.getRExecutable(), "Rscript");
    EXPECT_EQ(component.getWorkingDirectory(), "");
    EXPECT_EQ(component.getPreludeScript(), "");
    EXPECT_EQ(component.getCommandList(), "");
    ASSERT_NE(component.getCommands(), nullptr);
    EXPECT_EQ(component.getCommands()->size(), 0u);
    EXPECT_GE(component.getSimulationControls()->size(), 4u);
}

TEST(SimulatorRuntimeTest, RSimulatorCommandListUsesOneNonEmptyCommandPerLine) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RSimulatorProbe component(model, "RComponentCommands");
    component.setCommandList("cat('first')\n\ncat('second')\n   \nprint(3)");

    ASSERT_NE(component.getCommands(), nullptr);
    EXPECT_EQ(component.getCommands()->size(), 3u);
    EXPECT_EQ(component.getCommands()->getAtRank(0), "cat('first')");
    EXPECT_EQ(component.getCommands()->getAtRank(1), "cat('second')");
    EXPECT_EQ(component.getCommands()->getAtRank(2), "print(3)");
    EXPECT_EQ(component.getCommandList(), "cat('first')\ncat('second')\nprint(3)");
}

TEST(SimulatorRuntimeTest, RSimulatorPersistenceRoundTripPreservesConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RSimulatorProbe source(model, "RComponentPersistSource");
    source.setRExecutable("/usr/bin/Rscript");
    source.setWorkingDirectory("/tmp");
    source.setPreludeScript("base <- 40");
    source.insertCommand("cat(base + 1)");
    source.insertCommand("cat(base + 2)");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    RSimulatorProbe loaded(model, "RComponentPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getRExecutable(), "/usr/bin/Rscript");
    EXPECT_EQ(loaded.getWorkingDirectory(), "/tmp");
    EXPECT_EQ(loaded.getPreludeScript(), "base <- 40");
    EXPECT_EQ(loaded.getCommandList(), "cat(base + 1)\ncat(base + 2)");
}

TEST(SimulatorRuntimeTest, RSimulatorCheckRejectsMissingExecutableAndCommandList) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RSimulatorProbe component(model, "RComponentInvalid");
    component.setRExecutable("");
    component.setCommandList("");

    std::string errorMessage;
    EXPECT_FALSE(component.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("non-empty RExecutable"), std::string::npos);
    EXPECT_NE(errorMessage.find("at least one R command"), std::string::npos);
}

TEST(SimulatorRuntimeTest, RSimulatorCreatesInternalRunnerAndSynchronizesConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    RSimulatorProbe component(model, "RComponentInternal");
    component.setRExecutable("/usr/bin/Rscript");
    component.setWorkingDirectory("/tmp");
    component.setPreludeScript("seed <- 10");
    component.setCommandList("cat(seed)");

    component.CreateInternalAndAttachedDataProbe();

    ModelDataDefinition* internalData = component.getInternalData("RSimulatorRunner");
    ASSERT_NE(internalData, nullptr);
    RSimulatorRunner* runner = dynamic_cast<RSimulatorRunner*>(internalData);
    ASSERT_NE(runner, nullptr);
    EXPECT_EQ(runner->getName(), "RComponentInternal.RSimulatorRunner");
    EXPECT_EQ(runner->getRExecutable(), "/usr/bin/Rscript");
    EXPECT_EQ(runner->getWorkingDirectory(), "/tmp");
    EXPECT_EQ(runner->getPreludeScript(), "seed <- 10");
}

TEST(SimulatorRuntimeTest, RSimulatorPluginInformationDeclaresRunnerDependency) {
    std::unique_ptr<GenesysKernel::PluginInformation> info(RSimulator::GetPluginInformation());

    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->getPluginTypename(), Util::TypeOf<RSimulator>());
    EXPECT_EQ(info->getCategory(), "ExternalIntegration");
    EXPECT_NE(info->getDescriptionHelp().find("RSimulatorRunner"), std::string::npos);
    ASSERT_NE(info->getDynamicLibFilenameDependencies(), nullptr);
    EXPECT_NE(std::find(info->getDynamicLibFilenameDependencies()->begin(),
                        info->getDynamicLibFilenameDependencies()->end(),
                        "rsimulatorrunner.so"),
              info->getDynamicLibFilenameDependencies()->end());
}

TEST(SimulatorRuntimeTest, PythonRuntimeDefaultsExposeMainConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    PythonRuntimeProbe runtime(model, "PyDefaults");

    EXPECT_EQ(runtime.getPythonExecutable(), "python3");
    EXPECT_EQ(runtime.getFacadeObjectName(), "simulator");
    EXPECT_TRUE(runtime.isCaptureOutput());
    EXPECT_EQ(runtime.getLastStatus(), "Idle");
    EXPECT_EQ(runtime.getLastErrorMessage(), "");
    EXPECT_EQ(runtime.getLastStdout(), "");
    EXPECT_EQ(runtime.getLastStderr(), "");
    EXPECT_GE(runtime.getSimulationControls()->size(), 7u);
}

TEST(SimulatorRuntimeTest, PythonRuntimeCheckRejectsInvalidConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    PythonRuntimeProbe runtime(model, "PyCheckInvalid");
    runtime.setPythonExecutable("");
    runtime.setFacadeObjectName("123 invalid");

    std::string errorMessage;
    EXPECT_FALSE(runtime.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("PythonExecutable must not be empty"), std::string::npos);
    EXPECT_NE(errorMessage.find("FacadeObjectName must be a valid Python identifier"), std::string::npos);
}

TEST(SimulatorRuntimeTest, PythonRuntimePersistenceRoundTripPreservesConfigurationAndResults) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    PythonRuntimeProbe source(model, "PyPersistSource");
    source.setPythonExecutable("/usr/bin/python3");
    source.setFacadeObjectName("genesys");
    source.setCaptureOutput(false);
    source.setLastStatus("Succeeded");
    source.setLastErrorMessage("no error");
    source.setLastStdout("stdout");
    source.setLastStderr("stderr");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    PythonRuntimeProbe loaded(model, "PyPersistLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getPythonExecutable(), "/usr/bin/python3");
    EXPECT_EQ(loaded.getFacadeObjectName(), "genesys");
    EXPECT_FALSE(loaded.isCaptureOutput());
    EXPECT_EQ(loaded.getLastStatus(), "Succeeded");
    EXPECT_EQ(loaded.getLastErrorMessage(), "no error");
    EXPECT_EQ(loaded.getLastStdout(), "stdout");
    EXPECT_EQ(loaded.getLastStderr(), "stderr");
}

TEST(SimulatorRuntimeTest, PythonRuntimeValidateHooksRejectsSyntaxError) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    PythonRuntimeProbe runtime(model, "PySyntax");
    std::string errorMessage;

    EXPECT_FALSE(runtime.validateHooks("if True print('broken')", "", errorMessage));
#if GENESYS_HAS_PYTHON_INTEGRATION
    EXPECT_NE(errorMessage.find("SyntaxError"), std::string::npos);
#else
    EXPECT_NE(errorMessage.find("not available in this build"), std::string::npos);
#endif
}

TEST(SimulatorRuntimeTest, PythonRuntimeExecutesInitHookAndCapturesOutput) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    PythonRuntimeProbe runtime(model, "PyExecuteInit");
    CollectorSinkComponentProbe component(model, "PyContextSink");
    std::string errorMessage;

#if GENESYS_HAS_PYTHON_INTEGRATION
    EXPECT_TRUE(runtime.executeInitHook(&component,
                                        "print('hello from init')\n"
                                        "context.log('init trace')\n"
                                        "simulator.infoSetDescription('python-init-ok')\n",
                                        "",
                                        errorMessage)) << errorMessage;
    EXPECT_EQ(model->getInfos()->getDescription(), "python-init-ok");
    EXPECT_EQ(runtime.getLastStatus(), "Succeeded");
    EXPECT_NE(runtime.getLastStdout().find("hello from init"), std::string::npos);
    EXPECT_EQ(runtime.getLastErrorMessage(), "");
#else
    EXPECT_FALSE(runtime.executeInitHook(&component, "print('noop')", "", errorMessage));
    EXPECT_NE(errorMessage.find("not available in this build"), std::string::npos);
#endif
}

TEST(SimulatorRuntimeTest, PythonForGCreatesInternalRuntimeAndPersistsConfiguration) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    PythonForGProbe source(model, "PyComponentSource");
    source.setInitBetweenReplicationCode("simulator.trace('init')");
    source.setOnDispatchEventCode("simulator.trace(entity.getName())");
    source.setForwardEntityOnError(false);

    ModelDataDefinition* internalData = source.getInternalData("PythonRuntime");
    ASSERT_NE(internalData, nullptr);
    PythonRuntime* runtime = dynamic_cast<PythonRuntime*>(internalData);
    ASSERT_NE(runtime, nullptr);
    EXPECT_EQ(runtime->getName(), "PyComponentSource.PythonRuntime");

    FakeModelPersistenceRuntime persistence;
    GenesysKernel::PersistenceRecord fields(persistence);
    source.SaveInstanceProbe(&fields, true);

    // A persistence load reconstructs a model in a fresh Model/DataManager.
    // Loading this record into the same model would make the source component
    // and the probe both claim exclusive ownership of its PythonRuntime.
    Model* loadedModel = simulator.getModelManager()->newModel();
    ASSERT_NE(loadedModel, nullptr);
    PythonForGProbe loaded(loadedModel, "PyComponentLoaded");
    ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));
    EXPECT_EQ(loaded.getInitBetweenReplicationCode(), "simulator.trace('init')");
    EXPECT_EQ(loaded.getOnDispatchEventCode(), "simulator.trace(entity.getName())");
    EXPECT_FALSE(loaded.isForwardEntityOnError());
}

TEST(SimulatorRuntimeTest, PythonForGPluginInformationDeclaresRuntimeDependency) {
    std::unique_ptr<GenesysKernel::PluginInformation> info(PythonForG::GetPluginInformation());

    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->getPluginTypename(), Util::TypeOf<PythonForG>());
    EXPECT_EQ(info->getCategory(), "ExternalIntegration");
    ASSERT_NE(info->getDynamicLibFilenameDependencies(), nullptr);
    EXPECT_NE(std::find(info->getDynamicLibFilenameDependencies()->begin(),
                        info->getDynamicLibFilenameDependencies()->end(),
                        "pythonruntime.so"),
              info->getDynamicLibFilenameDependencies()->end());
}

TEST(SimulatorRuntimeTest, PythonForGDispatchHookExecutesAndForwardsEntity) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    PythonForGProbe component(model, "PyDispatch");
    CollectorSinkComponentProbe sink(model, "PyDispatchSink");
    component.getConnectionManager()->insert(&sink);
    component.setInitBetweenReplicationCode("simulator.infoSetDescription('initialized by python')\n");
    component.setOnDispatchEventCode(
        "print('dispatching ' + entity.getName())\n"
        "simulator.infoSetDescription(entity.getName())\n");

    std::string checkError;
    EXPECT_TRUE(component.CheckProbe(checkError)) << checkError;

#if GENESYS_HAS_PYTHON_INTEGRATION
    component.InitBetweenReplicationsProbe();
    EXPECT_EQ(model->getInfos()->getDescription(), "initialized by python");

    Entity* entity = model->createEntity("PyEntity", true);
    ASSERT_NE(entity, nullptr);
    component.DispatchEventProbe(entity);
    DrainFutureEvents(model);

    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(sink.ReceivedEntities().front(), entity);
    EXPECT_EQ(model->getInfos()->getDescription(), "PyEntity");
    ASSERT_NE(component.getPythonRuntime(), nullptr);
    EXPECT_EQ(component.getPythonRuntime()->getLastStatus(), "Succeeded");
    EXPECT_NE(component.getPythonRuntime()->getLastStdout().find("dispatching PyEntity"), std::string::npos);
#else
    EXPECT_NE(checkError.find("not available in this build"), std::string::npos);
#endif
}

TEST(SimulatorRuntimeTest, PythonRuntimePhase2FacadeMethodsManageModelsAndSimulationMetadata) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    PythonRuntimeProbe runtime(model, "PyPhase2Models");
    CollectorSinkComponentProbe component(model, "PyPhase2Component");
    std::string errorMessage;

#if GENESYS_HAS_PYTHON_INTEGRATION
    EXPECT_TRUE(runtime.executeInitHook(&component,
                                        "base = simulator.currentModel()\n"
                                        "simulator.infoSetName('base-model')\n"
                                        "simulator.infoSetAnalystName('phase2-analyst')\n"
                                        "simulator.infoSetProjectTitle('phase2-project')\n"
                                        "simulator.infoSetVersion('phase2-version')\n"
                                        "simulator.simSetNumberOfReplications(3)\n"
                                        "simulator.simSetReplicationLength(17.5)\n"
                                        "simulator.simSetWarmUpPeriod(2.5)\n"
                                        "shadow = simulator.newModel()\n"
                                        "simulator.setCurrentModel(shadow)\n"
                                        "simulator.infoSetName('shadow-model')\n"
                                        "simulator.setCurrentModel(base)\n"
                                        "print(simulator.modelCount())\n",
                                        "",
                                        errorMessage)) << errorMessage;

    EXPECT_EQ(simulator.getModelManager()->size(), 2u);
    EXPECT_EQ(simulator.getModelManager()->current()->getInfos()->getName(), "base-model");
    EXPECT_EQ(simulator.getModelManager()->current()->getInfos()->getAnalystName(), "phase2-analyst");
    EXPECT_EQ(simulator.getModelManager()->current()->getInfos()->getProjectTitle(), "phase2-project");
    EXPECT_EQ(simulator.getModelManager()->current()->getInfos()->getVersion(), "phase2-version");
    EXPECT_EQ(simulator.getModelManager()->current()->getSimulation()->getNumberOfReplications(), 3u);
    EXPECT_DOUBLE_EQ(simulator.getModelManager()->current()->getSimulation()->getReplicationLength(), 17.5);
    EXPECT_DOUBLE_EQ(simulator.getModelManager()->current()->getSimulation()->getWarmUpPeriod(), 2.5);
    EXPECT_NE(runtime.getLastStdout().find("2"), std::string::npos);
#else
    EXPECT_FALSE(runtime.executeInitHook(&component, "print('noop')", "", errorMessage));
    EXPECT_NE(errorMessage.find("not available in this build"), std::string::npos);
#endif
}

TEST(SimulatorRuntimeTest, PythonRuntimePhase2WrappersExposeModelLookupAndEntityAttributes) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Variable variable(model, "PyTrackedVariable");
    variable.setValue(12.0);
    CollectorSinkComponentProbe sink(model, "PyTrackedSink");
    PythonForGProbe component(model, "PyWrapperDispatch");
    component.getConnectionManager()->insert(&sink);
    component.setOnDispatchEventCode(
        "current = simulator.currentModel()\n"
        "found_component = current.componentFind('PyTrackedSink')\n"
        "found_data = current.dataGetDataDefinition('Variable', 'PyTrackedVariable')\n"
        "details = current.parseExpressionDetailed('40+2')\n"
        "entity.setAttributeValue('PyScore', 7.5, '', True)\n"
        "simulator.infoSetDescription(found_component.getClassname() + '|' + found_data.getClassname())\n"
        "simulator.infoSetVersion(str(details['value']))\n"
        "print(found_component.getName() + '|' + found_data.getName() + '|' + str(current.getComponentCount()) + '|' + str(current.getDataDefinitionCount()))\n");

    std::string checkError;
    EXPECT_TRUE(component.CheckProbe(checkError)) << checkError;

#if GENESYS_HAS_PYTHON_INTEGRATION
    Entity* entity = model->createEntity("WrappedEntity", true);
    ASSERT_NE(entity, nullptr);
    component.DispatchEventProbe(entity);
    DrainFutureEvents(model);

    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    EXPECT_EQ(entity->getAttributeValue("PyScore"), 7.5);
    EXPECT_EQ(model->getInfos()->getDescription(), "CollectorSinkComponentProbe|Variable");
    EXPECT_EQ(model->getInfos()->getVersion(), "42.0");
    ASSERT_NE(component.getPythonRuntime(), nullptr);
    EXPECT_NE(component.getPythonRuntime()->getLastStdout().find("PyTrackedSink|PyTrackedVariable|"), std::string::npos);
#else
    EXPECT_NE(checkError.find("not available in this build"), std::string::npos);
#endif
}

TEST(SimulatorRuntimeTest, PythonRuntimePhase3MutatesModelDataComponentsAndSimulationFlags) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Variable variable(model, "PyPhase3Variable");
    CollectorSinkComponentProbe removableSink(model, "PyPhase3RemovableSink");
    CollectorSinkComponentProbe flowSink(model, "PyPhase3FlowSink");
    PythonForGProbe component(model, "PyPhase3Component");
    component.getConnectionManager()->insert(&flowSink);
    component.setOnDispatchEventCode(
        "current = simulator.currentModel()\n"
        "variable = current.dataGetDataDefinition('Variable', 'PyPhase3Variable')\n"
        "removable = current.componentFind('PyPhase3RemovableSink')\n"
        "simulator.modelRemove(variable)\n"
        "simulator.modelInsert(variable)\n"
        "simulator.dataRemove(variable)\n"
        "simulator.dataInsert(variable)\n"
        "simulator.modelRemove(removable)\n"
        "simulator.modelInsert(removable)\n"
        "simulator.componentRemove(removable)\n"
        "simulator.componentInsert(removable)\n"
        "simulator.simSetPauseOnEvent(True)\n"
        "simulator.simSetStepByStep(True)\n"
        "simulator.simSetInitializeStatistics(False)\n"
        "simulator.simSetInitializeSystem(False)\n"
        "simulator.simSetPauseOnReplication(True)\n"
        "simulator.simSetShowReportsAfterReplication(False)\n"
        "simulator.simSetShowReportsAfterSimulation(False)\n"
        "simulator.simSetShowSimulationResponsesInReport(True)\n"
        "simulator.simSetShowSimulationControlsInReport(True)\n"
        "print('phase3 ok')\n");

    std::string checkError;
    EXPECT_TRUE(component.CheckProbe(checkError)) << checkError;

#if GENESYS_HAS_PYTHON_INTEGRATION
    Entity* entity = model->createEntity("Phase3Entity", true);
    ASSERT_NE(entity, nullptr);
    component.DispatchEventProbe(entity);
    DrainFutureEvents(model);

    ASSERT_EQ(flowSink.ReceivedEntities().size(), 1u);
    EXPECT_NE(component.getPythonRuntime()->getLastStdout().find("phase3 ok"), std::string::npos);
    EXPECT_NE(model->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), "PyPhase3Variable"), nullptr);
    EXPECT_NE(model->getComponentManager()->find("PyPhase3RemovableSink"), nullptr);
    EXPECT_TRUE(model->getSimulation()->isPauseOnEvent());
    EXPECT_TRUE(model->getSimulation()->isStepByStep());
    EXPECT_FALSE(model->getSimulation()->isInitializeStatistics());
    EXPECT_FALSE(model->getSimulation()->isInitializeSystem());
    EXPECT_TRUE(model->getSimulation()->isPauseOnReplication());
    EXPECT_FALSE(model->getSimulation()->isShowReportsAfterReplication());
    EXPECT_FALSE(model->getSimulation()->isShowReportsAfterSimulation());
    EXPECT_TRUE(model->getSimulation()->isShowSimulationResposesInReport());
    EXPECT_TRUE(model->getSimulation()->isShowSimulationControlsInReport());
#else
    EXPECT_NE(checkError.find("not available in this build"), std::string::npos);
#endif
}

TEST(SimulatorRuntimeTest, PythonRuntimePhase4ExposesRemainingFacadeListsAndEvents) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Variable variable(model, "PyPhase4Variable");
    CollectorSinkComponentProbe sink(model, "PyPhase4Sink");
    PythonForGProbe component(model, "PyPhase4Component");
    component.getConnectionManager()->insert(&sink);
    component.setOnDispatchEventCode(
        "current = simulator.currentModel()\n"
        "variable = current.dataGetDataDefinition('Variable', 'PyPhase4Variable')\n"
        "future_events = simulator.modelGetFutureEvents()\n"
        "controls = simulator.modelGetControls()\n"
        "responses = simulator.modelGetResponses()\n"
        "class_names = simulator.dataGetDataDefinitionClassnames()\n"
        "data_defs = simulator.dataGetDataDefinitionList('Variable')\n"
        "all_components = simulator.componentGetAllComponents()\n"
        "source_components = simulator.componentGetSourceComponents()\n"
        "transfer_components = simulator.componentGetTransferInComponents()\n"
        "breakpoints_time = simulator.simGetBreakpointsOnTime()\n"
        "current_event = simulator.simGetCurrentEvent()\n"
        "removed = simulator.modelCollectDataDefinitionsRemovedWith([variable])\n"
        "simulator.infoSetHasChanged(True)\n"
        "simulator.simSetReplicationLengthTimeUnit(2)\n"
        "simulator.simSetReplicationReportBaseTimeUnit(1)\n"
        "simulator.simSetWarmUpPeriodTimeUnit(3)\n"
        "simulator.simSetTerminatingCondition('time > 5')\n"
        "print(simulator.infoShow())\n"
        "print(len(future_events), len(controls), len(responses), len(class_names), len(data_defs), len(all_components), len(source_components), len(transfer_components), len(breakpoints_time), len(removed))\n"
        "print('none' if current_event is None else current_event.getComponent().getName())\n"
        "print('none' if current_event is None or current_event.getEntity() is None else current_event.getEntity().getName())\n"
        "print(simulator.infoHasChanged())\n"
        "print(simulator.simGetReplicationLengthTimeUnit())\n"
        "print(simulator.simGetReplicationBaseTimeUnit())\n"
        "print(simulator.simGetWarmUpPeriodTimeUnit())\n"
        "print(simulator.simGetTerminatingCondition())\n"
        "print(simulator.dataGetRankOf('Variable', 'PyPhase4Variable'))\n"
        "print('phase4 ok')\n");

    std::string checkError;
    EXPECT_TRUE(component.CheckProbe(checkError)) << checkError;

#if GENESYS_HAS_PYTHON_INTEGRATION
    Entity* entity = model->createEntity("Phase4Entity", true);
    ASSERT_NE(entity, nullptr);
    component.DispatchEventProbe(entity);
    DrainFutureEvents(model);

    ASSERT_EQ(sink.ReceivedEntities().size(), 1u);
    ASSERT_NE(component.getPythonRuntime(), nullptr);
    EXPECT_NE(component.getPythonRuntime()->getLastStdout().find("phase4 ok"), std::string::npos);
    EXPECT_TRUE(model->getInfos()->hasChanged());
    EXPECT_EQ(model->getSimulation()->getTerminatingCondition(), "time > 5");
    EXPECT_EQ(model->getSimulation()->getReplicationLengthTimeUnit(), static_cast<Util::TimeUnit>(2));
    EXPECT_EQ(model->getSimulation()->getReplicationBaseTimeUnit(), static_cast<Util::TimeUnit>(1));
    EXPECT_EQ(model->getSimulation()->getWarmUpPeriodTimeUnit(), static_cast<Util::TimeUnit>(3));
    EXPECT_NE(model->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), "PyPhase4Variable"), nullptr);
    EXPECT_NE(model->getComponentManager()->find("PyPhase4Sink"), nullptr);
#else
    EXPECT_NE(checkError.find("not available in this build"), std::string::npos);
#endif
}

TEST(SimulatorRuntimeTest, MarkovChainStoresRealizedStateInEntityAttribute) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* transitionMatrix = new Variable(model, "MarkovTransitionMatrix");
    transitionMatrix->insertDimentionSize(2);
    transitionMatrix->insertDimentionSize(2);
    transitionMatrix->setValue(0.0, "0,0");
    transitionMatrix->setValue(1.0, "0,1");
    transitionMatrix->setValue(1.0, "1,0");
    transitionMatrix->setValue(0.0, "1,1");
    auto* initialDistribution = new Variable(model, "MarkovInitialDistribution");
    initialDistribution->insertDimentionSize(2);
    initialDistribution->setInitialValues({{"0", 1.0}, {"1", 0.0}});
    auto* currentState = new Attribute(model, "Entity.CurrentMarkovState");

    MarkovChainProbe chain(model, "MarkovProbe");
    CollectorSinkComponentProbe sink(model, "AfterMarkov");
    chain.connectTo(&sink);
    chain.setTransitionProbabilityMatrix(transitionMatrix);
    chain.setInitialDistribution(initialDistribution);
    chain.setCurrentState(currentState);
    chain.CreateInternalAndAttachedDataProbe();

    Entity* entity = model->createEntity("EntityOne", true);
    ASSERT_NE(entity, nullptr);
    entity->setAttributeValue("Entity.CurrentMarkovState", 0.0, "", true);

    chain.DispatchEventProbe(entity);
    EXPECT_DOUBLE_EQ(entity->getAttributeValue("Entity.CurrentMarkovState"), 1.0);
    ASSERT_EQ(sink.ReceivedEntities().size(), 0u);
    ASSERT_EQ(model->getFutureEvents()->size(), 1u);
}

TEST(SimulatorRuntimeTest, MarkovChainCheckAcceptsSquareTransitionMatrixAndMatchingInitialDistributionVector) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* transitionMatrix = new Variable(model, "MarkovTransitionMatrixCheck");
    transitionMatrix->insertDimentionSize(2);
    transitionMatrix->insertDimentionSize(2);
    transitionMatrix->setInitialValues({{"0,0", 0.25}, {"0,1", 0.75}, {"1,0", 0.4}, {"1,1", 0.6}});

    auto* initialDistribution = new Variable(model, "MarkovInitialDistributionCheck");
    initialDistribution->insertDimentionSize(2);
    initialDistribution->setInitialValues({{"0", 1.0}, {"1", 0.0}});
    auto* currentState = new Attribute(model, "MarkovCurrentStateCheck");

    MarkovChainProbe chain(model, "MarkovProbeCheck");
    chain.setTransitionProbabilityMatrix(transitionMatrix);
    chain.setInitialDistribution(initialDistribution);
    chain.setCurrentState(currentState);

    std::string errorMessage;
    EXPECT_TRUE(chain.CheckProbe(errorMessage)) << errorMessage;
    EXPECT_TRUE(errorMessage.empty());
}

TEST(SimulatorRuntimeTest, MarkovChainCheckAcceptsRuntimeStoredVariableMatrixAndDistribution) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* transitionMatrix = new Variable(model, "MarkovTransitionMatrixRuntime");
    transitionMatrix->getValueStore()->insertDimensionSize(2);
    transitionMatrix->getValueStore()->insertDimensionSize(2);
    transitionMatrix->setValue(0.2, "0,0");
    transitionMatrix->setValue(0.8, "0,1");
    transitionMatrix->setValue(0.8, "1,0");
    transitionMatrix->setValue(0.2, "1,1");
    ASSERT_NE(transitionMatrix->getValueStore(), nullptr);
    ASSERT_NE(transitionMatrix->getInitialValueStore(), nullptr);
    EXPECT_EQ(transitionMatrix->getValueStore()->dimensionSizes()->size(), 2u);
    EXPECT_EQ(transitionMatrix->getValueStore()->values()->size(), 4u);
    EXPECT_TRUE(transitionMatrix->getInitialValueStore()->values()->empty());

    auto* initialDistribution = new Variable(model, "MarkovInitialDistributionRuntime");
    initialDistribution->getValueStore()->insertDimensionSize(2);
    initialDistribution->setValue(0.5, "0");
    initialDistribution->setValue(0.5, "1");
    ASSERT_NE(initialDistribution->getValueStore(), nullptr);
    ASSERT_NE(initialDistribution->getInitialValueStore(), nullptr);
    EXPECT_EQ(initialDistribution->getValueStore()->dimensionSizes()->size(), 1u);
    EXPECT_EQ(initialDistribution->getValueStore()->values()->size(), 2u);
    EXPECT_TRUE(initialDistribution->getInitialValueStore()->values()->empty());
    auto* currentState = new Attribute(model, "MarkovCurrentStateRuntime");

    MarkovChainProbe chain(model, "MarkovProbeRuntime");
    chain.setTransitionProbabilityMatrix(transitionMatrix);
    chain.setInitialDistribution(initialDistribution);
    chain.setCurrentState(currentState);

    std::string errorMessage;
    EXPECT_TRUE(chain.CheckProbe(errorMessage)) << errorMessage;
    EXPECT_TRUE(errorMessage.empty());
}

TEST(SimulatorRuntimeTest, MarkovChainCheckRejectsRowsThatDoNotSumToOne) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* transitionMatrix = new Variable(model, "MarkovTransitionMatrixInvalid");
    transitionMatrix->insertDimentionSize(2);
    transitionMatrix->insertDimentionSize(2);
    transitionMatrix->setValue(0.2, "0,0");
    transitionMatrix->setValue(0.7, "0,1");
    transitionMatrix->setValue(0.5, "1,0");
    transitionMatrix->setValue(0.4, "1,1");

    auto* initialDistribution = new Variable(model, "MarkovInitialDistributionInvalid");
    initialDistribution->insertDimentionSize(2);
    initialDistribution->setInitialValues({{"0", 1.0}, {"1", 0.0}});
    auto* currentStateReference = new Attribute(model, "MarkovCurrentStateInvalid");

    MarkovChainProbe chain(model, "MarkovProbeInvalid");
    chain.setTransitionProbabilityMatrix(transitionMatrix);
    chain.setInitialDistribution(initialDistribution);
    chain.setCurrentState(currentStateReference);

    std::string errorMessage;
    EXPECT_FALSE(chain.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("row 0"), std::string::npos);
}

TEST(SimulatorRuntimeTest, MarkovChainCheckRejectsInitialDistributionSizeMismatch) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* transitionMatrix = new Variable(model, "MarkovTransitionMatrixSize");
    transitionMatrix->insertDimentionSize(3);
    transitionMatrix->insertDimentionSize(3);
    transitionMatrix->setValue(1.0, "0,0");
    transitionMatrix->setValue(0.0, "0,1");
    transitionMatrix->setValue(0.0, "0,2");
    transitionMatrix->setValue(0.0, "1,0");
    transitionMatrix->setValue(1.0, "1,1");
    transitionMatrix->setValue(0.0, "1,2");
    transitionMatrix->setValue(0.0, "2,0");
    transitionMatrix->setValue(0.0, "2,1");
    transitionMatrix->setValue(1.0, "2,2");

    auto* initialDistribution = new Variable(model, "MarkovInitialDistributionSizeMismatch");
    initialDistribution->insertDimentionSize(2);
    initialDistribution->setInitialValues({{"0", 1.0}, {"1", 0.0}});
    auto* currentStateReference = new Attribute(model, "MarkovCurrentStateSizeMismatchRef");

    MarkovChainProbe chain(model, "MarkovProbeSizeMismatch");
    chain.setTransitionProbabilityMatrix(transitionMatrix);
    chain.setInitialDistribution(initialDistribution);
    chain.setCurrentState(currentStateReference);

    std::string errorMessage;
    EXPECT_FALSE(chain.CheckProbe(errorMessage));
    EXPECT_NE(errorMessage.find("initial distribution vector size"), std::string::npos);
}

TEST(SimulatorRuntimeTest, VariableInitialValueTextParsesMatrices) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Variable variable(model, "MatrixVariable");
    variable.setInitialValuesText("[[1,2,3],[4,5,6],[7,8,9]]");

    std::list<unsigned int>* dimensions = variable.getDimensionSizes();
    ASSERT_NE(dimensions, nullptr);
    ASSERT_EQ(dimensions->size(), 2u);
    EXPECT_EQ(dimensions->front(), 3u);
    EXPECT_EQ(*std::next(dimensions->begin()), 3u);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("0,0"), 1.0);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("1,2"), 6.0);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("2,1"), 8.0);
    EXPECT_DOUBLE_EQ(variable.getValue("2,2"), 9.0);
    EXPECT_EQ(variable.getInitialValuesText(), "[[1,2,3],[4,5,6],[7,8,9]]");
}

TEST(SimulatorRuntimeTest, VariableInitialValueTextParsesOctaveMatrixSyntax) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Variable variable(model, "MatrixVariableOctave");
    variable.setInitialValuesText("[1 2 3; 4 5 6; 7 8 9]");

    std::list<unsigned int>* dimensions = variable.getDimensionSizes();
    ASSERT_NE(dimensions, nullptr);
    ASSERT_EQ(dimensions->size(), 2u);
    EXPECT_EQ(dimensions->front(), 3u);
    EXPECT_EQ(*std::next(dimensions->begin()), 3u);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("0,0"), 1.0);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("1,2"), 6.0);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("2,1"), 8.0);
    EXPECT_EQ(variable.getInitialValuesText(), "[[1,2,3],[4,5,6],[7,8,9]]");
}

TEST(SimulatorRuntimeTest, VariableInitialValueTextParsesMatricesWithSpaces) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Variable variable(model, "MatrixVariableWithSpaces");
    variable.setInitialValuesText("[ [0.5 , 0.5] , [0.5 , 0.5] ]");

    std::list<unsigned int>* dimensions = variable.getDimensionSizes();
    ASSERT_NE(dimensions, nullptr);
    ASSERT_EQ(dimensions->size(), 2u);
    EXPECT_EQ(dimensions->front(), 2u);
    EXPECT_EQ(*std::next(dimensions->begin()), 2u);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("0,0"), 0.5);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("0,1"), 0.5);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("1,0"), 0.5);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("1,1"), 0.5);
    EXPECT_EQ(variable.getInitialValuesText(), "[[0.5,0.5],[0.5,0.5]]");
}

TEST(SimulatorRuntimeTest, VariableInitialValueTextParsesMultilineMatrices) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Variable variable(model, "MatrixVariableMultiline");
    variable.setInitialValuesText(R"([
[0.2, 0.8],
[0.8, 0.2]
])");

    std::list<unsigned int>* dimensions = variable.getDimensionSizes();
    ASSERT_NE(dimensions, nullptr);
    ASSERT_EQ(dimensions->size(), 2u);
    EXPECT_EQ(dimensions->front(), 2u);
    EXPECT_EQ(*std::next(dimensions->begin()), 2u);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("0,0"), 0.2);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("0,1"), 0.8);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("1,0"), 0.8);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("1,1"), 0.2);
    EXPECT_EQ(variable.getInitialValuesText(), "[[0.2,0.8],[0.8,0.2]]");
}

TEST(SimulatorRuntimeTest, VariableInitialValueTextParsesOctaveMultilineMatrices) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Variable variable(model, "MatrixVariableOctaveMultiline");
    variable.setInitialValuesText(R"([
[0.2 0.8];
[0.8 0.2]
])");

    std::list<unsigned int>* dimensions = variable.getDimensionSizes();
    ASSERT_NE(dimensions, nullptr);
    ASSERT_EQ(dimensions->size(), 2u);
    EXPECT_EQ(dimensions->front(), 2u);
    EXPECT_EQ(*std::next(dimensions->begin()), 2u);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("0,0"), 0.2);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("0,1"), 0.8);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("1,0"), 0.8);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("1,1"), 0.2);
}

TEST(SimulatorRuntimeTest, VariableInitialValueTextParsesMultilineMatricesWithLeadingSpace) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Variable variable(model, "MatrixVariableMultilineSpace");
    variable.setInitialValuesText(R"([ [0.2,0.8],
[0.8,0.2]
])");

    std::list<unsigned int>* dimensions = variable.getDimensionSizes();
    ASSERT_NE(dimensions, nullptr);
    ASSERT_EQ(dimensions->size(), 2u);
    EXPECT_EQ(dimensions->front(), 2u);
    EXPECT_EQ(*std::next(dimensions->begin()), 2u);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("0,0"), 0.2);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("0,1"), 0.8);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("1,0"), 0.8);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("1,1"), 0.2);
}

TEST(SimulatorRuntimeTest, VariableInitialValueTextParsesCompactMultilineMatrixForm) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Variable variable(model, "MatrixVariableCompactMultiline");
    variable.setInitialValuesText(R"([ [0.2,0.8],[0.8,0.2]])");

    std::list<unsigned int>* dimensions = variable.getDimensionSizes();
    ASSERT_NE(dimensions, nullptr);
    ASSERT_EQ(dimensions->size(), 2u);
    EXPECT_EQ(dimensions->front(), 2u);
    EXPECT_EQ(*std::next(dimensions->begin()), 2u);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("0,0"), 0.2);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("0,1"), 0.8);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("1,0"), 0.8);
    EXPECT_DOUBLE_EQ(variable.getInitialValue("1,1"), 0.2);
}

TEST(SimulatorRuntimeTest, VariableInitialValuePropertyUsesTextEditorHint) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    Variable variable(model, "MatrixVariableEditorHint");

    GenesysKernel::SimulationControl* initialValueControl = nullptr;
    for (GenesysKernel::SimulationControl* control : *model->getControls()->list()) {
        if (control == nullptr) {
            continue;
        }
        if (control->getClassname() == Util::TypeOf<Variable>()
            && control->getElementName() == variable.getName()
            && control->getName() == "InitialValue") {
            initialValueControl = control;
            break;
        }
    }

    ASSERT_NE(initialValueControl, nullptr);
    EXPECT_EQ(initialValueControl->preferredEditorHint(), SimulationControlEditorHint::MultiLineText);

    std::string errorMessage;
    EXPECT_TRUE(initialValueControl->validateProposedValue("[[0.3, 0.7], [0.1,0.9]]", errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST(SimulatorRuntimeTest, GroProgramSourceCodePropertyUsesCodeEditorHint) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    GroProgram groProgram(model, "GroProgramEditorHint");

    GenesysKernel::SimulationControl* sourceCodeControl = nullptr;
    for (GenesysKernel::SimulationControl* control : *model->getControls()->list()) {
        if (control == nullptr) {
            continue;
        }
        if (control->getClassname() == Util::TypeOf<GroProgram>()
            && control->getElementName() == groProgram.getName()
            && control->getName() == "SourceCode") {
            sourceCodeControl = control;
            break;
        }
    }

    ASSERT_NE(sourceCodeControl, nullptr);
    EXPECT_EQ(sourceCodeControl->preferredEditorHint(), SimulationControlEditorHint::CodeEditor);
}

TEST(SimulatorRuntimeTest, CppSerializerEmitsCurrentApiAndPropertySetters) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);

    auto* create = new Create(model, "Create A");
    auto* delay = new Delay(model, "Delay A");
    auto* dispose = new Dispose(model, "Dispose A");
    ASSERT_NE(create, nullptr);
    ASSERT_NE(delay, nullptr);
    ASSERT_NE(dispose, nullptr);

    create->setFirstCreation(2.5);
    create->setEntitiesPerCreation(3);
    create->setTimeBetweenCreationsExpression("expo(5)", Util::TimeUnit::minute);
    delay->setDelayExpression("tria(1,2,3)", Util::TimeUnit::hour);
    create->connectTo(delay);
    delay->connectTo(dispose);

    model->getSimulation()->setNumberOfReplications(7);
    model->getSimulation()->setReplicationLength(42, Util::TimeUnit::minute);

    const std::string filename = "/tmp/genesys_cppserializer_runtime_test_" + std::to_string(::getpid()) + ".cpp";
    ASSERT_TRUE(model->save(filename));

    std::ifstream file(filename);
    ASSERT_TRUE(file.good());
    std::ostringstream buffer;
    buffer << file.rdbuf();
    const std::string generated = buffer.str();
    ::unlink(filename.c_str());

    EXPECT_NE(generated.find("genesys->getTraceManager()->setTraceLevel"), std::string::npos);
    EXPECT_NE(generated.find("genesys->getPluginManager()"), std::string::npos);
    EXPECT_NE(generated.find("genesys->getModelManager()->newModel()"), std::string::npos);
    EXPECT_EQ(generated.find("getTracer()->setTraceLevel"), std::string::npos);
    EXPECT_EQ(generated.find("genesys->getPlugins()"), std::string::npos);
    EXPECT_EQ(generated.find("genesys->getModels()"), std::string::npos);

    EXPECT_NE(generated.find("setProperty(Create_A, \"FirstCreation\", \"2.5\")"), std::string::npos);
    EXPECT_NE(generated.find("setProperty(Create_A, \"EntitiesPerCreation\", \"3\")"), std::string::npos);
    EXPECT_NE(generated.find("setProperty(Create_A, \"TimeBetweenArrivals\", \"expo(5)\")"), std::string::npos);
    EXPECT_EQ(generated.find("setProperty(Create_A, \"TimeBetweenCreationsFormula\", \"\")"), std::string::npos);
    EXPECT_EQ(generated.find("setProperty(Create_A, \"TimeBetweenCreationsSchedule\", \"\")"), std::string::npos);
    EXPECT_NE(generated.find("setProperty(Delay_A, \"DelayExpression\", \"tria(1,2,3)\")"), std::string::npos);
    EXPECT_NE(generated.find("Create_A->connectTo(Delay_A, 0);"), std::string::npos);
    EXPECT_NE(generated.find("Delay_A->connectTo(Dispose_A, 0);"), std::string::npos);
    EXPECT_NE(generated.find("sim->setNumberOfReplications(7);"), std::string::npos);
    EXPECT_NE(generated.find("sim->setReplicationLength(42.000000, Util::TimeUnit::minute);"), std::string::npos);
}

namespace {
class ReleaseDispatchProbe : public Release {
public:
    using Release::Release;
    using Release::_onDispatchEvent;
};
}
TEST(SimulatorRuntimeTest, ReleaseExcessQuantityReportsErrorWithoutChangingResource) {
    Simulator simulator;
    auto* model = simulator.getModelManager()->newModel();
    auto* resource = new Resource(model, "OverReleaseResource");
    ASSERT_TRUE(resource->seize(1));
    auto* release = new ReleaseDispatchProbe(model, "InvalidRelease");
    release->addReleaseRequests(new SeizableItem(resource, "2"));
    auto* entity = model->createEntity("OverReleaseEntity", true);
    try {
        release->_onDispatchEvent(entity, 0);
        FAIL() << "Expected runtime diagnostic";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string(error.what()).find("OverReleaseResource"), std::string::npos);
        EXPECT_NE(std::string(error.what()).find("InvalidRelease"), std::string::npos);
    }
    EXPECT_EQ(resource->getNumberBusy(), 1u);
    EXPECT_TRUE(model->getFutureEvents()->empty());
}

TEST(SimulatorRuntimeTest, ReleaseValidQuantityStillReleasesAndRoutesEntity) {
    Simulator simulator;
    auto* model = simulator.getModelManager()->newModel();
    auto* resource = new Resource(model, "ValidReleaseResource");
    ASSERT_TRUE(resource->seize(1));
    auto* release = new ReleaseDispatchProbe(model, "ValidRelease");
    release->setReportStatistics(false);
    auto* sink = new Dispose(model, "ReleaseSink");
    release->getConnectionManager()->insert(sink);
    release->addReleaseRequests(new SeizableItem(resource, "1"));
    auto* entity = model->createEntity("ValidReleaseEntity", true);
    EXPECT_NO_THROW(release->_onDispatchEvent(entity, 0));
    EXPECT_EQ(resource->getNumberBusy(), 0u);
    ASSERT_EQ(model->getFutureEvents()->size(), 1u);
    EXPECT_EQ(model->getFutureEvents()->front()->getComponent(), sink);
    EXPECT_EQ(model->getFutureEvents()->front()->getEntity(), entity);
}

TEST(SimulatorRuntimeTest, SimulationReportsOverReleaseWithoutAbortingProcess) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    auto* model = simulator.getModelManager()->newModel();
    auto* create = new Create(model, "OverReleaseSource");
    create->setMaxCreations(1);
    auto* release = new Release(model, "OverReleaseDuringSimulation");
    auto* resource = new Resource(model, "UnseizedResource");
    release->addReleaseRequests(new SeizableItem(resource, "1"));
    auto* sink = new Dispose(model, "OverReleaseSink");
    create->getConnectionManager()->insert(release);
    release->getConnectionManager()->insert(sink);
    model->getSimulation()->setReplicationLength(1.0, Util::TimeUnit::second);
    ASSERT_TRUE(model->check());
    EXPECT_NO_THROW(model->getSimulation()->start());
    EXPECT_EQ(resource->getNumberBusy(), 0u);
    bool found = false;
    for (const auto& message : *model->getTracer()->errorMessages()->list()) {
        if (message.find("Error executing component") != std::string::npos &&
            message.find("OverReleaseDuringSimulation") != std::string::npos) found = true;
    }
    EXPECT_TRUE(found);
}

TEST(SimulatorRuntimeTest, SeizePriorityExpressionRoundTripPreservesStringsAndRecoversLegacyNul) {
    for (const auto& expression : {std::string(), std::string("2 + 3"), std::string(1,'\0'), std::string("2+\0",3)}) {
        Simulator simulator;
        simulator.getPluginManager()->autoInsertPlugins();
        auto* model = simulator.getModelManager()->newModel();
        auto* resource = new Resource(model,"PriorityResource");
        auto* queue = new Queue(model,"PriorityQueue");
        auto* seize = new Seize(model,"PrioritySeize");
        seize->setLabel("Persisted label");
        seize->setQueue(queue);
        seize->addRequest(new SeizableItem(resource));
        seize->setPriorityExpression(expression);
        const auto id = seize->getId();
        const std::string path = "/tmp/genesys-priority-" + std::to_string(getpid()) + ".gen";
        ASSERT_TRUE(model->save(path));
        for (int round=0; round<2; ++round) {
            Simulator restored;
            restored.getPluginManager()->autoInsertPlugins();
            ASSERT_NE(restored.getModelManager()->loadModel(path), nullptr);
            auto* loaded = dynamic_cast<Seize*>(restored.getModelManager()->current()->getComponentManager()->find("PrioritySeize"));
            ASSERT_NE(loaded,nullptr);
            EXPECT_EQ(loaded->getId(),id);
            EXPECT_EQ(loaded->getLabel(),"Persisted label");
            EXPECT_EQ(loaded->getPriorityExpression(), expression==std::string(1,'\0') ? "" : expression);
            EXPECT_EQ(loaded->getSeizeRequests()->getAtRank(0)->getResource()->getName(),"PriorityResource");
            if (expression.size()>1 && expression.find('\0')!=std::string::npos) {
                std::string errors;
                EXPECT_FALSE(ModelDataDefinition::Check(loaded,errors));
                EXPECT_NE(errors.find("NUL"),std::string::npos);
            }
            ASSERT_TRUE(restored.getModelManager()->current()->save(path));
        }
        std::remove(path.c_str());
    }
}

TEST(SimulatorRuntimeTest, ResourceSetSelectionHandlesTiesZeroCapacityAndInvalidRequests) {
    Simulator simulator;
    auto* model = simulator.getModelManager()->newModel();
    auto* a = new Resource(model,"SelectA");
    auto* b = new Resource(model,"SelectB");
    auto* set = new Set(model,"SelectionSet");
    set->addElementSet(a);set->addElementSet(b);
    SeizableItem request(set,"1",SeizableItem::SelectionRule::LARGESTREMAININGCAPACITY);
    EXPECT_EQ(selectRequestResource(model,&request,true,"ReleaseTest").resource,a);
    a->seize(1);
    EXPECT_EQ(selectRequestResource(model,&request,true,"ReleaseTest").resource,b);
    b->seize(1);
    EXPECT_EQ(selectRequestResource(model,&request,true,"ReleaseTest").resource,a);
    request.setSelectionRule(SeizableItem::SelectionRule::RANDOM);
    for (int i=0;i<100;++i) EXPECT_LT(selectRequestResource(model,&request,true,"ReleaseTest").index,2u);
    request.setSelectionRule(SeizableItem::SelectionRule::SPECIFICMEMBER);
    for (auto index : {"-1","2","0.5","", "1 +"}) {
        request.setSaveAttribute(index);
        EXPECT_THROW(selectRequestResource(model,&request,true,"ReleaseTest"),std::runtime_error);
    }
    set->getElementSet()->clear();
    EXPECT_THROW(selectRequestResource(model,&request,true,"ReleaseTest"),std::runtime_error);
    set->getElementSet()->insert(new Queue(model,"InvalidMember"));
    EXPECT_THROW(selectRequestResource(model,&request,true,"ReleaseTest"),std::runtime_error);
}

TEST(SimulatorRuntimeTest, SeizeAcceptsEmptySaveAttributeButReleaseRequiresItForSpecificSetMember) {
    Simulator simulator;
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);
    auto* resourceA = new Resource(model, "OptionalSaveResourceA");
    auto* resourceB = new Resource(model, "OptionalSaveResourceB");
    auto* set = new Set(model, "OptionalSaveSet");
    set->addElementSet(resourceA);
    set->addElementSet(resourceB);
    auto* queue = new Queue(model, "OptionalSaveQueue");
    auto* singleResourceSeize = new Seize(model, "OptionalSaveSingleResource");
    singleResourceSeize->setQueue(queue);
    singleResourceSeize->addRequest(new SeizableItem(resourceA, "1"));
    std::string singleResourceErrors;
    EXPECT_TRUE(ModelDataDefinition::Check(singleResourceSeize, singleResourceErrors)) << singleResourceErrors;
    auto* seize = new Seize(model, "OptionalSaveSeize");
    seize->setQueue(queue);
    auto* request = new SeizableItem(set, "1", SeizableItem::SelectionRule::SPECIFICMEMBER, "", "1");
    seize->addRequest(request);
    std::string errors;
    EXPECT_TRUE(ModelDataDefinition::Check(seize, errors)) << errors;
    EXPECT_EQ(selectRequestResource(model, request, false, "OptionalSaveSeize").resource, resourceB);

    request->setSelectionRule(SeizableItem::SelectionRule::LARGESTREMAININGCAPACITY);
    errors.clear();
    EXPECT_TRUE(ModelDataDefinition::Check(seize, errors)) << errors;
    request->setIndex("1+");
    request->setSelectionRule(SeizableItem::SelectionRule::SPECIFICMEMBER);
    errors.clear();
    EXPECT_FALSE(ModelDataDefinition::Check(seize, errors));
    request->setIndex("2");
    EXPECT_THROW(selectRequestResource(model, request, false, "OptionalSaveSeize"), std::runtime_error);

    auto* release = new Release(model, "OptionalSaveRelease");
    auto* releaseRequest = new SeizableItem(set, "1", SeizableItem::SelectionRule::SPECIFICMEMBER);
    release->addReleaseRequests(releaseRequest);
    errors.clear();
    EXPECT_FALSE(ModelDataDefinition::Check(release, errors));
    EXPECT_NE(errors.find("Release.SaveAttribute"), std::string::npos);
    releaseRequest->setSaveAttribute("Entity.SavedMember");
    errors.clear();
    EXPECT_TRUE(ModelDataDefinition::Check(release, errors)) << errors;
}

TEST(SimulatorRuntimeTest, SeizeDynamicSetSelectionReleasesTheSavedMember) {
    Simulator simulator;
    simulator.getPluginManager()->autoInsertPlugins();
    Model* model = simulator.getModelManager()->newModel();
    ASSERT_NE(model, nullptr);
    auto* first = new Resource(model, "DynamicFirst");
    auto* second = new Resource(model, "DynamicSecond");
    auto* set = new Set(model, "DynamicResources");
    set->addElementSet(first);
    set->addElementSet(second);
    auto* queue = new Queue(model, "DynamicQueue");
    auto* create = new Create(model, "DynamicSource");
    create->setMaxCreations(1);
    create->setTimeBetweenCreationsExpression("1");
    auto* seize = new Seize(model, "DynamicSeize");
    seize->setQueue(queue);
    seize->addRequest(new SeizableItem(set, "1", SeizableItem::SelectionRule::LARGESTREMAININGCAPACITY,
                                        "Entity.DynamicMember"));
    auto* release = new Release(model, "DynamicRelease");
    release->addReleaseRequests(new SeizableItem(set, "1", SeizableItem::SelectionRule::SPECIFICMEMBER,
                                                  "Entity.DynamicMember"));
    auto* dispose = new Dispose(model, "DynamicSink");
    create->connectTo(seize);
    seize->connectTo(release);
    release->connectTo(dispose);
    model->getSimulation()->setReplicationLength(10.0, Util::TimeUnit::second);
    ASSERT_TRUE(model->check());
    model->getSimulation()->start();
    EXPECT_EQ(first->getNumberBusy(), 0u);
    EXPECT_EQ(second->getNumberBusy(), 0u);
    EXPECT_TRUE(model->getFutureEvents()->empty());
}

TEST(SimulatorRuntimeTest, SetMembersCreatedAfterSetSurviveTwoRoundTrips) {
    for (bool queues : {false,true}) {
        Simulator source;source.getPluginManager()->autoInsertPlugins();
        auto* model=source.getModelManager()->newModel();auto* set=new Set(model,"ForwardSet");
        for(int i=0;i<4;++i)set->addElementSet(queues?static_cast<ModelDataDefinition*>(new Queue(model,"Member"+std::to_string(i))):static_cast<ModelDataDefinition*>(new Resource(model,"Member"+std::to_string(i))));
        const std::string file="/tmp/genesys-forward-set-"+std::to_string(getpid())+".gen";
        ASSERT_TRUE(model->save(file));
        for(int round=0;round<2;++round){
            Simulator restored;restored.getPluginManager()->autoInsertPlugins();ASSERT_NE(restored.getModelManager()->loadModel(file),nullptr);
            auto* loaded=dynamic_cast<Set*>(restored.getModelManager()->current()->getDataManager()->getDataDefinition("Set","ForwardSet"));ASSERT_NE(loaded,nullptr);
            ASSERT_EQ(loaded->getElementSet()->size(),4u);
            for(int i=0;i<4;++i)EXPECT_EQ(loaded->getElementSet()->getAtRank(i)->getName(),"Member"+std::to_string(i));
            ASSERT_TRUE(restored.getModelManager()->current()->save(file));
        }
        std::remove(file.c_str());
    }
}

TEST(SimulatorRuntimeTest, ReleaseCyclicalAdvancesThroughSetMembersAfterSuccessfulRelease) {
    Simulator simulator;auto* model=simulator.getModelManager()->newModel();
    auto* set=new Set(model,"CyclicalResources");
    for(int i=0;i<3;++i){auto* r=new Resource(model,"Cyclical"+std::to_string(i));r->seize(1);set->addElementSet(r);}
    auto* release=new ReleaseDispatchProbe(model,"CyclicalRelease");release->setReportStatistics(false);
    release->getConnectionManager()->insert(new Dispose(model,"Sink"));
    auto* request=new SeizableItem(set,"1",SeizableItem::SelectionRule::CYCLICAL);release->addReleaseRequests(request);
    auto* entity=model->createEntity("CyclicalEntity",true);
    for(unsigned int expected:{1u,2u,0u}){
        release->_onDispatchEvent(entity,0);
        EXPECT_EQ(request->getLastMemberSeized(),expected);
        EXPECT_EQ(dynamic_cast<Resource*>(set->getElementSet()->getAtRank(expected))->getNumberBusy(),0u);
    }
}

TEST(SimulatorRuntimeTest, SimulationControlDynamicEnabledDefaultsToEnabled) {
    std::string value = "initial";
    SimulationControlString control(
        [&]() { return value; },
        [&](std::string next) { value = std::move(next); },
        "Test", "Element", "Expression");

    EXPECT_TRUE(control.isEnabled());
    EXPECT_FALSE(control.hasDynamicEnabledCondition());
}

TEST(SimulatorRuntimeTest, SimulationControlDynamicEnabledIsEvaluatedOnEveryQuery) {
    std::string value = "initial";
    bool enabled = false;
    SimulationControlString control(
        [&]() { return value; },
        [&](std::string next) { value = std::move(next); },
        "Test", "Element", "Expression");

    control.setDynamicEnabled([&]() { return enabled; });
    EXPECT_TRUE(control.hasDynamicEnabledCondition());
    EXPECT_FALSE(control.isEnabled());

    enabled = true;
    EXPECT_TRUE(control.isEnabled());

    control.clearDynamicEnabledCondition();
    EXPECT_FALSE(control.hasDynamicEnabledCondition());
    EXPECT_TRUE(control.isEnabled());
}

TEST(SimulatorRuntimeTest, PropertyIntrospectionReportsDynamicEnabledStateIndependentlyOfReadOnly) {
    std::string value = "initial";
    bool enabled = false;
    SimulationControlString control(
        [&]() { return value; },
        [&](std::string next) { value = std::move(next); },
        "Test", "Element", "Expression");
    control.setDynamicEnabled([&]() { return enabled; });

    auto descriptor = GenesysKernel::GenesysPropertyIntrospection::describe(&control);
    EXPECT_FALSE(descriptor.readOnly);
    EXPECT_FALSE(descriptor.enabled);
    EXPECT_TRUE(descriptor.hasDynamicEnabledCondition);

    enabled = true;
    descriptor = GenesysKernel::GenesysPropertyIntrospection::describe(&control);
    EXPECT_FALSE(descriptor.readOnly);
    EXPECT_TRUE(descriptor.enabled);
    EXPECT_TRUE(descriptor.hasDynamicEnabledCondition);
}

TEST(SimulatorRuntimeTest, DynamicEnabledPredicateExceptionsRemainObservable) {
    std::string value = "initial";
    SimulationControlString control(
        [&]() { return value; },
        [&](std::string next) { value = std::move(next); },
        "Test", "Element", "Expression");
    control.setDynamicEnabled([]() -> bool {
        throw std::runtime_error("dynamic enabled failure");
    });

    EXPECT_THROW(control.isEnabled(), std::runtime_error);
    EXPECT_THROW(GenesysKernel::GenesysPropertyIntrospection::describe(&control), std::runtime_error);
}
