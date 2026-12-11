// Unit tests for MarkovChainNetwork, the DTMC specialization of DefaultNetwork.

#include <gtest/gtest.h>

#include "kernel/simulator/Event.h"
#include "kernel/simulator/Persistence.h"
#include "kernel/simulator/Plugin.h"
#include "kernel/simulator/PluginInformation.h"
#include "kernel/simulator/PluginManager.h"
#include "kernel/simulator/Simulator.h"
#include "kernel/simulator/essentialPlugins/Attribute.h"
#include "kernel/simulator/essentialPlugins/Entity.h"
#include "kernel/simulator/model/Model.h"
#include "kernel/simulator/model/ModelComponent.h"
#include "plugins/components/ModalModel/ModalModel.h"
#include "plugins/data/ModalModel/MarkovChainNetwork.h"
#include "plugins/data/ModalModel/NetworkActivation.h"

#include <algorithm>
#include <memory>
#include <string>
#include <unistd.h>
#include <vector>

using namespace GenesysKernel;


namespace {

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

class MarkovChainNetworkProbe : public MarkovChainNetwork {
public:
	MarkovChainNetworkProbe(Model* model, const std::string& name = "") : MarkovChainNetwork(model, name) {}
	bool CheckProbe(std::string& errorMessage) { return _check(errorMessage); }
	void SaveInstanceProbe(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues = true) { _saveInstance(fields, saveDefaultValues); }
	bool LoadInstanceProbe(GenesysKernel::PersistenceRecord* fields) { return _loadInstance(fields); }
	void InitBetweenReplicationsProbe() { _initBetweenReplications(); }
};

class ModalModelProbe final : public ModalModel {
public:
	ModalModelProbe(Model* model, const std::string& name) : ModalModel(model, name) {}

	void dispatch(Entity* entity, unsigned int inputPortNumber = 0) {
		_onDispatchEvent(entity, inputPortNumber);
	}
};

class CollectorSinkComponentProbe final : public ModelComponent {
public:
	CollectorSinkComponentProbe(Model* model, const std::string& name)
		: ModelComponent(model, "CollectorSinkComponentProbe", name) {}

	const std::vector<Entity*>& receivedEntities() const {
		return _receivedEntities;
	}

protected:
	void _onDispatchEvent(Entity* entity, unsigned int inputPortNumber) override {
		(void)inputPortNumber;
		_receivedEntities.push_back(entity);
	}

private:
	std::vector<Entity*> _receivedEntities;
};

void drainFutureEvents(Model* model) {
	ASSERT_NE(model, nullptr);
	while (!model->getFutureEvents()->empty()) {
		Event* event = model->getFutureEvents()->front();
		model->getFutureEvents()->pop_front();
		ModelComponent::DispatchEvent(event);
		delete event;
	}
}

MarkovChainNetwork::MarkovTransition* transition(MarkovState* source, MarkovState* destination, double probability, const std::string& name) {
	return new MarkovChainNetwork::MarkovTransition(source, destination, probability, name);
}

} // namespace

TEST(MarkovChainNetworkTest, ProgrammaticStatesBelongToNetworkEditingLevel) {
	Simulator simulator;
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);

	MarkovChainNetwork network(model, "Chain");
	MarkovState a(model, "A");
	MarkovState b(model, "B");
	ASSERT_EQ(a.getLevel(), 0u);
	ASSERT_EQ(b.getLevel(), 0u);

	network.addState(&a);
	network.addState(&b);

	const auto networkLevel = static_cast<unsigned int>(network.getId());
	EXPECT_NE(networkLevel, 0u);
	EXPECT_EQ(a.getLevel(), networkLevel);
	EXPECT_EQ(b.getLevel(), networkLevel);
	network.addState(&a);
	EXPECT_EQ(network.getStates()->size(), 2u);
}

