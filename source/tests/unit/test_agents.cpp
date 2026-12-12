// Unit tests for the agent-based modeling mechanism: one test per item of the verification.

#include <gtest/gtest.h>

#include "kernel/simulator/Simulator.h"
#include "kernel/simulator/essentialPlugins/Counter.h"
#include "kernel/simulator/essentialPlugins/EntityType.h"
#include "kernel/simulator/model/Model.h"
#include "plugins/components/DiscreteProcessing/SourceSink/Create.h"
#include "plugins/components/DiscreteProcessing/SourceSink/Dispose.h"
#include "plugins/components/ModalModel/ModalModel.h"
#include "plugins/data/AI/AISupport.h"
#include "plugins/data/Agents/AgentNetwork.h"

using namespace Plugins;
#include "plugins/data/Agents/LLMBehavior.h"
#include "plugins/data/Agents/LLMWorldModel.h"
#include "plugins/data/Agents/PublicConsultationEnvironment.h"
#include "plugins/data/Agents/TextMessage.h"
#include "plugins/data/Agents/GenericMessage.h"
#include "plugins/data/Agents/RuleBehavior.h"
#include "plugins/data/Agents/RuleDecision.h"
#include "plugins/data/Agents/RuleEnvironment.h"
#include "plugins/data/Agents/RuleWorldModel.h"
#include "plugins/data/ExternalIntegration/CppCompiler.h"
#include "applications/modelSpecific/smarts/Agents/Schelling.h"
#include "kernel/simulator/essentialPlugins/StatisticsCollector.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace GenesysKernel;


namespace {

class TestMessage : public AgentMessage {
public:
	TestMessage(AgentNode* sender, AgentNode* receiver, std::string text, std::string type)
		: AgentMessage(type, sender, receiver), text(std::move(text)) {}
	std::string show() const override { return text; }
	std::string text;
};

class TestWorldModel : public AgentWorldModel {
public:
	explicit TestWorldModel(Model* model, std::string type = "TestWorldModel") : AgentWorldModel(model, type) {}
	void reset() override { value = initial; }
	std::string show() override { return std::to_string(value); }
	int initial = 0;
	int value = 0;
};

class TestDecision : public AgentDecision {
public:
	int value = 0;
	bool applyFails = false;
	bool returnsNull = false;
};

// decide() is given by each test, and apply() stores the decided value in the world model.
class TestBehavior : public AgentBehavior {
public:
	using Decide = std::function<void(const AgentPerception&, const TestWorldModel*, TestDecision*)>;
	TestBehavior(Model* model, Decide decide) : AgentBehavior(model, "TestBehavior"), _decide(std::move(decide)) {}
	std::unique_ptr<AgentDecision> decide(const AgentPerception& perception, const AgentWorldModel* worldModel) override {
		auto decision = std::make_unique<TestDecision>();
		decision->value = static_cast<const TestWorldModel*>(worldModel)->value;
		_decide(perception, static_cast<const TestWorldModel*>(worldModel), decision.get());
		if (decision->returnsNull) return nullptr;
		return decision;
	}
	void apply(AgentDecision* decision, AgentWorldModel* worldModel) override {
		if (static_cast<TestDecision*>(decision)->applyFails) {
			throw std::runtime_error("apply failed");
		}
		static_cast<TestWorldModel*>(worldModel)->value = static_cast<TestDecision*>(decision)->value;
	}
	void endRound(const std::vector<AgentNode*>&) override {
		if (onEndRound) onEndRound();
	}
	std::function<void()> onEndRound;
	std::string worldModelType() const override { return "TestWorldModel"; }
	std::vector<std::string> producedMessageTypes() const override { return produced; }
	std::vector<std::string> acceptedMessageTypes() const override { return accepted; }
	std::vector<std::string> produced{"TestMessage"};
	std::vector<std::string> accepted{"TestMessage"};

private:
	Decide _decide;
};

// Keeps every message it receives, in arrival order, and shows all of them to every agent.
class TestEnvironment : public AgentEnvironment {
public:
	explicit TestEnvironment(Model* model) : AgentEnvironment(model, "TestEnvironment") {}
	std::vector<std::shared_ptr<AgentMessage>> perceive(AgentNode* agent) const override {
		if (onPerceive) onPerceive(agent);
		return received;
	}
	std::function<void(AgentNode*)> onPerceive;
	void apply(const std::vector<std::shared_ptr<AgentMessage>>& messages) override {
		received.insert(received.end(), messages.begin(), messages.end());
	}
	std::vector<std::string> acceptedMessageTypes() const override { return {"TestMessage"}; }
	std::vector<std::shared_ptr<AgentMessage>> received;

protected:
	void _initBetweenReplications() override { received.clear(); }
};

std::vector<std::string> texts(const std::vector<std::shared_ptr<AgentMessage>>& messages) {
	std::vector<std::string> result;
	for (const auto& message : messages) result.push_back(message->show());
	return result;
}

// Law and responses of the controlled mode of the public consultation, one decision per agent and round.
const std::string LAW_TEXT = "Projeto de lei que reduz a jornada de trabalho de 44 para 40 horas semanais, sem redução de salário.";
const std::string CONTROLLED_MODE =
	"Ministerio: {\"action\": \"publish\", \"text\": \"A redução da jornada protege a saúde dos trabalhadores e mantém os salários.\"}\n"
	"Ministerio: {\"action\": \"none\"}\n"
	"Ministerio: {\"action\": \"send\", \"to\": \"Associacao\", \"text\": \"Propomos compensação fiscal às pequenas empresas durante a transição.\"}\n"
	"Ministerio: {\"action\": \"none\"}\n"
	"Sindicato: {\"action\": \"none\"}\n"
	"Sindicato: {\"action\": \"publish\", \"text\": \"Apoiamos a lei, desde que não haja redução de salário.\"}\n"
	"Sindicato: Concordo com tudo.\n"
	"Sindicato: {\"action\": \"none\"}\n"
	"Associacao: {\"action\": \"none\"}\n"
	"Associacao: {\"action\": \"send\", \"to\": \"Ministerio\", \"text\": \"Pedimos compensação para as pequenas empresas.\"}\n"
	"Associacao: {\"action\": \"none\"}\n"
	"Associacao: {\"action\": \"publish\", \"text\": \"Apoiamos a lei com a compensação proposta pelo ministério.\"}\n";

// The memory of an LLM agent split by round, each part ending with the decision of that round.
std::vector<std::string> remembered(const std::string& memory) {
	std::vector<std::string> rounds;
	std::size_t start = 0;
	for (std::size_t decided = memory.find("Decided: "); decided != std::string::npos; decided = memory.find("Decided: ", start)) {
		const std::size_t end = memory.find('\n', decided) + 1;
		rounds.push_back(memory.substr(start, end - start));
		start = end;
	}
	return rounds;
}

// A model with one AgentNetwork, activated by Create -> ModalModel -> Dispose.
class AgentModel {
public:
	Simulator simulator;
	Model* model = simulator.getModelManager()->newModel();
	AgentNetwork* network = new AgentNetwork(model, "Network");
	// Perceptions of each agent, one per round, in every replication.
	std::map<std::string, std::vector<AgentPerception>> perceived;

	AgentModel() { simulator.getPluginManager()->autoInsertPlugins(); }

