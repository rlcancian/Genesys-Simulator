#include "AgentNetwork.h"
#include "AgentPersistence.h"

#include "kernel/simulator/PluginInformation.h"
#include "kernel/simulator/essentialPlugins/Counter.h"
#include "kernel/simulator/model/Model.h"
#include "plugins/data/ExternalIntegration/CppCompiler.h"

#include <algorithm>
#include <functional>
#include <stdexcept>

#ifdef PLUGINCONNECT_DYNAMIC
extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &AgentNetwork::GetPluginInformation;
}
#endif

namespace {
bool contains(const std::vector<std::string>& types, const std::string& type) {
	return std::find(types.begin(), types.end(), type) != types.end();
}

// Text of the exception being handled, also of one that does not derive from std::exception. Called inside a catch block.
std::string currentError() {
	try {
		throw;
	} catch (const std::exception& e) {
		return e.what();
	} catch (...) {
		return "unknown exception";
	}
}
}

AgentNetwork::AgentNetwork(Model* model, std::string name)
	: DirectedGraphNetwork(model, name, Util::TypeOf<AgentNetwork>()) {
	addInputPort("tick");
	addOutputPort("completed");
	// The environment belongs to the network, so its properties are shown inline and it cannot be replaced here.
	auto* environment = new SimulationControlGenericClassNotDC<ModelDataDefinition*, Model*, ModelDataDefinition>(
		_parentModel, [this]() -> ModelDataDefinition* { return _environment; }, nullptr,
		Util::TypeOf<AgentNetwork>(), getName(), "Environment");
	auto* limit = new SimulationControlUInt(
		std::bind(&AgentNetwork::getFailureLimit, this), std::bind(&AgentNetwork::setFailureLimit, this, std::placeholders::_1),
		Util::TypeOf<AgentNetwork>(), getName(), "FailureLimit", "Failed decisions that stop the simulation. Zero never stops it.");
	auto* perReplication = new SimulationControlBool(
		std::bind(&AgentNetwork::isFailureLimitPerReplication, this), std::bind(&AgentNetwork::setFailureLimitPerReplication, this, std::placeholders::_1),
		Util::TypeOf<AgentNetwork>(), getName(), "FailureLimitPerReplication", "Counts failures per replication or over all replications.");
	for (SimulationControl* control : std::vector<SimulationControl*>{environment, limit, perReplication}) {
		_parentModel->getControls()->insert(control);
		_addSimulationControl(control);
	}
}

AgentNetwork::~AgentNetwork() {
	delete _environment;
}

PluginInformation* AgentNetwork::GetPluginInformation() {
	PluginInformation* info = new PluginInformation(Util::TypeOf<AgentNetwork>(), &AgentNetwork::LoadInstance, &AgentNetwork::NewInstance);
	info->setCategory("Agents");
	info->setDataDefinitionBaseTypeName(Util::TypeOf<DirectedGraphNetwork>());
	info->setDescriptionHelp("Network of agents and channels that runs one synchronous round each time a ModalModel activates it.");
	return info;
}

ModelDataDefinition* AgentNetwork::LoadInstance(Model* model, PersistenceRecord* fields) {
	// Agents load only after their behaviors, and the environment after its CppCompiler. Until then, the loader tries this network again.
	for (unsigned int i = 0; i < fields->loadField("graphNodesSize", 0u); i++) {
		const std::string behavior = fields->loadField("graphNode" + Util::StrIndex(i) + ".behavior", std::string(""));
		if (!behavior.empty() && AgentNode::FindBehavior(model, behavior) == nullptr) {
			return nullptr;
		}
	}
	const std::string compiler = fields->loadField("environment.cppCompiler", std::string(""));
	if (!compiler.empty() && model->getDataManager()->getDataDefinition(Util::TypeOf<CppCompiler>(), compiler) == nullptr) {
		return nullptr;
	}
	AgentNetwork* network = new AgentNetwork(model);
	network->_loadInstance(fields);
	return network;
}

ModelDataDefinition* AgentNetwork::NewInstance(Model* model, std::string name) {
	return new AgentNetwork(model, name);
}

