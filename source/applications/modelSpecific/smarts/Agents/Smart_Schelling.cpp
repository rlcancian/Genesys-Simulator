/*
 * Schelling segregation model of Section C.10 of the chapter on agent-based modeling and simulation
 * of the book of R. L. Cancian, with synchronous activation. The model is built in Schelling.h.
 *
 * Arguments, all optional:
 *   --size=N          cells on each side of the toroidal grid (51, as in the NetLogo implementation of the book)
 *   --density=RHO     fraction of occupied cells (0.7)
 *   --tolerance=TAU   minimum fraction of neighbors of the same group (0.5)
 *   --rounds=N        (40)
 *   --replications=N  (1)
 *   --trace=0|1       (0)
 *   --series=0|1      prints y(t) and the unsatisfied agents of every replication (0)
 * At the end of each replication it prints y(0), the first step without unsatisfied agents, the final
 * segregation index y and the moves. At the end it prints, for the last replication, y(t) and the number
 * of unsatisfied agents after each step, where step 0 is the initial configuration, the time per round
 * and, on Linux, the peak resident memory of the process.
 */

#include "Smart_Schelling.h"
#include "Schelling.h"

#include "kernel/simulator/Simulator.h"
#include "kernel/simulator/TraceManager.h"
#include "kernel/simulator/OnEventManager.h"
#include "kernel/util/Util.h"
#include "plugins/components/DiscreteProcessing/SourceSink/Create.h"
#include "plugins/components/DiscreteProcessing/SourceSink/Dispose.h"
#include "plugins/components/ModalModel/ModalModel.h"

#include "kernel/simulator/OnEventManager.h"

#include <chrono>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {
// First step without unsatisfied agents after the initial configuration, or -1.
int convergence(const std::vector<int>& unsatisfied) {
	for (std::size_t step = 1; step < unsatisfied.size(); step++) {
		if (unsatisfied[step] == 0) {
			return static_cast<int>(step);
		}
	}
	return -1;
}

// Prints the result of each replication, read from the fields of the environment before the next replication resets them.
struct ReplicationSummary {
	RuleEnvironment* environment = nullptr;
	bool series = false;
	int replication = 0;
	void onReplicationEnd(GenesysKernel::SimulationEvent*) {
		const rule::Fields& grid = environment->getFields();
		const auto y = grid.get<std::vector<double>>("y");
		const auto unsatisfied = grid.get<std::vector<int>>("insatisfeitos");
		std::cout << "replication=" << ++replication << " y0=" << y.front() << " converged=" << convergence(unsatisfied)
				  << " yFinal=" << y.back() << " moves=" << grid.get<int>("movimentos") << " conflicts=" << grid.get<int>("conflitos") << std::endl;
		if (series) {
			std::cout << "series replication=" << replication << " y=";
			for (std::size_t step = 0; step < y.size(); step++) {
				std::cout << (step > 0 ? "," : "") << y[step];
			}
			std::cout << " unsatisfied=";
			for (std::size_t step = 0; step < unsatisfied.size(); step++) {
				std::cout << (step > 0 ? "," : "") << unsatisfied[step];
			}
			std::cout << std::endl;
		}
	}
};
}

int Smart_Schelling::main(int argc, char** argv) {
	std::map<std::string, std::string> args{{"size", "51"}, {"density", "0.7"}, {"tolerance", "0.5"}, {"rounds", "40"}, {"replications", "1"}, {"trace", "0"}, {"series", "0"}};
	for (int i = 1; i < argc; i++) {
		std::string arg = argv[i];
		arg.erase(0, arg.find_first_not_of('-'));
		const std::size_t equals = arg.find('=');
		args[arg.substr(0, equals)] = equals != std::string::npos ? arg.substr(equals + 1) : "1";
	}
	const int size = std::stoi(args["size"]);
	const double density = std::stod(args["density"]);
	const double tolerance = std::stod(args["tolerance"]);
	const int rounds = std::stoi(args["rounds"]);
	const int replications = std::stoi(args["replications"]);
	const bool trace = args["trace"] != "0";

	Simulator* genesys = new Simulator();
	genesys->getTraceManager()->setTraceLevel(trace ? GenesysKernel::TraceManager::Level::L5_event : GenesysKernel::TraceManager::Level::L1_errorFatal);
	setDefaultTraceHandlers(genesys->getTraceManager());
	genesys->getPluginManager()->autoInsertPlugins();
	Model* model = genesys->getModelManager()->newModel();

	auto* network = new AgentNetwork(model, "Neighborhood");
	schelling::Build(model, network, size, density, tolerance);

	// One round per entity, each round one step of the model.
	auto* create = new Create(model, "Steps");
	create->setEntityTypeName("Step");
	create->setFirstCreation(0.0);
	create->setTimeBetweenCreationsExpression("1", GenesysKernel::Util::TimeUnit::second);
	create->setMaxCreations(rounds);
	auto* modal = new ModalModel(model, "Agents");
	modal->setNetwork(network);
	create->connectTo(modal);
	modal->connectTo(new Dispose(model, "Done"));
	model->getSimulation()->setReplicationLength(rounds, GenesysKernel::Util::TimeUnit::second);
	model->getSimulation()->setNumberOfReplications(replications);
	model->getSimulation()->setShowReportsAfterReplication(false);
	model->getSimulation()->setShowReportsAfterSimulation(trace);

	ReplicationSummary summary;
	summary.environment = static_cast<RuleEnvironment*>(network->getEnvironment());
	summary.series = args["series"] != "0";
	model->getOnEventManager()->addOnReplicationEndHandler(&summary, &ReplicationSummary::onReplicationEnd);

	if (!model->check()) {
		std::cout << "The model check failed." << std::endl;
		delete genesys;
		return 1;
	}
	const auto start = std::chrono::steady_clock::now();
	model->getSimulation()->start();
	const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	unsigned long peakMemoryKB = 0;
	std::ifstream status("/proc/self/status");
	for (std::string line; std::getline(status, line);) {
		if (line.rfind("VmHWM:", 0) == 0) {
			std::istringstream(line.substr(6)) >> peakMemoryKB;
		}
	}

	const rule::Fields& grid = static_cast<RuleEnvironment*>(network->getEnvironment())->getFields();
	const auto y = grid.get<std::vector<double>>("y");
	const auto unsatisfied = grid.get<std::vector<int>>("insatisfeitos");
	std::cout << "step y unsatisfied" << std::endl;
	for (std::size_t step = 0; step < y.size(); step++) {
		std::cout << step << " " << y[step] << " " << unsatisfied[step] << std::endl;
	}
	std::cout << "size=" << size << " agents=" << schelling::Agents(size, density) << " density=" << density << " tolerance=" << tolerance
			  << " y0=" << y.front() << " converged=" << convergence(unsatisfied) << " yFinal=" << y.back()
			  << " moves=" << grid.get<int>("movimentos") << " conflicts=" << grid.get<int>("conflitos")
			  << " elements=" << model->getDataManager()->getNumberOfDataDefinitions()
			  << " seconds=" << seconds << " secondsPerRound=" << seconds / (rounds * replications) << " peakMemoryKB=" << peakMemoryKB << std::endl;
	delete genesys;
	return 0;
}