	// Creates the agents in the given order, all with one behavior whose decide() is \p decide.
	void agents(const std::vector<std::string>& names, TestBehavior::Decide decide) {
		auto* behavior = new TestBehavior(model, [this, decide](const AgentPerception& perception, const TestWorldModel* world, TestDecision* decision) {
			perceived[perception.agent->getName()].push_back(perception);
			decide(perception, world, decision);
		});
		for (const std::string& name : names) {
			auto* agent = new AgentNode(model, name);
			agent->setBehavior(behavior);
			agent->setWorldModel(new TestWorldModel(model));
			network->addNode(agent);
		}
	}
	AgentNode* agent(const std::string& name) { return static_cast<AgentNode*>(network->findNodeByName(name)); }
	TestWorldModel* world(const std::string& name) { return static_cast<TestWorldModel*>(agent(name)->getWorldModel()); }
	// The CppCompiler of the model, created at the first use.
	CppCompiler* compiler() {
		auto* compiler = dynamic_cast<CppCompiler*>(model->getDataManager()->getDataDefinition(Util::TypeOf<CppCompiler>(), "Compiler"));
		return compiler != nullptr ? compiler : new CppCompiler(model, "Compiler");
	}
	// Creates rule-based agents that share one RuleBehavior, each with the given initial values.
	RuleBehavior* ruleAgents(const std::map<std::string, std::string>& initialValues) {
		auto* behavior = new RuleBehavior(model, "Rules");
		behavior->setCppCompiler(compiler());
		for (const auto& [name, values] : initialValues) {
			auto* agent = new AgentNode(model, name);
			agent->setBehavior(behavior);
			auto* world = new RuleWorldModel(model);
			world->setInitialValues(values);
			agent->setWorldModel(world);
			network->addNode(agent);
		}
		return behavior;
	}
	RuleWorldModel* ruleWorld(const std::string& name) { return static_cast<RuleWorldModel*>(agent(name)->getWorldModel()); }
	// The public consultation: three institutions with channels in both directions between the ministry and each of the others.
	LLMBehavior* consultation(const std::string& responses) {
		auto* support = new AISupport(model, "LLM");
		support->setProvider("Simulated");
		support->setSimulatedResponses(responses);
		auto* behavior = new LLMBehavior(model, "Institutions");
		behavior->setAISupport(support);
		for (const std::string name : {"Associacao", "Ministerio", "Sindicato"}) {
			auto* agent = new AgentNode(model, name);
			agent->setBehavior(behavior);
			auto* world = new LLMWorldModel(model);
			world->setPersona("Persona of " + name);
			agent->setWorldModel(world);
			network->addNode(agent);
		}
		for (const std::string other : {"Associacao", "Sindicato"}) {
			channel("Ministerio", other, "TextMessage");
			channel(other, "Ministerio", "TextMessage");
		}
		auto* environment = new PublicConsultationEnvironment(model);
		environment->setLawText(LAW_TEXT);
		network->setEnvironment(environment);
		return behavior;
	}
	LLMWorldModel* llmWorld(const std::string& name) { return static_cast<LLMWorldModel*>(agent(name)->getWorldModel()); }
	StatisticsCollector* collector(const std::string& name) {
		return static_cast<StatisticsCollector*>(model->getDataManager()->getDataDefinition(Util::TypeOf<StatisticsCollector>(), name));
	}
	void channel(const std::string& source, const std::string& destination, const std::string& type = "TestMessage") {
		auto* channel = new AgentChannel(model, source + destination);
		channel->setSource(agent(source));
		channel->setDestination(agent(destination));
		channel->setAcceptedMessageTypes({type});
		network->addEdge(channel);
	}
	TestEnvironment* environment() {
		auto* environment = new TestEnvironment(model);
		network->setEnvironment(environment);
		return environment;
	}
	std::shared_ptr<AgentMessage> message(AgentNode* sender, AgentNode* receiver, std::string text = "", std::string type = "TestMessage") {
		return std::make_shared<TestMessage>(sender, receiver, text, type);
	}
	double now() { return model->getSimulation()->getSimulatedTime(); }
	// Every error written to the tracer, one per line.
	std::string errors() {
		std::string text;
		for (const std::string& error : *model->getTracer()->errorMessages()->list()) text += error + "\n";
		return text;
	}
	double counter(const std::string& name) {
		return static_cast<Counter*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Counter>(), name))->getCountValue();
	}
	// Create -> ModalModel -> Dispose, creating \p perCreation entities at the instants 0, 1, 2, ...
	void simulate(unsigned int entities, unsigned int replications = 1, unsigned int perCreation = 1) {
		flow(entities, replications, perCreation);
		ASSERT_TRUE(model->check());
		model->getSimulation()->start();
	}
	void flow(unsigned int entities, unsigned int replications = 1, unsigned int perCreation = 1) {
		auto* create = new Create(model, "Create");
		create->setEntityType(new EntityType(model, "Token"));
		create->setFirstCreation(0.0);
		create->setTimeBetweenCreationsExpression("1");
		create->setEntitiesPerCreation(perCreation);
		create->setMaxCreations(entities);
		auto* modal = new ModalModel(model, "Modal");
		modal->setNetwork(network);
		create->connectTo(modal);
		modal->connectTo(new Dispose(model, "Dispose"));
		model->getSimulation()->setReplicationLength(100.0, Util::TimeUnit::second);
		model->getSimulation()->setNumberOfReplications(replications);
	}
};

class AgentsTest : public testing::Test, public AgentModel {};

// Credulous agents in a ring where only A starts informed, as in the dissemination example.
std::map<std::string, double> disseminate() {
	AgentModel ring;
	RuleBehavior* credulous = ring.ruleAgents({{"A", "informado=1"}, {"B", ""}, {"C", ""}, {"D", ""}, {"E", ""}, {"F", ""}});
	credulous->setInitializationCode("set(\"informado\", 0); set(\"p\", 0.5);");
	credulous->setDecisionCode(R"(
		if (!get<double>("informado") && !received().empty() && random() < get<double>("p"))
			set("informado", 1);
		if (get<double>("informado"))
			for (const std::string& neighbor : neighbors())
				send(neighbor);
	)");
	const std::vector<std::string> names{"A", "B", "C", "D", "E", "F"};
	for (std::size_t i = 0; i < names.size(); i++) {
		ring.channel(names[i], names[(i + 1) % names.size()], "GenericMessage");
	}
	ring.simulate(8);
	std::map<std::string, double> informed;
	for (const std::string& name : names) {
		informed[name] = ring.ruleWorld(name)->getFields().get<double>("informado");
	}
	return informed;
}

} // namespace

TEST_F(AgentsTest, EachEntityRunsExactlyOneRound) {
	std::vector<double> times;
	agents({"A", "B"}, [&](const AgentPerception& perception, const TestWorldModel*, TestDecision* decision) {
		if (perception.agent->getName() == "A") {
			times.push_back(now());
			decision->messages.push_back(message(perception.agent, agent("B")));
		}
	});
	channel("A", "B");
	channel("B", "A");
	simulate(4, 1, 2);
	EXPECT_EQ(times, (std::vector<double>{0, 0, 1, 1}));
	EXPECT_EQ(network->getRound(), 4u);
	// The second round at the same instant perceives the result of the first one.
	EXPECT_TRUE(perceived["B"][0].messages.empty());
	EXPECT_EQ(perceived["B"][1].messages.size(), 1u);
}

TEST_F(AgentsTest, MessagesArePerceivedOnlyInTheNextRound) {
	agents({"A", "B"}, [&](const AgentPerception& perception, const TestWorldModel*, TestDecision* decision) {
		if (perception.agent->getName() == "A" && network->getRound() == 1) {
			decision->messages.push_back(message(perception.agent, agent("B"), "private"));
			decision->messages.push_back(message(perception.agent, nullptr, "public"));
		}
	});
	channel("A", "B");
	channel("B", "A");
	environment();
	simulate(2);
	EXPECT_TRUE(perceived["B"][0].messages.empty());
	EXPECT_TRUE(perceived["B"][0].environment.empty());
	EXPECT_EQ(texts(perceived["B"][1].messages), (std::vector<std::string>{"private"}));
	EXPECT_EQ(texts(perceived["B"][1].environment), (std::vector<std::string>{"public"}));
}

TEST_F(AgentsTest, PerceptionDoesNotDependOnAgentOrder) {
	agents({"B", "A"}, [&](const AgentPerception& perception, const TestWorldModel*, TestDecision* decision) {
		if (network->getRound() == 1) {
			decision->messages.push_back(message(perception.agent, perception.neighbors[0], perception.agent->getName()));
			decision->messages.push_back(message(perception.agent, nullptr, perception.agent->getName()));
		}
	});
	channel("A", "B");
	channel("B", "A");
	environment();
	simulate(2);
	// A decides before B, and still B does not perceive what A sent in the same round.
	for (const std::string name : {"A", "B"}) {
		EXPECT_TRUE(perceived[name][0].messages.empty());
		EXPECT_TRUE(perceived[name][0].environment.empty());
		EXPECT_EQ(perceived[name][1].messages.size(), 1u);
		EXPECT_EQ(texts(perceived[name][1].environment), (std::vector<std::string>{"A", "B"}));
	}
}