bool AgentNetwork::addNode(GraphNode* node) {
	return dynamic_cast<AgentNode*>(node) != nullptr && DirectedGraphNetwork::addNode(node);
}

bool AgentNetwork::addEdge(GraphEdge* edge) {
	return dynamic_cast<AgentChannel*>(edge) != nullptr && DirectedGraphNetwork::addEdge(edge);
}

void AgentNetwork::setEnvironment(AgentEnvironment* environment) {
	if (environment != _environment) {
		delete _environment;
		_environment = environment;
	}
}

AgentEnvironment* AgentNetwork::getEnvironment() const {
	return _environment;
}

unsigned int AgentNetwork::getRound() const {
	return _round;
}

void AgentNetwork::setFailureLimit(unsigned int limit) {
	_failureLimit = limit;
}

unsigned int AgentNetwork::getFailureLimit() const {
	return _failureLimit;
}

void AgentNetwork::setFailureLimitPerReplication(bool perReplication) {
	_failureLimitPerReplication = perReplication;
}

bool AgentNetwork::isFailureLimitPerReplication() const {
	return _failureLimitPerReplication;
}

unsigned int AgentNetwork::getReplicationFailures() const {
	return _replicationFailures;
}

unsigned int AgentNetwork::getTotalFailures() const {
	return _totalFailures;
}

bool AgentNetwork::_loadInstance(PersistenceRecord* fields) {
	bool res = DirectedGraphNetwork::_loadInstance(fields);
	if (res) {
		_failureLimit = fields->loadField("failureLimit", 0u);
		_failureLimitPerReplication = fields->loadField("failureLimitPerReplication", 1u) != 0;
		setEnvironment(dynamic_cast<AgentEnvironment*>(LoadNested(_parentModel, fields, "environment.")));
	}
	return res;
}

void AgentNetwork::_saveInstance(PersistenceRecord* fields, bool saveDefaultValues) {
	DirectedGraphNetwork::_saveInstance(fields, saveDefaultValues);
	fields->saveField("failureLimit", _failureLimit, 0u, saveDefaultValues);
	fields->saveField("failureLimitPerReplication", _failureLimitPerReplication ? 1u : 0u, 1u, saveDefaultValues);
	if (_environment != nullptr) {
		SaveNested(fields, "environment.", _environment);
	}
}

bool AgentNetwork::_check(std::string& errorMessage) {
	// Only after the graph check every channel links two agents of this network, as addNode and addEdge accept only agents and channels.
	if (!DirectedGraphNetwork::_check(errorMessage)) {
		return false;
	}
	bool resultAll = true;
	// The environment belongs to the network and is not in the model, so the network checks it.
	if (_environment != nullptr) {
		resultAll &= ModelDataDefinition::Check(_environment, errorMessage);
	}
	for (GraphEdge* edge : getEdges()) {
		auto* channel = static_cast<AgentChannel*>(edge);
		AgentBehavior* source = static_cast<AgentNode*>(channel->getSource())->getBehavior();
		AgentBehavior* destination = static_cast<AgentNode*>(channel->getDestination())->getBehavior();
		bool common = false;
		if (source != nullptr && destination != nullptr) {
			for (const std::string& type : source->producedMessageTypes()) {
				common |= channel->accepts(type) && contains(destination->acceptedMessageTypes(), type);
			}
		}
		if (!common) {
			errorMessage += "AgentChannel \"" + channel->getName() + "\" links agents with no message type in common. ";
			resultAll = false;
		}
	}
	for (AgentNode* agent : _agentsByKey()) {
		AgentBehavior* behavior = agent->getBehavior();
		if (behavior == nullptr || agent->getWorldModel() == nullptr) {
			errorMessage += "Agent \"" + agent->getName() + "\" has no behavior or no world model. ";
			resultAll = false;
			continue;
		}
		if (agent->getWorldModel()->getClassname() != behavior->worldModelType()) {
			errorMessage += "Agent \"" + agent->getName() + "\" has a world model of type " + agent->getWorldModel()->getClassname()
					+ ", but its behavior requires " + behavior->worldModelType() + ". ";
			resultAll = false;
		}
		for (const std::string& type : behavior->producedMessageTypes()) {
			bool accepted = _environment != nullptr && contains(_environment->acceptedMessageTypes(), type);
			for (GraphEdge* edge : getOutgoingEdges(agent)) {
				accepted |= static_cast<AgentChannel*>(edge)->accepts(type);
			}
			if (!accepted) {
				errorMessage += "Agent \"" + agent->getName() + "\" produces message type " + type
						+ ", which neither the environment nor its channels accept. ";
				resultAll = false;
			}
		}
	}
	return resultAll;
}