TEST(MarkovChainNetworkTest, SettingInitialStateKeepsExactlyOneNodeMarked) {
	Simulator simulator;
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);
	MarkovChainNetwork network(model, "UniqueInitial");
	MarkovState first(model, "First");
	MarkovState second(model, "Second");
	network.addState(&first);
	network.addState(&second);
	network.setInitialState(&first);
	ASSERT_TRUE(first.isInitialNode());
	network.setInitialState(&second);
	EXPECT_FALSE(first.isInitialNode());
	EXPECT_TRUE(second.isInitialNode());
	EXPECT_EQ(network.getInitialState(), &second);
}

TEST(MarkovChainNetworkTest, TransitionDetachAndRestorePreserveOwnershipAndOrdinal) {
	Simulator simulator;
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);
	MarkovChainNetwork network(model, "UndoableChain");
	MarkovState a(model, "A");
	MarkovState b(model, "B");
	MarkovState c(model, "C");
	network.addState(&a);
	network.addState(&b);
	network.addState(&c);
	auto* first = transition(&a, &b, 0.3, "first");
	auto* middle = transition(&a, &a, 0.4, "middle");
	auto* last = transition(&a, &c, 0.3, "last");
	network.addTransition(first);
	network.addTransition(middle);
	network.addTransition(last);

	unsigned int ordinal = 99;
	auto detached = network.detachTransition(middle, &ordinal);
	ASSERT_TRUE(detached);
	EXPECT_EQ(ordinal, 1u);
	ASSERT_EQ(network.getTransitions()->size(), 2u);
	EXPECT_EQ(network.getTransitions()->list()->front(), first);
	EXPECT_EQ(network.getTransitions()->list()->back(), last);
	ASSERT_TRUE(network.restoreTransition(detached.get(), ordinal));
	detached.release();
	ASSERT_EQ(network.getTransitions()->size(), 3u);
	auto it = network.getTransitions()->list()->begin();
	EXPECT_EQ(*it++, first);
	EXPECT_EQ(*it++, middle);
	EXPECT_EQ(*it, last);
}

TEST(MarkovChainNetworkTest, ConstructionCreatesStepAndStatePorts) {
	Simulator simulator;
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);

	MarkovChainNetwork network(model, "Chain");

	EXPECT_EQ(network.getNumInputPorts(), 1u);
	EXPECT_EQ(network.getInputPortName(0), "step");
	EXPECT_EQ(network.getNumOutputPorts(), 1u);
	EXPECT_EQ(network.getOutputPortName(0), "state");
	EXPECT_EQ(network.getStates()->size(), 0u);
	EXPECT_EQ(network.getTransitions()->size(), 0u);
	EXPECT_EQ(network.getInitialState(), nullptr);
	EXPECT_EQ(network.getCurrentState(), nullptr);
}

TEST(MarkovChainNetworkTest, CheckAcceptsStochasticRowsAndRejectsInvalidRows) {
	Simulator simulator;
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);

	MarkovChainNetworkProbe valid(model, "ValidChain");
	MarkovState a(model, "A");
	MarkovState b(model, "B");
	valid.setInitialState(&a);
	valid.addState(&b);
	valid.addTransition(transition(&a, &a, 0.25, "AA"));
	valid.addTransition(transition(&a, &b, 0.75, "AB"));
	valid.addTransition(transition(&b, &b, 1.0, "BB"));

	std::string errorMessage;
	EXPECT_TRUE(valid.CheckProbe(errorMessage)) << errorMessage;

	MarkovChainNetworkProbe invalid(model, "InvalidChain");
	MarkovState x(model, "X");
	MarkovState y(model, "Y");
	invalid.setInitialState(&x);
	invalid.addState(&y);
	invalid.addTransition(transition(&x, &y, 0.4, "XY"));
	invalid.addTransition(transition(&y, &y, 1.2, "YY"));

	errorMessage.clear();
	EXPECT_FALSE(invalid.CheckProbe(errorMessage));
	EXPECT_NE(errorMessage.find("must sum to 1.0"), std::string::npos);
	EXPECT_NE(errorMessage.find("probability must be in [0,1]"), std::string::npos);
}

