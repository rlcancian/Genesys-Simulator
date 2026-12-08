# Agent-based modeling

The agent mechanism lives in `source/plugins/data/Agents`. An `AgentNetwork` is a
`DirectedGraphNetwork` that a `ModalModel` activates. Each entity that reaches the
`ModalModel` runs one synchronous round of the agents, so the `Create` that feeds it sets when
the rounds happen and how many there are. The simulation clock, the replications, the
persistence and the statistics are the ones of GenESyS.

## Classes

| Class | Role |
|---|---|
| `AgentNetwork` | Runs the rounds, checks the model and applies the failure policy. Owns the optional environment. |
| `AgentNode` | One agent. References the behavior of its type and owns its world model. |
| `AgentChannel` | Directed link between two agents, with the message types it accepts. |
| `MessageBroker` | Keeps the messages sent in a round and delivers them in the next one. |
| `AgentBehavior` | Extension point: how a type of agent decides and how a decision changes its world model. |
| `AgentWorldModel` | Extension point: what one agent is and knows. |
| `AgentEnvironment` | Extension point: what every agent perceives of the shared environment and how messages change it. |
| `AgentMessage` | Extension point: a message to another agent or, with no receiver, to the environment. |
| `AgentDecision` | The decision of one agent in one round, with the messages it sends. Subclassed when `apply` needs more. |

Two specializations come with the mechanism. `RuleBehavior`, `RuleWorldModel`, `RuleDecision`,
`GenericMessage` and `RuleEnvironment` run C++ code written by the modeler in properties of the
model, compiled by a `CppCompiler` at the model check. `LLMBehavior`, `LLMWorldModel`,
`LLMDecision`, `TextMessage` and `PublicConsultationEnvironment` consult an LLM through an
`AISupport`.

## A round

1. Perceive. For each agent, sorted by name, the network gathers the messages the broker has for
   it, what it perceives of the environment and the agents its outgoing channels reach.
2. Decide. The network calls `decide(perception, worldModel)`, which returns an `AgentDecision`
   and must not change any state. The type of each message of the decision must be produced by
   the behavior of the sender and accepted by a channel from the sender to the receiver and by
   the behavior of the receiver or, with no receiver, by the environment. An exception of any type
   thrown by `decide`, a null decision or message, or an invalid message fails the decision.
3. Apply. Failed decisions are counted. When the failure limit is reached the round is cancelled
   and the simulation stops. Otherwise the network calls `apply(decision, worldModel)` for every
   valid decision, gives the messages to the broker and to the environment, and redelivers the
   messages of the agents whose decision failed.
4. Record. Each behavior gets `endRound(agents)` to record its measures, the network counts
   decisions, messages and failures, and the trace receives, at level `L5_event`, one line per
   agent with the replication, time, round, decision, messages and world model.

The failure limit covers only failed decisions, which change no state. A failure in the
initialization of a behavior or of the environment, in `perceive` or `apply` of the environment,
or in `apply` or `endRound` of a behavior would leave the state inconsistent, so the network
writes an error with the step, the replication and the round and stops the simulation, whatever
the failure limit.

Since every agent decides before any decision is applied, a message is perceived only in the next
round, and what an agent perceives does not depend on the order of the agents. The random numbers
do depend on it: the rule-based agents of a behavior draw from one sampler in the order of their
names, so renaming or adding an agent, or an agent that draws more numbers, changes the numbers
the others receive, even with the same seed.

## Creating a new type of agent

Most new types of agents need no new class: write their decision as code in a `RuleBehavior`, as
shown in the next section. Write subclasses of the extension points and register them as plugins
only for what the code does not cover, as the LLM agents do.

- `AgentWorldModel`: keep the initial configuration in fields saved by `_saveInstance` and loaded
  by `_loadInstance`, and the execution state in fields that `reset()` sets back to the initial
  configuration at each replication. `show()` is what the trace prints. The world model is saved
  inside the record of its agent, so it is created with `insertIntoModel` false by the base class.
- `AgentBehavior`: implement `decide`, `apply`, `worldModelType`, `producedMessageTypes` and
  `acceptedMessageTypes`. The model check refuses an agent whose world model is not of the type
  the behavior names, a channel between agents with no message type in common and an agent that
  produces a type that neither the environment nor its channels accept. Override `endRound` and
  `_createInternalStatisticReporters` to create counters and collectors. A behavior is shared by
  all the agents of its type, so any per-agent state belongs to the world model.
- `AgentDecision`: add the fields `apply` needs beyond the messages, such as the fields set by the
  code of a rule-based agent. `show()` is what the trace prints.
- `AgentMessage`: give it a type name, usually `Util::TypeOf<YourMessage>()`, and a `show()`.
- `AgentEnvironment` (optional): implement `perceive(agent)`, `apply(messages)`, which receives
  the messages of a round ordered by sender name and resolves conflicts between them, and
  `acceptedMessageTypes`. Clear the state in `_initBetweenReplications`. The environment is saved
  inside the record of its network.

Each class that is a model element (behavior, world model, environment) needs the usual
`GetPluginInformation`, `LoadInstance` and `NewInstance`, category `Agents`, and an entry in
`source/plugins/PluginConnectorDummyImpl1.cpp`, since GenESyS only saves and loads registered
types. `LoadInstance` must return an object for an empty record, because the simulator probes
every plugin with one. It returns `nullptr` only to wait for another element the record names,
as `AgentNode` waits for its behavior and `LLMBehavior` for its `AISupport`. Properties shown in
the property editor are `SimulationControl` objects created in the constructor.