void AgentNetwork::_initBetweenReplications() {
	DirectedGraphNetwork::_initBetweenReplications();
	_round = 0;
	_replicationFailures = 0;
	if (_parentModel->getSimulation()->getCurrentReplicationNumber() == 1) {
		_totalFailures = 0;
	}
	_broker.clear();
	std::map<AgentBehavior*, std::vector<AgentNode*>> agentsByBehavior;
	for (AgentNode* agent : _agentsByKey()) {
		agent->getWorldModel()->reset();
		agentsByBehavior[agent->getBehavior()].push_back(agent);
	}
	// A failure here would start the replication from an invalid state, so it stops the simulation.
	std::string step;
	try {
		for (const auto& [behavior, agents] : agentsByBehavior) {
			if (behavior != nullptr) {
				step = "initialization of behavior \"" + behavior->getName() + "\"";
				behavior->initialize(agents);
			}
		}
		if (_environment != nullptr) {
			// Called directly, since ModelDataDefinition::InitBetweenReplications() only writes the error and goes on.
			step = "initialization of the environment";
			_environment->_initBetweenReplications();
		}
	} catch (...) {
		_stop(step);
	}
}

void AgentNetwork::_createEditableDataDefinitions() {
	DirectedGraphNetwork::_createEditableDataDefinitions();
	// What the environment references, such as its CppCompiler, is kept by the network, so the model check does not remove it.
	if (_environment != nullptr) {
		for (const auto& [key, data] : *_environment->getAttachedData()) {
			_attachedDataInsert("Environment." + key, data);
		}
	}
}

void AgentNetwork::_createInternalStatisticReporters() {
	DirectedGraphNetwork::_createInternalStatisticReporters();
	if (_reportStatistics) {
		if (_failuresCounter == nullptr) {
			_decisionsCounter = new Counter(_parentModel, getName() + ".Decisions", this);
			_messagesCounter = new Counter(_parentModel, getName() + ".Messages", this);
			_failuresCounter = new Counter(_parentModel, getName() + ".Failures", this);
			_totalFailuresCounter = new Counter(_parentModel, getName() + ".TotalFailures", this);
		}
		_mandatoryNonEditableDataDefinitionInsert("Decisions", _decisionsCounter);
		_mandatoryNonEditableDataDefinitionInsert("Messages", _messagesCounter);
		_mandatoryNonEditableDataDefinitionInsert("Failures", _failuresCounter);
		_mandatoryNonEditableDataDefinitionInsert("TotalFailures", _totalFailuresCounter);
	} else {
		_mandatoryNonEditableDataDefinitionRemove("Decisions");
		_mandatoryNonEditableDataDefinitionRemove("Messages");
		_mandatoryNonEditableDataDefinitionRemove("Failures");
		_mandatoryNonEditableDataDefinitionRemove("TotalFailures");
		_decisionsCounter = nullptr;
		_messagesCounter = nullptr;
		_failuresCounter = nullptr;
		_totalFailuresCounter = nullptr;
	}
}