TEST(MarkovChainNetworkTest, ActivationPerformsExactlyOneDeterministicStepAndPublishesStateIndex) {
	Simulator simulator;
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);

	MarkovChainNetwork network(model, "Chain");
	MarkovState a(model, "A");
	MarkovState b(model, "B");
	MarkovState c(model, "C");
	network.setInitialState(&a);
	network.addState(&b);
	network.addState(&c);
	network.addTransition(transition(&a, &b, 1.0, "AB"));
	network.addTransition(transition(&b, &c, 1.0, "BC"));
	network.addTransition(transition(&c, &c, 1.0, "CC"));

	NetworkActivationResult first = network.activate(NetworkActivationFrame(network.getNumInputPorts()));
	ASSERT_TRUE(first.isPresent(0));
	EXPECT_EQ(network.getCurrentState(), &b);
	ASSERT_NE(network.getLastTransition(), nullptr);
	EXPECT_EQ(network.getLastTransition()->getName(), "AB");
	EXPECT_DOUBLE_EQ(first.getValue(0), 1.0);
	EXPECT_DOUBLE_EQ(network.getActivationCount(), 1.0);

	NetworkActivationResult second = network.activate(NetworkActivationFrame(network.getNumInputPorts()));
	ASSERT_TRUE(second.isPresent(0));
	EXPECT_EQ(network.getCurrentState(), &c);
	EXPECT_EQ(network.getLastTransition()->getName(), "BC");
	EXPECT_DOUBLE_EQ(second.getValue(0), 2.0);
	EXPECT_DOUBLE_EQ(network.getActivationCount(), 2.0);
}

TEST(MarkovChainNetworkTest, AbsorbingStateRemainsCurrentAcrossActivations) {
	Simulator simulator;
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);

	MarkovChainNetwork network(model, "AbsorbingChain");
	MarkovState absorbing(model, "Absorbing");
	network.setInitialState(&absorbing);
	network.addTransition(transition(&absorbing, &absorbing, 1.0, "Stay"));

	network.activate(NetworkActivationFrame(network.getNumInputPorts()));
	network.activate(NetworkActivationFrame(network.getNumInputPorts()));

	EXPECT_EQ(network.getCurrentState(), &absorbing);
	EXPECT_DOUBLE_EQ(network.getActivationCount(), 2.0);
}

TEST(MarkovChainNetworkTest, ReplicationResetRestoresInitialStateAndSamplerSequence) {
	Simulator simulator;
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);

	MarkovChainNetworkProbe network(model, "Chain");
	MarkovState a(model, "A");
	MarkovState b(model, "B");
	network.setInitialState(&a);
	network.addState(&b);
	network.addTransition(transition(&a, &b, 1.0, "AB"));
	network.addTransition(transition(&b, &b, 1.0, "BB"));

	network.activate(NetworkActivationFrame(network.getNumInputPorts()));
	ASSERT_EQ(network.getCurrentState(), &b);
	ASSERT_DOUBLE_EQ(network.getActivationCount(), 1.0);

	network.InitBetweenReplicationsProbe();

	EXPECT_EQ(network.getCurrentState(), &a);
	EXPECT_DOUBLE_EQ(network.getActivationCount(), 0.0);
}

