#pragma once

/*
 * Schelling segregation model, the main study of the chapter on agent-based modeling and
 * simulation of the book of R. L. Cancian (Section C.10), with rule-based agents whose decisions are
 * C++ code compiled at the model check.
 *
 * Agents of two groups occupy a fraction of the cells of a toroidal square grid, as in the NetLogo
 * implementation of the book. An agent is satisfied when the fraction of its occupied Moore
 * neighbors that belong to its group reaches the tolerance, or when it has no occupied neighbor. An
 * unsatisfied agent asks the environment to move it to an empty cell drawn among the cells empty at
 * the start of the round. The rounds of the mechanism are synchronous, so this is the synchronous
 * activation of the book. When two agents draw the same cell, the environment moves the first one,
 * in the order of the senders, and draws another empty cell of the start of the round for the other.
 *
 * The environment keeps the grid and, after each round, the segregation index y(t), the mean over
 * the agents of the fraction of neighbors of the same group, and the number of unsatisfied agents.
 * Shared by the Smart_Schelling example and by the tests of the mechanism.
 */

#include "plugins/data/Agents/AgentNetwork.h"
#include "plugins/data/Agents/GenericMessage.h"
#include "plugins/data/Agents/RuleBehavior.h"
#include "plugins/data/Agents/RuleEnvironment.h"
#include "plugins/data/Agents/RuleWorldModel.h"
#include "plugins/data/ExternalIntegration/CppCompiler.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace schelling {

// Functions used by the code of the agents and of the environment. A cell holds -1 when empty or the group of its agent.
inline const std::string INCLUDES = R"(#include <numeric>
#include <utility>
#include <vector>

// Fraction of the occupied Moore neighbors of a cell that belong to the group of its agent, and
// whether the cell has any occupied neighbor. The grid is a torus, as in the NetLogo implementation of the book.
inline std::pair<double, bool> sameGroupFraction(const std::vector<int>& grid, int width, int cell) {
	const int x = cell % width, y = cell / width;
	int same = 0, occupied = 0;
	for (int dy = -1; dy <= 1; dy++) {
		for (int dx = -1; dx <= 1; dx++) {
			if (dx == 0 && dy == 0) continue;
			const int neighbor = (y + dy + width) % width * width + (x + dx + width) % width;
			if (grid[neighbor] >= 0) {
				occupied++;
				if (grid[neighbor] == grid[cell]) same++;
			}
		}
	}
	return {occupied > 0 ? static_cast<double>(same) / occupied : 1.0, occupied > 0};
}

// Segregation index y, the mean of the fractions over the agents with occupied neighbors, and the number of unsatisfied agents.
inline std::pair<double, int> observe(const std::vector<int>& grid, int width, double tolerance) {
	double sum = 0.0;
	int counted = 0, unsatisfied = 0;
	for (int cell = 0; cell < static_cast<int>(grid.size()); cell++) {
		if (grid[cell] < 0) continue;
		const auto [fraction, hasNeighbors] = sameGroupFraction(grid, width, cell);
		if (hasNeighbors) {
			sum += fraction;
			counted++;
		}
		if (fraction < tolerance) unsatisfied++;
	}
	return {counted > 0 ? sum / counted : 1.0, unsatisfied};
}
)";

// Places the agents at random cells, alternating the groups, and records y(0).
inline std::string environmentInitialization(int width, int agents, double tolerance) {
	char header[160];
	std::snprintf(header, sizeof(header), "const int largura = %d;\nconst int agentes = %d;\nconst double tolerancia = %.17g;\n", width, agents, tolerance);
	return std::string(header) + R"(std::vector<int> celulas(largura * largura);
std::iota(celulas.begin(), celulas.end(), 0);
for (int i = static_cast<int>(celulas.size()) - 1; i > 0; i--)
	std::swap(celulas[i], celulas[static_cast<int>(random() * (i + 1))]);
std::vector<int> grade(largura * largura, -1);
std::vector<int> posicao(agentes);
for (int id = 0; id < agentes; id++) {
	posicao[id] = celulas[id];
	grade[celulas[id]] = id % 2;
}
const auto [y, insatisfeitos] = observe(grade, largura, tolerancia);
set("largura", largura);
set("tolerancia", tolerancia);
set("grade", grade);
set("posicao", posicao);
set("y", std::vector<double>{y});
set("insatisfeitos", std::vector<int>{insatisfeitos});
set("movimentos", 0);
set("conflitos", 0);
)";
}