TEST_F(AgentsTest, TwoReplicationsStartFromTheSameState) {
	std::vector<int> values;
	agents({"A", "B"}, [&](const AgentPerception& perception, const TestWorldModel* world, TestDecision* decision) {
		decision->value = world->value + 1;
		if (perception.agent->getName() == "A") {
			values.push_back(world->value);
			decision->messages.push_back(message(perception.agent, agent("B")));
			decision->messages.push_back(message(perception.agent, nullptr));
		}
	});
	channel("A", "B");
	channel("B", "A");
	environment();
	world("A")->initial = 5;
	simulate(2, 2);
	EXPECT_EQ(values, (std::vector<int>{5, 6, 5, 6}));
	ASSERT_EQ(perceived["B"].size(), 4u);
	EXPECT_TRUE(perceived["B"][2].messages.empty());
	EXPECT_TRUE(perceived["B"][2].environment.empty());
	EXPECT_EQ(perceived["B"][3].messages.size(), perceived["B"][1].messages.size());
	EXPECT_EQ(perceived["B"][3].environment.size(), perceived["B"][1].environment.size());
}

TEST_F(AgentsTest, FailureKeepsWorldModelAndMessagesAndSimulationContinues) {
	agents({"A", "B"}, [&](const AgentPerception& perception, const TestWorldModel* world, TestDecision* decision) {
		decision->value = world->value + 1;
		if (perception.agent->getName() == "A" && network->getRound() == 1) {
			decision->messages.push_back(message(perception.agent, agent("B"), "hello"));
		}
		if (perception.agent->getName() == "B" && network->getRound() == 2) {
			throw std::runtime_error("provider unavailable");
		}
	});
	channel("A", "B");
	channel("B", "A");
	simulate(3);
	EXPECT_EQ(network->getRound(), 3u);
	EXPECT_EQ(network->getReplicationFailures(), 1u);
	EXPECT_EQ(world("A")->value, 3);
	EXPECT_EQ(world("B")->value, 2);
	EXPECT_EQ(texts(perceived["B"][1].messages), (std::vector<std::string>{"hello"}));
	EXPECT_EQ(texts(perceived["B"][2].messages), (std::vector<std::string>{"hello"}));
}

TEST_F(AgentsTest, FailureLimitCancelsTheRoundAndStopsTheSimulation) {
	// B fails in the second round of each replication, and the limit counts failures over all replications.
	agents({"A", "B"}, [&](const AgentPerception& perception, const TestWorldModel* world, TestDecision* decision) {
		decision->value = world->value + 1;
		if (perception.agent->getName() == "B" && network->getRound() == 2) {
			throw std::runtime_error("invalid response");
		}
	});
	channel("A", "B");
	channel("B", "A");
	network->setFailureLimit(2);
	network->setFailureLimitPerReplication(false);
	simulate(3, 2);
	EXPECT_EQ(perceived["A"].size(), 5u);
	EXPECT_EQ(world("A")->value, 1);
	EXPECT_EQ(network->getTotalFailures(), 2u);
	EXPECT_EQ(counter("Network.Failures"), 1.0);
	EXPECT_EQ(counter("Network.TotalFailures"), 2.0);
}

TEST_F(AgentsTest, ApplyFailureStopsTheSimulationWithAnError) {
	// B cannot apply its decision in round 2, after A has applied its own.
	agents({"A", "B"}, [&](const AgentPerception& perception, const TestWorldModel* world, TestDecision* decision) {
		decision->value = world->value + 1;
		decision->applyFails = perception.agent->getName() == "B" && network->getRound() == 2;
	});
	channel("A", "B");
	channel("B", "A");
	simulate(4, 2);
	// No other round runs, in this replication or in the next, and the failure is not counted as a failed decision.
	EXPECT_EQ(perceived["A"].size(), 2u);
	EXPECT_EQ(world("A")->value, 2);
	EXPECT_EQ(world("B")->value, 1);
	EXPECT_EQ(network->getTotalFailures(), 0u);
	EXPECT_NE(errors().find("AgentNetwork \"Network\" stopped the simulation in replication 1, round 2: apply of agent \"B\" failed: apply failed."),
	          std::string::npos) << errors();
}

TEST_F(AgentsTest, EndRoundFailureStopsTheSimulationWithAnError) {
	agents({"A", "B"}, [&](const AgentPerception&, const TestWorldModel* world, TestDecision* decision) {
		decision->value = world->value + 1;
	});
	channel("A", "B");
	channel("B", "A");
	static_cast<TestBehavior*>(agent("A")->getBehavior())->onEndRound = [&]() {
		if (network->getRound() == 1) throw 1;
	};
	simulate(3);
	EXPECT_EQ(perceived["A"].size(), 1u);
	EXPECT_EQ(world("A")->value, 1);
	EXPECT_NE(errors().find("round 1: endRound of behavior"), std::string::npos) << errors();
	EXPECT_NE(errors().find("failed: unknown exception."), std::string::npos) << errors();
}

TEST_F(AgentsTest, PerceiveFailureStopsTheSimulationWithAnError) {
	agents({"A", "B"}, [&](const AgentPerception& perception, const TestWorldModel* world, TestDecision* decision) {
		decision->value = world->value + 1;
		decision->messages.push_back(message(perception.agent, nullptr));
	});
	TestEnvironment* shared = environment();
	shared->onPerceive = [&](AgentNode* agent) {
		if (network->getRound() == 2 && agent->getName() == "B") throw std::runtime_error("perceive failed");
	};
	simulate(3);
	// A decided in round 2, but no decision of that round was applied.
	EXPECT_EQ(perceived["A"].size(), 2u);
	EXPECT_EQ(perceived["B"].size(), 1u);
	EXPECT_EQ(world("A")->value, 1);
	EXPECT_EQ(shared->received.size(), 2u);
	EXPECT_NE(errors().find("round 2: perceive of the environment for agent \"B\" failed: perceive failed."), std::string::npos) << errors();
}

TEST_F(AgentsTest, NullDecisionOrNullMessageFailsTheDecision) {
	agents({"A", "B"}, [&](const AgentPerception& perception, const TestWorldModel*, TestDecision* decision) {
		decision->value = 1;
		if (perception.agent->getName() == "A") decision->returnsNull = true;
		if (perception.agent->getName() == "B") decision->messages.push_back(nullptr);
	});
	channel("A", "B");
	channel("B", "A");
	simulate(2);
	EXPECT_EQ(network->getRound(), 2u);
	EXPECT_EQ(network->getTotalFailures(), 4u);
	EXPECT_EQ(world("A")->value, 0);
	EXPECT_EQ(world("B")->value, 0);
}

TEST_F(AgentsTest, CodeThatThrowsAnythingFailsTheDecision) {
	RuleBehavior* behavior = ruleAgents({{"A", ""}, {"B", ""}});
	behavior->setDecisionCode("if (name() == \"A\") throw 1; set(\"x\", 1);");
	channel("A", "B", "GenericMessage");
	channel("B", "A", "GenericMessage");
	simulate(2);
	EXPECT_EQ(network->getRound(), 2u);
	EXPECT_EQ(network->getTotalFailures(), 2u);
	EXPECT_FALSE(ruleWorld("A")->getFields().has("x"));
	EXPECT_EQ(ruleWorld("B")->getFields().get<double>("x"), 1.0);
}