NetworkActivationResult AgentNetwork::_activate(const NetworkActivationFrame& /*frame*/) {
	_round++;
	std::vector<AgentNode*> agents = _agentsByKey();
	std::map<AgentNode*, std::vector<AgentChannel*>> channels = _channelsBySource();
	std::map<AgentNode*, std::unique_ptr<AgentDecision>> decisions;
	std::map<AgentNode*, std::string> failures;

	// Perceive and decide: every agent decides on the state left by the previous round.
	for (AgentNode* agent : agents) {
		AgentPerception perception;
		perception.agent = agent;
		perception.round = _round;
		for (AgentChannel* channel : channels[agent]) {
			perception.neighbors.push_back(static_cast<AgentNode*>(channel->getDestination()));
		}
		perception.messages = _broker.inbox(agent);
		if (_environment != nullptr) {
			// The environment is shared by every agent, so a failure here stops the simulation.
			try {
				perception.environment = _environment->perceive(agent);
			} catch (...) {
				_stop("perceive of the environment for agent \"" + agent->getName() + "\"");
				return NetworkActivationResult(getNumOutputPorts());
			}
		}
		try {
			std::unique_ptr<AgentDecision> decision = agent->getBehavior()->decide(perception, agent->getWorldModel());
			if (decision == nullptr) {
				throw std::invalid_argument("decide returned no decision");
			}
			for (const std::shared_ptr<AgentMessage>& message : decision->messages) {
				if (message == nullptr) {
					throw std::invalid_argument("the decision has a null message");
				}
				const std::string refusal = _refusal(agent, channels[agent], message.get());
				if (!refusal.empty()) {
					throw std::invalid_argument(refusal);
				}
			}
			decisions[agent] = std::move(decision);
		} catch (...) {
			failures[agent] = currentError();
		}
	}

	// Register the failures. When they reach the limit, the round is cancelled and the simulation stops.
	_replicationFailures += failures.size();
	_totalFailures += failures.size();
	if (_failuresCounter != nullptr) {
		// GenESyS clears counters at each replication, so the total is written again every round.
		_failuresCounter->incCountValue(failures.size());
		_totalFailuresCounter->clear();
		_totalFailuresCounter->incCountValue(_totalFailures);
	}
	if (_failureLimit > 0 && (_failureLimitPerReplication ? _replicationFailures : _totalFailures) >= _failureLimit) {
		for (const auto& [agent, failure] : failures) {
			_traceRound(agent, nullptr, failure);
		}
		_trace("AgentNetwork \"" + getName() + "\" round=" + std::to_string(_round) + " cancelled: failure limit " + std::to_string(_failureLimit) + " reached");
		_parentModel->getSimulation()->stop();
		return NetworkActivationResult(getNumOutputPorts());
	}

	// Apply the valid decisions. An agent whose decision failed receives its messages again.
	// A failure from here on leaves some agents updated and others not, so it stops the simulation.
	std::vector<std::shared_ptr<AgentMessage>> environmentMessages;
	unsigned int messages = 0;
	std::string step;
	try {
		for (AgentNode* agent : agents) {
			auto decision = decisions.find(agent);
			if (decision == decisions.end()) {
				_broker.redeliver(agent);
				continue;
			}
			step = "apply of agent \"" + agent->getName() + "\"";
			agent->getBehavior()->apply(decision->second.get(), agent->getWorldModel());
			messages += decision->second->messages.size();
			for (const std::shared_ptr<AgentMessage>& message : decision->second->messages) {
				if (message->getReceiver() != nullptr) {
					_broker.send(message);
				} else {
					environmentMessages.push_back(message);
				}
			}
		}
		_broker.endRound();
		if (_environment != nullptr) {
			step = "apply of the environment";
			_environment->apply(environmentMessages);
		}

		// Record the round: the counters, the measures of each behavior over its agents and the trace.
		if (_decisionsCounter != nullptr) {
			_decisionsCounter->incCountValue(decisions.size());
			_messagesCounter->incCountValue(messages);
		}
		std::map<AgentBehavior*, std::vector<AgentNode*>> agentsByBehavior;
		for (AgentNode* agent : agents) {
			agentsByBehavior[agent->getBehavior()].push_back(agent);
		}
		for (const auto& [behavior, behaviorAgents] : agentsByBehavior) {
			step = "endRound of behavior \"" + behavior->getName() + "\"";
			behavior->endRound(behaviorAgents);
		}
	} catch (...) {
		_stop(step);
		return NetworkActivationResult(getNumOutputPorts());
	}
	for (AgentNode* agent : agents) {
		auto decision = decisions.find(agent);
		_traceRound(agent, decision != decisions.end() ? decision->second.get() : nullptr, failures[agent]);
	}
	NetworkActivationResult result(getNumOutputPorts());
	result.setPresent(0, _round);
	return result;
}

