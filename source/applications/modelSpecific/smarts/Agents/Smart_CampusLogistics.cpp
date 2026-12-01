/*
 * CampusLogistics, the integrated laboratory of Section 3.8 of the multiagent systems book, with
 * rule-based agents: a requester, a dispatcher that allocates deliveries by Contract Net, two
 * couriers and a charging station with reservations. The model is built in CampusLogistics.h.
 *
 * Arguments, all optional:
 *   --rounds=N        (60)
 *   --interval=N      rounds between requests (5)
 *   --replications=N  (1)
 *   --trace=0|1       (1)
 * With the trace on, each round writes one line per agent with its decision, its messages and its
 * fields. At the end it prints what each agent did.
 */

#include "Smart_CampusLogistics.h"
#include "CampusLogistics.h"

#include "kernel/simulator/Simulator.h"
#include "plugins/components/DiscreteProcessing/SourceSink/Create.h"
#include "plugins/components/DiscreteProcessing/SourceSink/Dispose.h"
#include "plugins/components/ModalModel/ModalModel.h"

#include <iostream>
#include <map>
#include <string>

int Smart_CampusLogistics::main(int argc, char** argv) {
	std::map<std::string, std::string> args{{"rounds", "60"}, {"interval", "5"}, {"replications", "1"}, {"trace", "1"}};
	for (int i = 1; i < argc; i++) {
		std::string arg = argv[i];
		arg.erase(0, arg.find_first_not_of('-'));
		const std::size_t equals = arg.find('=');
		args[arg.substr(0, equals)] = equals != std::string::npos ? arg.substr(equals + 1) : "1";
	}
	const int rounds = std::stoi(args["rounds"]);
	const int replications = std::stoi(args["replications"]);
	const bool trace = args["trace"] != "0";

	Simulator* genesys = new Simulator();
	genesys->getTraceManager()->setTraceLevel(trace ? TraceManager::Level::L5_event : TraceManager::Level::L1_errorFatal);
	setDefaultTraceHandlers(genesys->getTraceManager());
	genesys->getPluginManager()->autoInsertPlugins();
	Model* model = genesys->getModelManager()->newModel();

	auto* network = new AgentNetwork(model, "Campus");
	campus::Build(model, network, {{"Requisitante", "intervalo=" + args["interval"]}});

	// One round per entity, at the instants 0, 1, 2, ..., each round one unit of the logical time of the book.
	auto* create = new Create(model, "Rounds");
	create->setEntityTypeName("Round");
	create->setFirstCreation(0.0);
	create->setTimeBetweenCreationsExpression("1", Util::TimeUnit::second);
	create->setMaxCreations(rounds);
	auto* modal = new ModalModel(model, "Agents");
	modal->setNetwork(network);
	create->connectTo(modal);
	modal->connectTo(new Dispose(model, "Done"));
	model->getSimulation()->setReplicationLength(rounds, Util::TimeUnit::second);
	model->getSimulation()->setNumberOfReplications(replications);
	model->getSimulation()->setShowReportsAfterReplication(false);
	model->getSimulation()->setShowReportsAfterSimulation(trace);

	if (!model->check()) {
		std::cout << "The model check failed." << std::endl;
		delete genesys;
		return 1;
	}
	model->getSimulation()->start();

	// What each agent did in the last replication.
	auto fields = [&](const std::string& name) -> const rule::Fields& {
		return static_cast<RuleWorldModel*>(static_cast<AgentNode*>(network->findNodeByName(name))->getWorldModel())->getFields();
	};
	std::cout << "requests=" << fields("Requisitante").get<int>("enviadas")
			  << " allocated=" << fields("Dispatcher").get<int>("atribuidas")
			  << " withoutProposal=" << fields("Dispatcher").get<int>("semProposta")
			  << " completed=" << fields("Dispatcher").get<int>("concluidas")
			  << " meanCost=" << fields("Dispatcher").get<double>("custoMedio") << std::endl;
	for (const std::string courier : {"Courier1", "Courier2"}) {
		std::cout << courier << " deliveries=" << fields(courier).get<int>("entregas") << " battery=" << fields(courier).get<int>("bateria")
				  << " state=" << fields(courier).get<std::string>("estado") << std::endl;
	}
	std::cout << "Estacao reservations=" << fields("Estacao").get<int>("confirmadas") << " conflicts=" << fields("Estacao").get<int>("conflitos") << std::endl;
	delete genesys;
	return 0;
}