TEST_F(AgentsTest, MessageWithoutAcceptingChannelOrEnvironmentFailsTheDecision) {
	agents({"A", "B", "C"}, [&](const AgentPerception& perception, const TestWorldModel*, TestDecision* decision) {
		decision->value = 1;
		const std::string name = perception.agent->getName();
		if (name == "A") decision->messages.push_back(message(perception.agent, agent("C")));  // no channel from A to C
		if (name == "B") decision->messages.push_back(message(perception.agent, agent("A"), "", "Other"));  // channel does not accept the type
		if (name == "C") decision->messages.push_back(message(perception.agent, nullptr, "", "Other"));  // environment does not accept the type
	});
	channel("A", "B");
	channel("B", "A");
	channel("C", "A");
	environment();
	simulate(1);
	EXPECT_EQ(world("A")->value, 0);
	EXPECT_EQ(world("B")->value, 0);
	EXPECT_EQ(world("C")->value, 0);
}

TEST_F(AgentsTest, MessageOfATypeTheReceiverDoesNotAcceptOrTheSenderDoesNotProduceFailsTheDecision) {
	auto decide = [&](const AgentPerception& perception, const TestWorldModel*, TestDecision* decision) {
		decision->value = 1;
		if (perception.agent->getName() == "A") decision->messages.push_back(message(perception.agent, agent("B"), "", "Y"));
		if (perception.agent->getName() == "B") decision->messages.push_back(message(perception.agent, agent("A"), "", "Z"));
	};
	agents({"A"}, decide);
	agents({"B"}, decide);
	auto* a = static_cast<TestBehavior*>(agent("A")->getBehavior());
	a->produced = {"X", "Y"};
	a->accepted = {"X", "Y", "Z"};
	auto* b = static_cast<TestBehavior*>(agent("B")->getBehavior());
	b->produced = {"X"};
	b->accepted = {"X"};
	channel("A", "B");
	channel("B", "A");
	// The channels accept the types sent, but B does not accept Y and does not produce Z.
	static_cast<AgentChannel*>(network->findEdgeByName("AB"))->setAcceptedMessageTypes({"X", "Y"});
	static_cast<AgentChannel*>(network->findEdgeByName("BA"))->setAcceptedMessageTypes({"X", "Z"});
	simulate(1);
	EXPECT_EQ(network->getTotalFailures(), 2u);
	EXPECT_EQ(world("A")->value, 0);
	EXPECT_EQ(world("B")->value, 0);
}

TEST_F(AgentsTest, EnvironmentReceivesMessagesAlwaysInTheSameOrder) {
	agents({"B", "A"}, [&](const AgentPerception& perception, const TestWorldModel*, TestDecision* decision) {
		decision->messages.push_back(message(perception.agent, nullptr, perception.agent->getName()));
	});
	TestEnvironment* shared = environment();
	simulate(1);
	EXPECT_EQ(texts(shared->received), (std::vector<std::string>{"A", "B"}));
}

TEST_F(AgentsTest, ModelCheckRejectsTheThreeCases) {
	agents({"A", "B"}, [](const AgentPerception&, const TestWorldModel*, TestDecision*) {});
	channel("A", "B");
	channel("B", "A");
	std::string error;
	EXPECT_TRUE(ModelDataDefinition::Check(network, error)) << error;

	auto* ab = static_cast<AgentChannel*>(network->findEdgeByName("AB"));
	ab->setAcceptedMessageTypes({"Other"});
	error.clear();
	EXPECT_FALSE(ModelDataDefinition::Check(network, error));
	EXPECT_NE(error.find("AgentChannel \"AB\" links agents with no message type in common"), std::string::npos);
	ab->setAcceptedMessageTypes({"TestMessage"});

	network->removeEdge(network->findEdgeByName("BA"));
	error.clear();
	EXPECT_FALSE(ModelDataDefinition::Check(network, error));
	EXPECT_NE(error.find("Agent \"B\" produces message type TestMessage"), std::string::npos);
	channel("B", "A");

	agent("A")->setWorldModel(new TestWorldModel(model, "OtherWorldModel"));
	error.clear();
	EXPECT_FALSE(ModelDataDefinition::Check(network, error));
	EXPECT_NE(error.find("Agent \"A\" has a world model of type OtherWorldModel"), std::string::npos);
}

TEST_F(AgentsTest, ModelCheckRejectsAChannelWithAnInvalidEndpointWithoutCrashing) {
	agents({"A", "B"}, [](const AgentPerception&, const TestWorldModel*, TestDecision*) {});
	channel("A", "B");
	channel("B", "A");
	auto* ab = static_cast<AgentChannel*>(network->findEdgeByName("AB"));
	ab->setDestination(nullptr);
	std::string error;
	EXPECT_FALSE(ModelDataDefinition::Check(network, error));
	EXPECT_NE(error.find("has edge \"AB\" with null endpoint"), std::string::npos) << error;
	ab->setDestination(new GraphNode(model, "NotAnAgent"));
	error.clear();
	EXPECT_FALSE(ModelDataDefinition::Check(network, error));
	EXPECT_NE(error.find("has edge \"AB\" whose destination is outside the graph"), std::string::npos) << error;
}

TEST_F(AgentsTest, SaveKeepsEachWorldModelInsideItsAgent) {
	agents({"A", "B"}, [](const AgentPerception&, const TestWorldModel*, TestDecision*) {});
	channel("A", "B");
	channel("B", "A");
	environment();
	network->setFailureLimit(3);
	const std::string filename = testing::TempDir() + "genesys_test_agents.gen";
	ASSERT_TRUE(model->save(filename));
	std::ifstream file(filename);
	const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	std::remove(filename.c_str());
	EXPECT_NE(text.find("AgentNode  \"A\" worldModel.typename=\"TestWorldModel\""), std::string::npos);
	EXPECT_NE(text.find("graphNode[0].worldModel.typename=\"TestWorldModel\""), std::string::npos);
	EXPECT_NE(text.find("environment.typename=\"TestEnvironment\""), std::string::npos);
	EXPECT_NE(text.find("graphEdge[0].acceptedMessageTypes=\"TestMessage\""), std::string::npos);
	EXPECT_NE(text.find("failureLimit=3"), std::string::npos);
	EXPECT_EQ(text.find("TestWorldModel \""), std::string::npos);
	EXPECT_EQ(text.find("TestEnvironment \""), std::string::npos);
}

TEST_F(AgentsTest, PropertiesAreEditableInThePropertyEditor) {
	agents({"A", "B"}, [](const AgentPerception&, const TestWorldModel*, TestDecision*) {});
	channel("A", "B");
	environment();
	auto control = [](ModelDataDefinition* element, const std::string& name) -> GenesysKernel::SimulationControl* {
		for (GenesysKernel::SimulationControl* control : *element->getSimulationControls()->list()) {
			if (control->getName() == name) return control;
		}
		return nullptr;
	};
	auto* other = new TestBehavior(model, [](const AgentPerception&, const TestWorldModel*, TestDecision*) {});
	control(agent("A"), "Behavior")->setValue(other->getName());
	EXPECT_EQ(agent("A")->getBehavior(), other);
	EXPECT_EQ(control(agent("A"), "Behavior")->getValue(), other->getName());
	GenesysKernel::SimulationControl* worldModel = control(agent("A"), "WorldModel");
	EXPECT_TRUE(worldModel->isInlineObjectProperty());
	EXPECT_TRUE(worldModel->isReadOnly());
	EXPECT_EQ(worldModel->getChildSimulationControls(), world("A")->getSimulationControls());
	EXPECT_EQ(control(network, "Environment")->getChildSimulationControls(), network->getEnvironment()->getSimulationControls());

	auto* ab = static_cast<AgentChannel*>(network->findEdgeByName("AB"));
	control(ab, "AcceptedMessageTypes")->setValue("TestMessage, OtherMessage");
	EXPECT_EQ(ab->acceptedMessageTypes(), (std::vector<std::string>{"TestMessage", "OtherMessage"}));
	EXPECT_EQ(control(ab, "AcceptedMessageTypes")->getValue(), "TestMessage OtherMessage");

	control(network, "FailureLimit")->setValue("2");
	control(network, "FailureLimitPerReplication")->setValue("false");
	EXPECT_EQ(network->getFailureLimit(), 2u);
	EXPECT_FALSE(network->isFailureLimitPerReplication());
}