std::vector<AgentNode*> AgentNetwork::_agentsByKey() const {
	std::vector<AgentNode*> agents;
	for (GraphNode* node : getNodes()) {
		agents.push_back(static_cast<AgentNode*>(node));
	}
	std::sort(agents.begin(), agents.end(), [](AgentNode* a, AgentNode* b) { return a->getName() < b->getName(); });
	return agents;
}

std::map<AgentNode*, std::vector<AgentChannel*>> AgentNetwork::_channelsBySource() const {
	std::map<AgentNode*, std::vector<AgentChannel*>> channels;
	for (GraphEdge* edge : getEdges()) {
		channels[static_cast<AgentNode*>(edge->getSource())].push_back(static_cast<AgentChannel*>(edge));
	}
	return channels;
}

std::string AgentNetwork::_refusal(AgentNode* sender, const std::vector<AgentChannel*>& channels, const AgentMessage* message) const {
	const std::string& type = message->getType();
	if (message->getSender() != sender) {
		return "the decision has a message of another sender";
	}
	if (!contains(sender->getBehavior()->producedMessageTypes(), type)) {
		return "the behavior of the sender does not produce message type \"" + type + "\"";
	}
	AgentNode* receiver = message->getReceiver();
	if (receiver == nullptr) {
		return _environment != nullptr && contains(_environment->acceptedMessageTypes(), type) ? "" : "no environment accepts message type \"" + type + "\"";
	}
	if (!contains(receiver->getBehavior()->acceptedMessageTypes(), type)) {
		return "the behavior of \"" + receiver->getName() + "\" does not accept message type \"" + type + "\"";
	}
	for (AgentChannel* channel : channels) {
		if (channel->getDestination() == receiver && channel->accepts(type)) {
			return "";
		}
	}
	return "no channel to \"" + receiver->getName() + "\" accepts message type \"" + type + "\"";
}

void AgentNetwork::_traceRound(AgentNode* agent, const AgentDecision* decision, const std::string& failure) {
	std::string line = "AgentNetwork \"" + getName() + "\""
			+ " replication=" + std::to_string(_parentModel->getSimulation()->getCurrentReplicationNumber())
			+ " time=" + Util::StrTruncIfInt(_parentModel->getSimulation()->getSimulatedTime())
			+ " round=" + std::to_string(_round)
			+ " agent=" + agent->getName();
	if (decision == nullptr) {
		line += " failure=\"" + failure + "\"";
	} else {
		line += " decision=\"" + decision->show() + "\" messages=[";
		for (const std::shared_ptr<AgentMessage>& message : decision->messages) {
			line += (message->getReceiver() != nullptr ? message->getReceiver()->getName() : "environment") + ": " + message->show() + "; ";
		}
		line += "]";
	}
	line += " world=\"" + agent->getWorldModel()->show() + "\"";
	_trace(line);
}

void AgentNetwork::_stop(const std::string& step) {
	// The tracer is called directly because traceError() of an element is hidden by a trace level specific to it.
	_parentModel->getTracer()->traceError("AgentNetwork \"" + getName() + "\" stopped the simulation in replication "
			+ std::to_string(_parentModel->getSimulation()->getCurrentReplicationNumber()) + ", round " + std::to_string(_round)
			+ ": " + step + " failed: " + currentError() + ". The results from this point on are not valid.");
	_parentModel->getSimulation()->stop();
}

void AgentNetwork::_trace(const std::string& text) {
	// Unlike traceSimulation(), which always shows the text, the round trace follows the trace level of the simulator, so it can be turned off.
	const TraceManager::Level level = TraceManager::Level::L5_event;
	if (!isTraceLevelSpecificEnabled() || level <= getTraceLevelSpecific()) {
		_parentModel->getTracer()->traceSimulation(this, text, level, false);
	}
}