// Moves the agents to the cells they drew, among the cells empty at the start of the round, and records y(t).
inline const std::string ENVIRONMENT_UPDATE = R"(const int largura = get<int>("largura");
const std::vector<int> inicio = get<std::vector<int>>("grade");
std::vector<int> grade = inicio;
std::vector<int> posicao = get<std::vector<int>>("posicao");
std::vector<char> livre(inicio.size(), 0);
for (int celula = 0; celula < static_cast<int>(inicio.size()); celula++)
	livre[celula] = inicio[celula] < 0;
int movimentos = get<int>("movimentos");
int conflitos = get<int>("conflitos");
for (const Message& pedido : received()) {
	const int id = pedido.get<int>("id");
	int destino = pedido.get<int>("destino");
	if (!livre[destino]) {
		// Another agent took the cell in this round: the environment draws another cell empty at the start of the round.
		conflitos++;
		std::vector<int> restantes;
		for (int celula = 0; celula < static_cast<int>(livre.size()); celula++)
			if (livre[celula]) restantes.push_back(celula);
		if (restantes.empty()) continue;
		destino = restantes[static_cast<int>(random() * restantes.size())];
	}
	livre[destino] = 0;
	grade[destino] = inicio[posicao[id]];
	grade[posicao[id]] = -1;
	posicao[id] = destino;
	movimentos++;
}
const auto [y, insatisfeitos] = observe(grade, largura, get<double>("tolerancia"));
auto historicoY = get<std::vector<double>>("y");
auto historicoInsatisfeitos = get<std::vector<int>>("insatisfeitos");
historicoY.push_back(y);
historicoInsatisfeitos.push_back(insatisfeitos);
set("grade", grade);
set("posicao", posicao);
set("y", historicoY);
set("insatisfeitos", historicoInsatisfeitos);
set("movimentos", movimentos);
set("conflitos", conflitos);
)";

// The rule of the book: satisfied when the fraction of neighbors of the same group reaches the tolerance, otherwise move to an empty cell drawn at random.
inline const std::string AGENT_DECISION = R"(const int largura = environment<int>("largura");
const std::vector<int> grade = environment<std::vector<int>>("grade");
const int celula = environment<std::vector<int>>("posicao")[get<int>("id")];
const double fracao = sameGroupFraction(grade, largura, celula).first;
const bool satisfeito = fracao >= environment<double>("tolerancia");
set("fracao", fracao);
set("satisfeito", satisfeito ? 1 : 0);
if (!satisfeito) {
	std::vector<int> vazias;
	for (int outra = 0; outra < static_cast<int>(grade.size()); outra++)
		if (grade[outra] < 0) vazias.push_back(outra);
	if (!vazias.empty()) {
		Message& pedido = sendToEnvironment();
		pedido.set("id", get<int>("id"));
		pedido.set("destino", vazias[static_cast<int>(random() * vazias.size())]);
	}
}
)";

/*! \brief Number of agents of a grid of \p width by \p width cells with the given density. */
inline int Agents(int width, double density) {
	return static_cast<int>(std::lround(density * width * width));
}

/*! \brief Builds the agents and the environment of the Schelling model in \p network. */
inline void Build(Model* model, AgentNetwork* network, int width, double density, double tolerance) {
	auto* compiler = new CppCompiler(model, "Compiler");
	auto* behavior = new RuleBehavior(model, "Resident");
	behavior->setCppCompiler(compiler);
	behavior->setIncludes(INCLUDES);
	behavior->setDecisionCode(AGENT_DECISION);
	behavior->setMeasuredFields("fracao satisfeito");
	const int agents = Agents(width, density);
	for (int id = 0; id < agents; id++) {
		char name[16];
		std::snprintf(name, sizeof(name), "Agent%04d", id);
		auto* agent = new AgentNode(model, name);
		agent->setBehavior(behavior);
		auto* world = new RuleWorldModel(model);
		world->setInitialValue("id", id);
		agent->setWorldModel(world);
		network->addNode(agent);
	}
	auto* environment = new RuleEnvironment(model, "Grid");
	environment->setCppCompiler(compiler);
	environment->setIncludes(INCLUDES);
	environment->setInitializationCode(environmentInitialization(width, agents, tolerance));
	environment->setUpdateCode(ENVIRONMENT_UPDATE);
	network->setEnvironment(environment);
}

} // namespace schelling