TEST_F(AgentsTest, CountersCountDecisionsAndMessagesOfEachRound) {
	agents({"A", "B"}, [&](const AgentPerception& perception, const TestWorldModel*, TestDecision* decision) {
		if (perception.agent->getName() == "A") {
			decision->messages.push_back(message(perception.agent, agent("B")));
			decision->messages.push_back(message(perception.agent, nullptr));
		}
		if (perception.agent->getName() == "B" && network->getRound() == 2) {
			throw std::runtime_error("invalid response");
		}
	});
	channel("A", "B");
	channel("B", "A");
	environment();
	simulate(3);
	EXPECT_EQ(counter("Network.Decisions"), 5.0);
	EXPECT_EQ(counter("Network.Messages"), 6.0);
	EXPECT_EQ(counter("Network.Failures"), 1.0);
}

TEST_F(AgentsTest, SaveAndLoadKeepAgentsChannelsWorldModelsAndCode) {
	RuleBehavior* behavior = ruleAgents({{"A", "x=10; name=\"first\""}, {"B", "x=20"}});
	behavior->setInitializationCode("set(\"x\", 0);");
	behavior->setDecisionCode("set(\"x\", get<double>(\"x\") + 1);");
	behavior->setIncludes("#include <cmath>");
	behavior->setMeasuredFields("x");
	channel("A", "B", "GenericMessage");
	channel("B", "A", "GenericMessage");
	auto* environment = new RuleEnvironment(model, "Shared");
	environment->setCppCompiler(compiler());
	environment->setInitializationCode("set(\"count\", 0);");
	environment->setUpdateCode("set(\"count\", get<double>(\"count\") + received().size());");
	network->setEnvironment(environment);
	network->setFailureLimit(3);
	flow(2);
	const std::string filename = testing::TempDir() + "genesys_test_agents_rules.gen";
	ASSERT_TRUE(model->save(filename));

	Model* loaded = simulator.getModelManager()->newModel();
	ASSERT_TRUE(loaded->load(filename));
	std::remove(filename.c_str());
	auto* network = dynamic_cast<AgentNetwork*>(loaded->getDataManager()->getDataDefinition(Util::TypeOf<AgentNetwork>(), "Network"));
	ASSERT_NE(network, nullptr);
	EXPECT_EQ(network->getFailureLimit(), 3u);
	EXPECT_EQ(loaded->getDataManager()->getNumberOfDataDefinitions(Util::TypeOf<AgentNode>()), 2u);
	EXPECT_EQ(loaded->getDataManager()->getNumberOfDataDefinitions(Util::TypeOf<RuleWorldModel>()), 0u);
	auto* a = static_cast<AgentNode*>(network->findNodeByName("A"));
	auto* b = static_cast<AgentNode*>(network->findNodeByName("B"));
	auto* loadedBehavior = static_cast<RuleBehavior*>(a->getBehavior());
	EXPECT_EQ(b->getBehavior(), loadedBehavior);
	EXPECT_EQ(loadedBehavior->getInitializationCode(), behavior->getInitializationCode());
	EXPECT_EQ(loadedBehavior->getDecisionCode(), behavior->getDecisionCode());
	EXPECT_EQ(loadedBehavior->getIncludes(), "#include <cmath>");
	EXPECT_EQ(loadedBehavior->getMeasuredFields(), "x");
	ASSERT_NE(loadedBehavior->getCppCompiler(), nullptr);
	EXPECT_EQ(loadedBehavior->getCppCompiler()->getName(), "Compiler");
	EXPECT_EQ(dynamic_cast<RuleWorldModel*>(a->getWorldModel())->getInitialValues(), "name=\"first\"; x=10");
	EXPECT_EQ(dynamic_cast<RuleWorldModel*>(b->getWorldModel())->getInitialValues(), "x=20");
	auto* loadedEnvironment = dynamic_cast<RuleEnvironment*>(network->getEnvironment());
	ASSERT_NE(loadedEnvironment, nullptr);
	EXPECT_EQ(loadedEnvironment->getInitializationCode(), environment->getInitializationCode());
	EXPECT_EQ(loadedEnvironment->getUpdateCode(), environment->getUpdateCode());
	EXPECT_EQ(loadedEnvironment->getCppCompiler(), loadedBehavior->getCppCompiler());
	auto* ab = static_cast<AgentChannel*>(network->findEdgeByName("AB"));
	EXPECT_EQ(ab->getSource(), a);
	EXPECT_EQ(ab->getDestination(), b);
	EXPECT_EQ(ab->acceptedMessageTypes(), (std::vector<std::string>{"GenericMessage"}));

	ASSERT_TRUE(loaded->check());
	loaded->getSimulation()->start();
	EXPECT_EQ(network->getRound(), 2u);
	EXPECT_EQ(dynamic_cast<RuleWorldModel*>(a->getWorldModel())->getFields().get<double>("x"), 12.0);
	EXPECT_EQ(dynamic_cast<RuleWorldModel*>(b->getWorldModel())->getFields().get<double>("x"), 22.0);
	EXPECT_EQ(loadedEnvironment->getFields().get<double>("count"), 0.0);
}

TEST_F(AgentsTest, CodeReadsOnlyItsOwnWorldModelAndMeasuresNumericFields) {
	RuleBehavior* behavior = ruleAgents({{"A", "x=10"}, {"B", "x=20"}});
	behavior->setInitializationCode("set(\"label\", \"text\");");
	behavior->setDecisionCode("set(\"x\", get<double>(\"x\") + 1);");
	behavior->setMeasuredFields("x, label");
	channel("A", "B", "GenericMessage");
	channel("B", "A", "GenericMessage");
	simulate(3);
	EXPECT_EQ(ruleWorld("A")->getFields().get<double>("x"), 13.0);
	EXPECT_EQ(ruleWorld("B")->getFields().get<double>("x"), 23.0);
	EXPECT_EQ(ruleWorld("A")->getFields().get<std::string>("label"), "text");
	// One value of each agent per round, one average over the agents per round, and nothing for a text.
	EXPECT_EQ(collector("Rules.x")->getStatistics()->numElements(), 6u);
	EXPECT_EQ(collector("Rules.x.Average")->getStatistics()->numElements(), 3u);
	EXPECT_DOUBLE_EQ(collector("Rules.x.Average")->getStatistics()->average(), 17.0);
	EXPECT_EQ(collector("Rules.label")->getStatistics()->numElements(), 0u);
}

TEST(AgentsDisseminationTest, SameSeedGivesTheSameResult) {
	const std::map<std::string, double> first = disseminate();
	EXPECT_EQ(first, disseminate());
	EXPECT_EQ(first.at("A"), 1.0);
	EXPECT_GT(first.at("B"), 0.0);
}

TEST_F(AgentsTest, InitialValuesReplaceTheFieldsSetByTheInitializationCode) {
	RuleBehavior* behavior = ruleAgents({{"A", "x=5; label=\"agent A\""}, {"B", ""}});
	behavior->setInitializationCode("set(\"x\", 1); set(\"label\", \"anyone\"); set(\"agent\", name());");
	channel("A", "B", "GenericMessage");
	channel("B", "A", "GenericMessage");
	simulate(1, 2);
	EXPECT_EQ(ruleWorld("A")->getFields().get<double>("x"), 5.0);
	EXPECT_EQ(ruleWorld("A")->getFields().get<std::string>("label"), "agent A");
	EXPECT_EQ(ruleWorld("A")->getFields().get<std::string>("agent"), "A");
	EXPECT_EQ(ruleWorld("B")->getFields().get<double>("x"), 1.0);
	EXPECT_EQ(ruleWorld("B")->getFields().get<std::string>("label"), "anyone");
}