TEST(MarkovChainNetworkTest, PersistenceRoundTripPreservesStatesTransitionsAndCurrentState) {
	Simulator simulator;
	ASSERT_NE(simulator.getPluginManager()->insert("markovstate.so"), nullptr);
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);

	MarkovChainNetworkProbe source(model, "PersistentChain");
	source.setProbabilityTolerance(1e-8);
	MarkovState a(model, "A");
	MarkovState b(model, "B");
	MarkovState c(model, "C");
	source.setInitialState(&a);
	source.addState(&b);
	source.addState(&c);
	source.addTransition(transition(&a, &b, 1.0, "AB"));
	source.addTransition(transition(&b, &c, 1.0, "BC"));
	source.addTransition(transition(&c, &c, 1.0, "CC"));
	source.setCurrentState(&b);

	FakeModelPersistenceRuntime persistence;
	GenesysKernel::PersistenceRecord fields(persistence);
	source.SaveInstanceProbe(&fields, true);

	MarkovChainNetworkProbe loaded(model, "LoadedChain");
	ASSERT_TRUE(loaded.LoadInstanceProbe(&fields));

	EXPECT_EQ(loaded.getNumInputPorts(), 1u);
	EXPECT_EQ(loaded.getNumOutputPorts(), 1u);
	EXPECT_DOUBLE_EQ(loaded.getProbabilityTolerance(), 1e-8);
	ASSERT_EQ(loaded.getStates()->size(), 3u);
	ASSERT_EQ(loaded.getTransitions()->size(), 3u);
	ASSERT_NE(loaded.getInitialState(), nullptr);
	ASSERT_NE(loaded.getCurrentState(), nullptr);
	EXPECT_EQ(loaded.getInitialState()->getName(), "A");
	EXPECT_EQ(loaded.getCurrentState()->getName(), "B");

	auto* loadedTransition = loaded.getTransitions()->front();
	ASSERT_NE(loadedTransition, nullptr);
	EXPECT_EQ(loadedTransition->getName(), "AB");
	EXPECT_EQ(loadedTransition->getSource()->getName(), "A");
	EXPECT_EQ(loadedTransition->getDestination()->getName(), "B");
	EXPECT_DOUBLE_EQ(loadedTransition->getProbability(), 1.0);
}

TEST(MarkovChainNetworkTest, StochasticSequenceReproducibleAfterReplicationReset) {
	Simulator simulator;
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);

	MarkovChainNetworkProbe network(model, "ReproChain");
	MarkovState a(model, "A");
	MarkovState b(model, "B");
	MarkovState c(model, "C");
	network.setInitialState(&a);
	network.addState(&b);
	network.addState(&c);
	// Non-trivial stochastic row from A; B and C return to A so each step reuses the sampler.
	network.addTransition(transition(&a, &b, 0.35, "AB"));
	network.addTransition(transition(&a, &c, 0.65, "AC"));
	network.addTransition(transition(&b, &a, 1.0, "BA"));
	network.addTransition(transition(&c, &a, 1.0, "CA"));

	auto captureSequence = [&](std::vector<std::string>& names) {
		names.clear();
		network.setCurrentState(&a);
		const NetworkActivationFrame frame(network.getNumInputPorts());
		for (unsigned int i = 0; i < 32; i++) {
			network.activate(frame);
			if (network.getCurrentState() == nullptr) {
				return false;
			}
			names.push_back(network.getCurrentState()->getName());
		}
		return true;
	};

	std::vector<std::string> first;
	std::vector<std::string> second;
	ASSERT_TRUE(captureSequence(first));
	network.InitBetweenReplicationsProbe();
	ASSERT_TRUE(captureSequence(second));

	ASSERT_EQ(first.size(), 32u);
	EXPECT_EQ(second, first);
	// Sanity: a non-trivial stochastic row must not collapse to a single destination.
	EXPECT_TRUE(std::find(first.begin(), first.end(), "B") != first.end());
	EXPECT_TRUE(std::find(first.begin(), first.end(), "C") != first.end());
}

TEST(MarkovChainNetworkTest, EmpiricalFrequencyUsesConfiguredProbabilities) {
	Simulator simulator;
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);

	MarkovChainNetwork network(model, "SamplingChain");
	MarkovState a(model, "A");
	MarkovState b(model, "B");
	MarkovState c(model, "C");
	network.setInitialState(&a);
	network.addState(&b);
	network.addState(&c);
	network.addTransition(transition(&a, &b, 0.25, "AB"));
	network.addTransition(transition(&a, &c, 0.75, "AC"));
	network.addTransition(transition(&b, &b, 1.0, "BB"));
	network.addTransition(transition(&c, &c, 1.0, "CC"));

	unsigned int bCount = 0;
	unsigned int cCount = 0;
	const unsigned int samples = 1000;
	for (unsigned int i = 0; i < samples; i++) {
		network.setCurrentState(&a);
		network.activate(NetworkActivationFrame(network.getNumInputPorts()));
		if (network.getCurrentState() == &b) {
			bCount++;
		} else if (network.getCurrentState() == &c) {
			cCount++;
		}
	}

	const double bFrequency = static_cast<double>(bCount) / static_cast<double>(samples);
	const double cFrequency = static_cast<double>(cCount) / static_cast<double>(samples);
	EXPECT_GT(bFrequency, 0.18);
	EXPECT_LT(bFrequency, 0.32);
	EXPECT_GT(cFrequency, 0.68);
	EXPECT_LT(cFrequency, 0.82);
}