`RuleBehavior` is a complete example of properties, persistence, check and statistics.

## Building a model with agents

```cpp
auto* network = new AgentNetwork(model, "Network");
auto* compiler = new CppCompiler(model, "Compiler");
auto* behavior = new RuleBehavior(model, "Credulous");
behavior->setCppCompiler(compiler);
behavior->setInitializationCode(R"(set("informed", 0); set("p", 0.5);)");
behavior->setDecisionCode(R"(
	if (!get<double>("informed") && !received().empty() && random() < get<double>("p"))
		set("informed", 1);
	if (get<double>("informed"))
		for (auto& neighbor : neighbors())
			send(neighbor);
)");
behavior->setMeasuredFields("informed");

auto* agent = new AgentNode(model, "Agent000");
agent->setBehavior(behavior);
auto* world = new RuleWorldModel(model);           // owned by the agent
world->setInitialValues("informed = 1");
agent->setWorldModel(world);
network->addNode(agent);

auto* channel = new AgentChannel(model, "Agent000_Agent001");
channel->setSource(agent);
channel->setDestination(other);
channel->setAcceptedMessageTypes({Util::TypeOf<GenericMessage>()});
network->addEdge(channel);

network->setEnvironment(environment);   // optional, owned by the network
network->setFailureLimit(0);            // 0 never stops; otherwise stop after N failures
network->setFailureLimitPerReplication(true);

auto* create = new Create(model, "Rounds");      // one round per entity
create->setTimeBetweenCreationsExpression("1", Util::TimeUnit::second);
create->setMaxCreations(rounds);
auto* modal = new ModalModel(model, "Agents");
modal->setNetwork(network);
create->connectTo(modal);
modal->connectTo(new Dispose(model, "Done"));
```

The code of a rule-based agent is the body of a method of a class derived from `rule::Agent`,
declared in `source/plugins/data/Agents/RuleCode.h`, so it calls these methods directly:

| Method | What it does |
|---|---|
| `name()`, `round()` | Name of the agent and round of the network, from 1 in each replication |
| `get<T>(field)`, `has(field)` | Reads a field of the world model as it was at the start of the round |
| `set(field, value)` | Writes a field, applied to the world model after every agent decides |
| `received()` | Messages received, each with `sender`, `receiver` and `get<T>(field)` |
| `neighbors()` | Agents that the outgoing channels reach |
| `send(agent)`, `sendToEnvironment()` | New message, whose fields the code fills with `set` |
| `environment<T>(field)` | Reads a field of a `RuleEnvironment` |
| `random()` | Uniform number in [0, 1) from the sampler of GenESyS |

A field keeps a copy of a number, kept as `double`, a text, kept as `std::string`, or an object of
a type declared in the includes, so the same declaration must be in the code of the sender and of
the receiver. A pointer is refused at compilation. Reading a missing field, a field of another
type or a number that the type read cannot represent, such as NaN or a value out of the range of an
integer, throws, which fails the decision. An integer read from a number truncates its fractional
part. The initialization code builds the world model common to
the agents of the behavior at each replication, and the `InitialValues` of the `RuleWorldModel` of
each agent replace numbers and texts of it, as `informed = 1; name = "first"`.

The code is compiled at the model check, once per behavior and environment, and compiled again
only when it changes. Libraries are kept in `genesys-rule-code-<uid>` in the temporary directory,
so another execution with the same code does not compile it again. A `RuleEnvironment` has an
initialization code and an update code, which receives with `received()` the messages sent to the
environment in the round, ordered by sender, and changes its fields with `get` and `set`.

LLM agents need an `AISupport` referenced by the `LLMBehavior` and an `LLMWorldModel` with the
persona of each agent. For tests without an LLM, set the provider of the `AISupport` to
`Simulated` and write its `SimulatedResponses` one per line as `agent: response`. The n-th
decision of an agent receives its n-th response, an agent with no response left does not act,
and the count starts again at each replication. A response is a JSON object whose `action` is
`publish` with a `text`, `send` with a `to` and a `text`, or `none`.

## Examples and tests

- `source/applications/modelSpecific/smarts/Agents/Smart_InformationDissemination.cpp`, preset
  `terminal-smart-information-dissemination`: credulous and skeptical rule-based agents that send
  notices to their neighbors on a ring, a random network or a small world.
- `source/applications/modelSpecific/smarts/Agents/Smart_Schelling.cpp`, preset
  `terminal-smart-schelling`: the Schelling segregation model of the chapter on agent-based
  modeling of R. L. Cancian, with the grid in a `RuleEnvironment` whose update code moves the
  agents and resolves the conflicts between them. The model is built in `Schelling.h`, which the
  tests also use.
- `source/applications/modelSpecific/smarts/Agents/Smart_PublicConsultation.cpp`, preset
  `terminal-smart-public-consultation`: three LLM agents on a public consultation, in a
  controlled mode with the simulated provider or a demonstration mode with an LLM provider.
- `source/tests/unit/test_agents.cpp`, target `genesys_test_agents`, label `abm`.

```sh
cmake --preset terminal-smart-schelling
cmake --build --preset terminal-smart-schelling
./build/terminal-smart-schelling/source/applications/modelSpecific/genesys_modelspecific_app --size=51 --density=0.7 --tolerance=0.5 --rounds=40
```