TEST_F(AgentsTest, CheckRejectsCodeThatDoesNotCompileAndCompilesAgainOnlyWhenTheCodeChanges) {
	RuleBehavior* behavior = ruleAgents({{"A", ""}});
	std::string error;
	behavior->setDecisionCode("this is not C++");
	EXPECT_FALSE(ModelDataDefinition::Check(behavior, error));
	EXPECT_NE(error.find("RuleBehavior \"Rules\" code does not compile"), std::string::npos) << error;
	error.clear();
	behavior->setDecisionCode("int value = 0; set(\"pointer\", &value);");
	EXPECT_FALSE(ModelDataDefinition::Check(behavior, error));
	EXPECT_NE(error.find("cannot keep a pointer"), std::string::npos) << error;

	// The code that compiles is the one decide() runs, and checking it again does not compile it again.
	auto decide = [&]() {
		AgentPerception perception;
		perception.agent = agent("A");
		auto decision = behavior->decide(perception, ruleWorld("A"));
		return static_cast<RuleDecision*>(decision.get())->fields.get<double>("x");
	};
	error.clear();
	behavior->setDecisionCode("set(\"x\", 1);");
	ASSERT_TRUE(ModelDataDefinition::Check(behavior, error)) << error;
	EXPECT_EQ(decide(), 1.0);
	const unsigned int compilations = behavior->getCompilations();
	EXPECT_TRUE(ModelDataDefinition::Check(behavior, error));
	EXPECT_EQ(behavior->getCompilations(), compilations);
	behavior->setDecisionCode("set(\"x\", 2);");
	ASSERT_TRUE(ModelDataDefinition::Check(behavior, error)) << error;
	EXPECT_EQ(decide(), 2.0);

	behavior->setCppCompiler(nullptr);
	EXPECT_FALSE(ModelDataDefinition::Check(behavior, error));
	EXPECT_NE(error.find("RuleBehavior \"Rules\" has no CppCompiler"), std::string::npos);

	// The network checks its environment, which is not in the model.
	behavior->setCppCompiler(compiler());
	auto* environment = new RuleEnvironment(model, "Shared");
	environment->setCppCompiler(compiler());
	environment->setUpdateCode("this is not C++");
	network->setEnvironment(environment);
	error.clear();
	EXPECT_FALSE(ModelDataDefinition::Check(network, error));
	EXPECT_NE(error.find("RuleEnvironment \"Shared\" code does not compile"), std::string::npos) << error;
}

TEST_F(AgentsTest, MissingFieldOrFieldOfAnotherTypeFailsTheDecision) {
	RuleBehavior* behavior = ruleAgents({{"A", "kind=\"text\""}, {"B", ""}});
	behavior->setDecisionCode("if (name() == \"A\") get<double>(\"kind\"); else get<double>(\"missing\");");
	channel("A", "B", "GenericMessage");
	channel("B", "A", "GenericMessage");
	simulate(2);
	EXPECT_EQ(network->getRound(), 2u);
	EXPECT_EQ(network->getTotalFailures(), 4u);
}

TEST_F(AgentsTest, FieldsKeepCopiesOfNumbersTextsAndObjects) {
	RuleBehavior* behavior = ruleAgents({{"A", ""}, {"B", ""}});
	behavior->setIncludes("#include <vector>\nstruct Task { int id; std::vector<int> cells; };");
	behavior->setDecisionCode(R"(
		if (name() == "A") {
			Task task{7, {1, 2, 3}};
			Message& message = send("B");
			message.set("type", "cfp");
			message.set("cost", 2.5);
			message.set("task", task);
			set("task", task);
			task.cells.push_back(4);
			if (has("task"))
				set("kept", static_cast<double>(get<Task>("task").cells.size()));
		} else {
			for (const Message& message : received()) {
				set("type", message.get<std::string>("type"));
				set("cost", message.get<double>("cost"));
				set("cells", static_cast<double>(message.get<Task>("task").cells.size()));
				set("sender", message.sender);
			}
		}
	)");
	channel("A", "B", "GenericMessage");
	channel("B", "A", "GenericMessage");
	simulate(2);
	EXPECT_EQ(network->getTotalFailures(), 0u);
	EXPECT_EQ(ruleWorld("B")->getFields().get<std::string>("type"), "cfp");
	EXPECT_EQ(ruleWorld("B")->getFields().get<double>("cost"), 2.5);
	EXPECT_EQ(ruleWorld("B")->getFields().get<double>("cells"), 3.0);
	EXPECT_EQ(ruleWorld("B")->getFields().get<std::string>("sender"), "A");
	EXPECT_EQ(ruleWorld("A")->getFields().get<double>("kept"), 3.0);
	EXPECT_EQ(ruleWorld("A")->getFields().show(), "kept=3; task=<object>");
}

TEST(AgentsFieldsTest, NumbersThatTheTypeReadCannotRepresentAreRefused) {
	rule::Fields fields;
	auto as = [&fields](double value) -> rule::Fields& {
		fields.set("x", value);
		return fields;
	};
	EXPECT_EQ(as(0).get<int>("x"), 0);
	EXPECT_EQ(as(-1).get<int>("x"), -1);
	EXPECT_EQ(as(1.5).get<int>("x"), 1);
	EXPECT_EQ(as(-1.5).get<int>("x"), -1);
	EXPECT_EQ(as(-0.5).get<unsigned int>("x"), 0u);
	EXPECT_THROW(as(-1).get<unsigned int>("x"), std::out_of_range);
	const double nan = std::numeric_limits<double>::quiet_NaN();
	const double infinity = std::numeric_limits<double>::infinity();
	for (double value : {nan, infinity, -infinity}) {
		EXPECT_THROW(as(value).get<int>("x"), std::out_of_range);
		EXPECT_THROW(as(value).get<unsigned long long>("x"), std::out_of_range);
		EXPECT_THROW(as(value).get<float>("x"), std::out_of_range);
	}
	EXPECT_TRUE(std::isnan(as(nan).get<double>("x")));
	// The limits of the integer types and the values just outside them.
	EXPECT_EQ(as(2147483647.0).get<int>("x"), std::numeric_limits<int>::max());
	EXPECT_EQ(as(-2147483648.0).get<int>("x"), std::numeric_limits<int>::min());
	EXPECT_THROW(as(2147483648.0).get<int>("x"), std::out_of_range);
	EXPECT_THROW(as(-2147483649.0).get<int>("x"), std::out_of_range);
	EXPECT_EQ(as(4294967295.0).get<unsigned int>("x"), std::numeric_limits<unsigned int>::max());
	EXPECT_THROW(as(4294967296.0).get<unsigned int>("x"), std::out_of_range);
	EXPECT_EQ(as(-9223372036854775808.0).get<long long>("x"), std::numeric_limits<long long>::min());
	// The maximum of a 64-bit integer becomes 2^63 in a double, already out of the range.
	EXPECT_THROW(as(static_cast<double>(std::numeric_limits<long long>::max())).get<long long>("x"), std::out_of_range);
	EXPECT_EQ(as(18446744073709549568.0).get<unsigned long long>("x"), 18446744073709549568ull);
	EXPECT_THROW(as(18446744073709551616.0).get<unsigned long long>("x"), std::out_of_range);
	EXPECT_EQ(as(1.5).get<float>("x"), 1.5f);
	EXPECT_THROW(as(1e39).get<float>("x"), std::out_of_range);
	// An integer beyond the precision of a double keeps the nearest double.
	fields.set("x", 9007199254740993LL);
	EXPECT_EQ(fields.get<long long>("x"), 9007199254740992LL);
}

TEST_F(AgentsTest, RuleEnvironmentChangesArePerceivedOnlyInTheNextRound) {
	RuleBehavior* behavior = ruleAgents({{"A", ""}, {"B", ""}});
	behavior->setDecisionCode(R"(
		set("seen", environment<double>("count"));
		sendToEnvironment().set("amount", 1);
	)");
	auto* environment = new RuleEnvironment(model, "Shared");
	environment->setCppCompiler(compiler());
	environment->setInitializationCode("set(\"count\", 0);");
	environment->setUpdateCode("for (const Message& message : received()) set(\"count\", get<double>(\"count\") + message.get<double>(\"amount\"));");
	network->setEnvironment(environment);
	simulate(3);
	// The three rounds see 0, 2 and 4, and the environment ends with 6.
	EXPECT_EQ(ruleWorld("A")->getFields().get<double>("seen"), 4.0);
	EXPECT_EQ(ruleWorld("B")->getFields().get<double>("seen"), 4.0);
	EXPECT_EQ(environment->getFields().get<double>("count"), 6.0);
}