TEST(MarkovChainNetworkTest, SharedChainActivatedThroughTwoModalModelsKeepsNetworkOwnedState) {
	Simulator simulator;
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);

	MarkovChainNetwork network(model, "SharedChain");
	MarkovState a(model, "A");
	MarkovState b(model, "B");
	MarkovState c(model, "C");
	network.setInitialState(&a);
	network.addState(&b);
	network.addState(&c);
	network.addTransition(transition(&a, &b, 1.0, "AB"));
	network.addTransition(transition(&b, &c, 1.0, "BC"));
	network.addTransition(transition(&c, &c, 1.0, "CC"));
        Plugins::Attribute stateAttribute(model, "SharedState");

	ModalModelProbe modalA(model, "ModalA");
	ModalModelProbe modalB(model, "ModalB");
	CollectorSinkComponentProbe sinkA(model, "SinkA");
	CollectorSinkComponentProbe sinkB(model, "SinkB");
	modalA.getConnectionManager()->insert(&sinkA);
	modalB.getConnectionManager()->insert(&sinkB);
	modalA.setNetwork(&network);
	modalB.setNetworkName("SharedChain");
	modalA.setOutputBinding(0, "SharedState");
	modalB.setOutputBinding(0, "SharedState");

	Entity* entityA = model->createEntity("EntityA", true);
	Entity* entityB = model->createEntity("EntityB", true);
	modalA.dispatch(entityA);
	modalB.dispatch(entityB);
	drainFutureEvents(model);

	EXPECT_EQ(network.getCurrentState(), &c);
	EXPECT_DOUBLE_EQ(network.getActivationCount(), 2.0);
	ASSERT_EQ(sinkA.receivedEntities().size(), 1u);
	ASSERT_EQ(sinkB.receivedEntities().size(), 1u);
	EXPECT_DOUBLE_EQ(entityA->getAttributeValue("SharedState"), 1.0);
	EXPECT_DOUBLE_EQ(entityB->getAttributeValue("SharedState"), 2.0);
	EXPECT_EQ(modalB.getNetwork(), &network);
	(void)stateAttribute;
}

