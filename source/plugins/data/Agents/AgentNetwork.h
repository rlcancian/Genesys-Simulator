#ifndef AGENTNETWORK_H
#define AGENTNETWORK_H

#include "AgentChannel.h"
#include "AgentEnvironment.h"
#include "AgentNode.h"
#include "MessageBroker.h"
#include "plugins/data/ModalModel/DirectedGraphNetwork.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace Plugins {
class Counter;
}

/*!
 * \brief Network of agents activated by a ModalModel: each activation runs one synchronous round.
 *
 * In a round every agent perceives and decides on the state left by the previous round, in the
 * order of the agent keys, and only then the valid decisions are applied and their messages are
 * delivered to the MessageBroker and to the environment, which is optional and owned by the network.
 */
class AgentNetwork : public DirectedGraphNetwork {
public:
	AgentNetwork(Model* model, std::string name = "");
	virtual ~AgentNetwork() override;

public:
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelDataDefinition* LoadInstance(Model* model, GenesysKernel::PersistenceRecord* fields);
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");

public:
	virtual bool addNode(GraphNode* node) override;
	virtual bool addEdge(GraphEdge* edge) override;
	/*! \brief The network takes ownership of \p environment. */
	void setEnvironment(AgentEnvironment* environment);
	AgentEnvironment* getEnvironment() const;
	unsigned int getRound() const;
	/*! \brief Number of failed decisions that stops the simulation. Zero, the default, never stops it. */
	void setFailureLimit(unsigned int limit);
	unsigned int getFailureLimit() const;
	/*! \brief Counts failures towards the limit per replication, the default, or over all replications. */
	void setFailureLimitPerReplication(bool perReplication);
	bool isFailureLimitPerReplication() const;
	unsigned int getReplicationFailures() const;
	unsigned int getTotalFailures() const;

protected:
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord* fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues) override;
	virtual bool _check(std::string& errorMessage) override;
	virtual void _initBetweenReplications() override;
	virtual void _createInternalStatisticReporters() override;
	virtual void _createEditableDataDefinitions() override;
	virtual NetworkActivationResult _activate(const NetworkActivationFrame& frame) override;

private:
	std::vector<AgentNode*> _agentsByKey() const;
	std::map<AgentNode*, std::vector<AgentChannel*>> _channelsBySource() const;
	/*!
	 * \brief Why \p message of \p sender is refused, or an empty text when it is accepted: its type must be produced by the
	 * behavior of the sender and accepted by the environment or by a channel to the receiver and by the behavior of the receiver.
	 */
	std::string _refusal(AgentNode* sender, const std::vector<AgentChannel*>& channels, const AgentMessage* message) const;
	void _traceRound(AgentNode* agent, const AgentDecision* decision, const std::string& failure);
	/*! \brief Writes the error of \p step, which left the state inconsistent, and stops the simulation. Called inside a catch block. */
	void _stop(const std::string& step);
	void _trace(const std::string& text);

private:
	AgentEnvironment* _environment = nullptr;
	MessageBroker _broker;
	unsigned int _round = 0;
	unsigned int _failureLimit = 0;
	bool _failureLimitPerReplication = true;
	unsigned int _replicationFailures = 0;
	unsigned int _totalFailures = 0;
	Plugins::Counter* _decisionsCounter = nullptr;
	Plugins::Counter* _messagesCounter = nullptr;
	Plugins::Counter* _failuresCounter = nullptr;
	Plugins::Counter* _totalFailuresCounter = nullptr;
};

#endif /* AGENTNETWORK_H */