TEST_F(AgentsTest, RuleEnvironmentFailureKeepsItsFieldsAndStopsTheSimulation) {
	RuleBehavior* behavior = ruleAgents({{"A", ""}});
	behavior->setDecisionCode("sendToEnvironment();");
	auto* environment = new RuleEnvironment(model, "Shared");
	environment->setCppCompiler(compiler());
	environment->setInitializationCode("set(\"count\", 0);");
	// The second update changes the field and only then fails.
	environment->setUpdateCode(R"(
		set("count", get<double>("count") + 1);
		if (get<double>("count") == 2) throw std::runtime_error("update failed");
	)");
	network->setEnvironment(environment);
	simulate(3);
	EXPECT_EQ(network->getRound(), 2u);
	EXPECT_EQ(environment->getFields().get<double>("count"), 1.0);
	auto perceived = std::static_pointer_cast<GenericMessage>(environment->perceive(agent("A"))[0]);
	EXPECT_EQ(perceived->getContent().fields.get<double>("count"), 1.0);
	EXPECT_NE(errors().find("round 2: apply of the environment failed: update failed."), std::string::npos) << errors();
}

TEST_F(AgentsTest, InitializationFailureStopsTheSimulationWithoutThePartialState) {
	RuleBehavior* behavior = ruleAgents({{"A", ""}, {"B", ""}});
	behavior->setInitializationCode(R"(
		set("x", 1);
		if (name() == "B") throw std::runtime_error("initialization failed");
	)");
	behavior->setDecisionCode("set(\"x\", 2);");
	channel("A", "B", "GenericMessage");
	channel("B", "A", "GenericMessage");
	simulate(2);
	EXPECT_EQ(network->getRound(), 0u);
	EXPECT_FALSE(ruleWorld("B")->getFields().has("x"));
	EXPECT_NE(errors().find("round 0: initialization of behavior \"Rules\" failed: agent \"B\": initialization failed."), std::string::npos) << errors();
}

TEST_F(AgentsTest, EnvironmentInitializationFailureStopsTheSimulation) {
	RuleBehavior* behavior = ruleAgents({{"A", ""}});
	behavior->setDecisionCode("sendToEnvironment();");
	auto* environment = new RuleEnvironment(model, "Shared");
	environment->setCppCompiler(compiler());
	environment->setInitializationCode("set(\"count\", 0); throw std::runtime_error(\"initialization failed\");");
	network->setEnvironment(environment);
	simulate(2);
	EXPECT_EQ(network->getRound(), 0u);
	EXPECT_FALSE(environment->getFields().has("count"));
	EXPECT_NE(errors().find("round 0: initialization of the environment failed: initialization failed."), std::string::npos) << errors();
}

TEST_F(AgentsTest, SimulatedProviderGivesEachAgentItsNthResponseAndRestartsEachReplication) {
	auto* support = new AISupport(model, "LLM");
	support->setProvider("Simulated");
	support->setSimulatedResponses("A: a1\nB: b1\nA: a2\n");
	auto ask = [&](const std::string& agent) { return support->converse(agent, "Agent: " + agent + "\nPersona: none").content; };
	EXPECT_EQ(ask("B"), "b1");
	EXPECT_EQ(ask("A"), "a1");
	EXPECT_EQ(ask("A"), "a2");
	EXPECT_EQ(ask("B"), "{\"action\": \"none\"}");
	ModelDataDefinition::InitBetweenReplications(support);
	EXPECT_EQ(ask("A"), "a1");
}

TEST_F(AgentsTest, ControlledModeRunsTheFourRoundsOfThePublicConsultation) {
	consultation(CONTROLLED_MODE);
	simulate(4, 2);
	// The second replication starts again and gives the same rounds.
	const std::vector<std::string> ministerio = remembered(llmWorld("Ministerio")->getMemory());
	const std::vector<std::string> sindicato = remembered(llmWorld("Sindicato")->getMemory());
	const std::vector<std::string> associacao = remembered(llmWorld("Associacao")->getMemory());
	ASSERT_EQ(ministerio.size(), 4u);
	ASSERT_EQ(associacao.size(), 4u);
	// The statements were published in rounds 1, 2 and 4, and every agent perceives them with the law.
	const std::vector<std::shared_ptr<AgentMessage>> perceived = network->getEnvironment()->perceive(agent("Sindicato"));
	ASSERT_EQ(perceived.size(), 4u);
	EXPECT_EQ(perceived[0]->show(), LAW_TEXT);
	EXPECT_EQ(perceived[1]->getSender(), agent("Ministerio"));
	EXPECT_EQ(perceived[2]->getSender(), agent("Sindicato"));
	EXPECT_EQ(perceived[3]->getSender(), agent("Associacao"));
	// The private message of the association reaches the ministry in round 3, and its answer reaches the association in round 4.
	EXPECT_EQ(ministerio[1], "Decided: none\n");
	EXPECT_EQ(ministerio[2], "Private message from Associacao: Pedimos compensação para as pequenas empresas.\n"
			"Decided: send to Associacao: Propomos compensação fiscal às pequenas empresas durante a transição.\n");
	EXPECT_EQ(associacao[2], "Decided: none\n");
	EXPECT_EQ(associacao[3], "Private message from Ministerio: Propomos compensação fiscal às pequenas empresas durante a transição.\n"
			"Decided: publish: Apoiamos a lei com a compensação proposta pelo ministério.\n");
	// The invalid response of the union in round 3 is a failure, leaves its memory alone and does not stop the simulation.
	EXPECT_EQ(sindicato, (std::vector<std::string>{"Decided: none\n", "Decided: publish: Apoiamos a lei, desde que não haja redução de salário.\n", "Decided: none\n"}));
	EXPECT_EQ(counter("Network.Failures"), 1.0);
	EXPECT_EQ(counter("Network.TotalFailures"), 2.0);
	EXPECT_EQ(network->getRound(), 4u);
}

TEST_F(AgentsTest, LLMMemoryChangesOnlyInApplyEvenWhenTheAgentDoesNotAct) {
	LLMBehavior* behavior = consultation("");
	AgentPerception perception;
	perception.agent = agent("Sindicato");
	perception.environment = network->getEnvironment()->perceive(perception.agent);
	perception.messages.push_back(std::make_shared<TextMessage>(agent("Ministerio"), perception.agent, "Podemos conversar?"));
	std::unique_ptr<AgentDecision> decision = behavior->decide(perception, llmWorld("Sindicato"));
	EXPECT_EQ(llmWorld("Sindicato")->getMemory(), "");
	behavior->apply(decision.get(), llmWorld("Sindicato"));
	// The memory keeps the private messages and the decision. The law comes again from the environment.
	EXPECT_EQ(llmWorld("Sindicato")->getMemory(), "Private message from Ministerio: Podemos conversar?\nDecided: none\n");
}

TEST_F(AgentsTest, LLMResponseMustBeOneJSONObjectWithTheTextFieldsOfItsAction) {
	const std::vector<std::string> invalid{
		R"({"action": "publish", "text": "incomplete")",
		R"({"action": "publish"})",
		R"({"action": "publish", "text": 5})",
		R"({"action": "send", "text": "hello"})",
		R"({"text": "hello"})",
		R"({"action": "dance"})",
		R"(Sure: {"action": "none"})",
		R"({"action": "none"} {"action": "none"})",
		R"({"action": "publish", "text": "a\qb"})",
		R"({"action": "send", "to": "Nobody", "text": "hello"})"};
	std::string responses =
		"Ministerio: " R"({"action": "publish", "text": "quotes \"inside\", backslash \\ and line\nbreak, ação 😀"})" "\n"
		"Ministerio: " R"({"action": "send", "to": "Associacao", "text": "hello", "confidence": 0.9, "tags": ["a", {"b": null}], "final": true})" "\n";
	for (const std::string& response : invalid) responses += "Ministerio: " + response + "\n";
	LLMBehavior* behavior = consultation(responses);
	AgentPerception perception;
	perception.agent = agent("Ministerio");
	perception.neighbors = {agent("Associacao"), agent("Sindicato")};
	auto decide = [&]() { return behavior->decide(perception, llmWorld("Ministerio")); };
	std::unique_ptr<AgentDecision> published = decide();
	ASSERT_EQ(published->messages.size(), 1u);
	EXPECT_EQ(published->messages[0]->show(), "quotes \"inside\", backslash \\ and line\nbreak, ação 😀");
	std::unique_ptr<AgentDecision> sent = decide();
	ASSERT_EQ(sent->messages.size(), 1u);
	EXPECT_EQ(sent->messages[0]->getReceiver(), agent("Associacao"));
	EXPECT_EQ(sent->messages[0]->show(), "hello");
	for (const std::string& response : invalid) {
		EXPECT_THROW(decide(), std::invalid_argument) << response;
	}
}