TEST(MarkovChainNetworkTest, ModelFileRoundTripPreservesStatesProbabilitiesIdentityAndActivation) {
	Simulator simulator;
	simulator.getPluginManager()->autoInsertPlugins();
	Model* model = simulator.getModelManager()->newModel();
	ASSERT_NE(model, nullptr);

	MarkovChainNetwork* network = new MarkovChainNetwork(model, "FileChain");
	network->setProbabilityTolerance(1e-8);
	MarkovState* a = new MarkovState(model, "A");
	MarkovState* b = new MarkovState(model, "B");
	MarkovState* c = new MarkovState(model, "C");
	network->setInitialState(a);
	network->addState(b);
	network->addState(c);
	network->addTransition(transition(a, b, 1.0, "AB"));
	network->addTransition(transition(b, c, 1.0, "BC"));
	network->addTransition(transition(c, c, 1.0, "CC"));

	std::string errorMessage;
	ASSERT_TRUE(ModelDataDefinition::Check(network, errorMessage)) << errorMessage;

	const std::string filename = "/tmp/genesys_markov_model_roundtrip_" + std::to_string(::getpid()) + ".gen";
	::unlink(filename.c_str());
	ASSERT_TRUE(model->save(filename));

	Model* loadedModel = simulator.getModelManager()->newModel();
	ASSERT_TRUE(loadedModel->load(filename));
	(void)loadedModel->check();

	MarkovChainNetwork* loadedNetwork = dynamic_cast<MarkovChainNetwork*>(
		loadedModel->getDataManager()->getDataDefinition(Util::TypeOf<MarkovChainNetwork>(), "FileChain"));
	ASSERT_NE(loadedNetwork, nullptr);
	EXPECT_DOUBLE_EQ(loadedNetwork->getProbabilityTolerance(), 1e-8);
	ASSERT_EQ(loadedNetwork->getStates()->size(), 3u);
	ASSERT_EQ(loadedNetwork->getTransitions()->size(), 3u);
	ASSERT_EQ(loadedModel->getDataManager()->getDataDefinitionList(Util::TypeOf<MarkovState>())->size(), 3u);

	ModelDataDefinition* aCanonical =
		loadedModel->getDataManager()->getDataDefinition(Util::TypeOf<MarkovState>(), "A");
	ModelDataDefinition* bCanonical =
		loadedModel->getDataManager()->getDataDefinition(Util::TypeOf<MarkovState>(), "B");
	ModelDataDefinition* cCanonical =
		loadedModel->getDataManager()->getDataDefinition(Util::TypeOf<MarkovState>(), "C");
	ASSERT_NE(aCanonical, nullptr);
	ASSERT_NE(bCanonical, nullptr);
	ASSERT_NE(cCanonical, nullptr);
	EXPECT_EQ(loadedNetwork->getInitialState(), aCanonical);
	EXPECT_EQ(loadedNetwork->getCurrentState(), aCanonical);
	for (MarkovState* state : *loadedNetwork->getStates()->list()) {
		ASSERT_NE(state, nullptr);
		EXPECT_EQ(state, loadedModel->getDataManager()->getDataDefinition(Util::TypeOf<MarkovState>(), state->getName()));
	}

	NetworkActivationResult step1 = loadedNetwork->activate(NetworkActivationFrame(loadedNetwork->getNumInputPorts()));
	EXPECT_TRUE(step1.isPresent(0));
	EXPECT_EQ(loadedNetwork->getCurrentState(), bCanonical);
	NetworkActivationResult step2 = loadedNetwork->activate(NetworkActivationFrame(loadedNetwork->getNumInputPorts()));
	EXPECT_TRUE(step2.isPresent(0));
	EXPECT_EQ(loadedNetwork->getCurrentState(), cCanonical);
	NetworkActivationResult step3 = loadedNetwork->activate(NetworkActivationFrame(loadedNetwork->getNumInputPorts()));
	EXPECT_TRUE(step3.isPresent(0));
	EXPECT_EQ(loadedNetwork->getCurrentState(), cCanonical);

	::unlink(filename.c_str());
}

TEST(MarkovChainNetworkTest, PluginRegistrationCreatesMarkovNetworkDataDefinitions) {
	Simulator simulator;
	Plugin* statePlugin = simulator.getPluginManager()->insert("markovstate.so");
	Plugin* networkPlugin = simulator.getPluginManager()->insert("markovchainnetwork.so");
	ASSERT_NE(statePlugin, nullptr);
	ASSERT_NE(networkPlugin, nullptr);
	Model* model = simulator.getModelManager()->newModel();

	ModelDataDefinition* state = statePlugin->newInstance(model, "S");
	ModelDataDefinition* network = networkPlugin->newInstance(model, "Chain");

	EXPECT_NE(dynamic_cast<MarkovState*>(state), nullptr);
	EXPECT_NE(dynamic_cast<MarkovChainNetwork*>(network), nullptr);

	std::unique_ptr<GenesysKernel::PluginInformation> info(MarkovChainNetwork::GetPluginInformation());
	ASSERT_NE(info, nullptr);
	EXPECT_FALSE(info->isComponent());
	EXPECT_EQ(info->getPluginTypename(), Util::TypeOf<MarkovChainNetwork>());
	EXPECT_EQ(info->getCategory(), "ModalModel");
	ASSERT_NE(info->getDataDefinitionLoader(), nullptr);
	ASSERT_NE(info->getDataDefinitionConstructor(), nullptr);
}