TEST_F(AgentsTest, SaveAndLoadKeepPersonasLawTextAISupportAndSimulatedResponses) {
	consultation(CONTROLLED_MODE);
	flow(4);
	const std::string filename = testing::TempDir() + "genesys_test_agents_llm.gen";
	ASSERT_TRUE(model->save(filename));

	Model* loaded = simulator.getModelManager()->newModel();
	ASSERT_TRUE(loaded->load(filename));
	std::remove(filename.c_str());
	auto* network = dynamic_cast<AgentNetwork*>(loaded->getDataManager()->getDataDefinition(Util::TypeOf<AgentNetwork>(), "Network"));
	ASSERT_NE(network, nullptr);
	EXPECT_EQ(loaded->getDataManager()->getNumberOfDataDefinitions(Util::TypeOf<LLMWorldModel>()), 0u);
	EXPECT_EQ(loaded->getDataManager()->getNumberOfDataDefinitions(Util::TypeOf<PublicConsultationEnvironment>()), 0u);
	auto* ministerio = static_cast<AgentNode*>(network->findNodeByName("Ministerio"));
	EXPECT_EQ(dynamic_cast<LLMWorldModel*>(ministerio->getWorldModel())->getPersona(), "Persona of Ministerio");
	EXPECT_EQ(dynamic_cast<PublicConsultationEnvironment*>(network->getEnvironment())->getLawText(), LAW_TEXT);
	AISupport* support = static_cast<LLMBehavior*>(ministerio->getBehavior())->getAISupport();
	ASSERT_NE(support, nullptr);
	EXPECT_EQ(support, loaded->getDataManager()->getDataDefinition(Util::TypeOf<AISupport>(), "LLM"));
	EXPECT_EQ(support->getSimulatedResponses(), CONTROLLED_MODE);

	ASSERT_TRUE(loaded->check());
	loaded->getSimulation()->start();
	EXPECT_EQ(network->getRound(), 4u);
	EXPECT_EQ(network->getReplicationFailures(), 1u);
	EXPECT_EQ(dynamic_cast<PublicConsultationEnvironment*>(network->getEnvironment())->getStatements().size(), 3u);
}

TEST_F(AgentsTest, LLMCheckRejectsABehaviorWithoutAISupport) {
	auto* behavior = new LLMBehavior(model, "Institutions");
	std::string error;
	EXPECT_FALSE(ModelDataDefinition::Check(behavior, error));
	EXPECT_NE(error.find("LLMBehavior \"Institutions\" has no AISupport"), std::string::npos) << error;
}

TEST_F(AgentsTest, TokensAndLatencyGetOneValuePerValidDecision) {
	consultation(CONTROLLED_MODE);
	simulate(4);
	// Twelve decisions, one of them failed.
	EXPECT_EQ(collector("Institutions.Tokens")->getStatistics()->numElements(), 11u);
	EXPECT_EQ(collector("Institutions.Latency")->getStatistics()->numElements(), 11u);
	EXPECT_GT(collector("Institutions.Tokens")->getStatistics()->average(), 0.0);
}

TEST_F(AgentsTest, LLMPropertiesAreEditableInThePropertyEditor) {
	consultation("");
	auto control = [](ModelDataDefinition* element, const std::string& name) -> GenesysKernel::SimulationControl* {
		for (GenesysKernel::SimulationControl* control : *element->getSimulationControls()->list()) {
			if (control->getName() == name) return control;
		}
		return nullptr;
	};
	auto* behavior = static_cast<LLMBehavior*>(agent("Ministerio")->getBehavior());
	auto* other = new AISupport(model, "Other");
	control(behavior, "AISupport")->setValue("Other");
	EXPECT_EQ(behavior->getAISupport(), other);
	control(behavior, "PromptTemplate")->setValue("Answer in JSON.");
	EXPECT_EQ(behavior->getPromptTemplate(), "Answer in JSON.");
	control(llmWorld("Ministerio"), "Persona")->setValue("Defends the law.");
	EXPECT_EQ(llmWorld("Ministerio")->getPersona(), "Defends the law.");
	control(network->getEnvironment(), "LawText")->setValue("New text.");
	EXPECT_EQ(static_cast<PublicConsultationEnvironment*>(network->getEnvironment())->getLawText(), "New text.");
	control(other, "SimulatedResponses")->setValue("A: {}");
	EXPECT_EQ(other->getSimulatedResponses(), "A: {}");
}

namespace {
// Schelling model on a small grid.
class SchellingTest : public testing::Test, public AgentModel {
public:
	void schelling(int width, double density, double tolerance, unsigned int rounds) {
		schelling::Build(model, network, width, density, tolerance);
		simulate(rounds);
	}
	const rule::Fields& grid() { return static_cast<RuleEnvironment*>(network->getEnvironment())->getFields(); }
};
} // namespace

TEST_F(SchellingTest, SegregationGrowsUntilEveryAgentIsSatisfied) {
	schelling(12, 0.7, 0.5, 30);
	const auto y = grid().get<std::vector<double>>("y");
	const auto unsatisfied = grid().get<std::vector<int>>("insatisfeitos");
	ASSERT_EQ(y.size(), 31u);
	EXPECT_GT(unsatisfied.front(), 0);
	EXPECT_EQ(unsatisfied.back(), 0);
	EXPECT_GT(y.back(), y.front() + 0.2);
	EXPECT_EQ(network->getTotalFailures(), 0u);
}

// With high density and tolerance, many agents draw the same cells in each round.
TEST_F(SchellingTest, MovesKeepEachAgentInItsOwnCellWithItsGroup) {
	schelling(12, 0.9, 0.7, 5);
	const auto cells = grid().get<std::vector<int>>("grade");
	const auto position = grid().get<std::vector<int>>("posicao");
	const int agents = schelling::Agents(12, 0.9);
	ASSERT_EQ(position.size(), static_cast<std::size_t>(agents));
	EXPECT_EQ(std::count_if(cells.begin(), cells.end(), [](int cell) { return cell >= 0; }), agents);
	EXPECT_EQ(std::set<int>(position.begin(), position.end()).size(), position.size());
	for (int id = 0; id < agents; id++) {
		EXPECT_EQ(cells[position[id]], id % 2);
	}
	EXPECT_GT(grid().get<int>("conflitos"), 0);
	EXPECT_GT(grid().get<int>("movimentos"), 0);
}

TEST_F(SchellingTest, WithZeroToleranceNobodyMoves) {
	schelling(12, 0.7, 0.0, 3);
	EXPECT_EQ(grid().get<int>("movimentos"), 0);
	const auto y = grid().get<std::vector<double>>("y");
	EXPECT_EQ(std::set<double>(y.begin(), y.end()).size(), 1u);
	EXPECT_DOUBLE_EQ(collector("Resident.satisfeito.Average")->getStatistics()->average(), 1.0);
}

TEST(SchellingSeedTest, SameSeedGivesTheSameResult) {
	auto run = []() {
		AgentModel neighborhood;
		schelling::Build(neighborhood.model, neighborhood.network, 12, 0.7, 0.5);
		neighborhood.simulate(10, 2);
		const rule::Fields& grid = static_cast<RuleEnvironment*>(neighborhood.network->getEnvironment())->getFields();
		return std::make_pair(grid.get<std::vector<int>>("grade"), grid.get<std::vector<double>>("y"));
	};
	const auto first = run();
	EXPECT_EQ(first, run());
	EXPECT_GT(first.second.back(), first.second.front());
}
