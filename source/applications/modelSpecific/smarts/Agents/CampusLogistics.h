#pragma once

/*
 * CampusLogistics, the integrated laboratory of Section 3.8 of the multiagent systems book of
 * R. L. Cancian, with rule-based agents whose decisions are C++ code compiled at the model check.
 *
 * A requester sends delivery requests to a dispatcher, which allocates each one to one of two
 * couriers by Contract Net. A courier refuses when it is busy or without battery for the route and
 * otherwise proposes the cost of the book, the steps of the route plus a cost for low battery. The
 * cheapest proposal sent until the deadline wins, the winner makes the delivery and informs the
 * dispatcher, and a courier with 30 or less of battery reserves an interval at the charging station,
 * which refuses an interval that overlaps another reservation. The environment keeps the map of the
 * campus, a 5 by 5 grid with blocked cells, from which the couriers compute their routes. Time is
 * logical, one unit per round, and every message has its type in the field "tipo".
 *
 * Shared by the Smart_CampusLogistics example and by the tests of the mechanism.
 */

#include "plugins/data/Agents/AgentNetwork.h"
#include "plugins/data/Agents/GenericMessage.h"
#include "plugins/data/Agents/RuleBehavior.h"
#include "plugins/data/Agents/RuleEnvironment.h"
#include "plugins/data/Agents/RuleWorldModel.h"
#include "plugins/data/ExternalIntegration/CppCompiler.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace campus {

// Types and the route function used by the code of every agent and of the environment.
inline const std::string INCLUDES = R"(#include <algorithm>
#include <map>
#include <queue>
#include <set>
#include <string>
#include <utility>
#include <vector>

// Delivery task: where to pick up, where to deliver and the minimum battery to accept it.
struct Task {
	int id = 0;
	int pickupX = 0, pickupY = 0;
	int destinationX = 0, destinationY = 0;
	int minBattery = 15;
};

// Map of the campus: a grid with blocked cells.
struct Grid {
	int width = 5, height = 5;
	std::set<std::pair<int, int>> blocked;
};

// Steps of the shortest route between two cells, by breadth-first search, or -1 when there is none.
inline int routeLength(const Grid& grid, int fromX, int fromY, int toX, int toY) {
	std::map<std::pair<int, int>, int> steps{{{fromX, fromY}, 0}};
	std::queue<std::pair<int, int>> frontier;
	frontier.push({fromX, fromY});
	while (!frontier.empty()) {
		const auto cell = frontier.front();
		frontier.pop();
		if (cell == std::pair{toX, toY}) return steps[cell];
		for (const auto& [dx, dy] : {std::pair{1, 0}, std::pair{-1, 0}, std::pair{0, 1}, std::pair{0, -1}}) {
			const std::pair next{cell.first + dx, cell.second + dy};
			if (next.first < 0 || next.second < 0 || next.first >= grid.width || next.second >= grid.height) continue;
			if (grid.blocked.count(next) > 0 || steps.count(next) > 0) continue;
			steps[next] = steps[cell] + 1;
			frontier.push(next);
		}
	}
	return -1;
}

// Proposal of a courier, kept by the dispatcher until the deadline of the call.
struct Proposal {
	std::string courier;
	double cost = 0.0;
	int steps = 0;
};

// Call for proposals open at the dispatcher.
struct Call {
	Task task;
	int deadline = 0;
	std::vector<Proposal> proposals;
};

// Reservation of the charging station in the half-open interval [start, end).
struct Reservation {
	std::string courier;
	int start = 0;
	int end = 0;
};
)";

inline const std::string ENVIRONMENT_INITIALIZATION = R"(Grid mapa;
mapa.blocked = {{2, 1}, {2, 2}, {2, 3}};
set("mapa", mapa);
)";

// One request every "intervalo" rounds, up to "maximo", from the depot to laboratory A or B.
inline const std::string REQUESTER_INITIALIZATION = R"(set("intervalo", 5);
set("maximo", 1000);
set("enviadas", 0);
)";
inline const std::string REQUESTER_DECISION = R"(const int enviadas = get<int>("enviadas");
if (enviadas < get<int>("maximo") && (round() - 1) % get<int>("intervalo") == 0) {
	Task tarefa;
	tarefa.id = enviadas + 1;
	tarefa.destinationX = 4;
	tarefa.destinationY = tarefa.id % 2 == 1 ? 0 : 4;
	Message& pedido = send("Dispatcher");
	pedido.set("tipo", "request");
	pedido.set("tarefa", tarefa);
	set("enviadas", enviadas + 1);
}
)";

inline const std::string DISPATCHER_INITIALIZATION = R"(set("prazo", 2);
set("chamadas", std::map<int, Call>{});
set("atribuidas", 0);
set("semProposta", 0);
set("concluidas", 0);
set("custoTotal", 0);
set("custoMedio", 0);
)";
inline const std::string DISPATCHER_DECISION = R"(const int agora = round();
auto chamadas = get<std::map<int, Call>>("chamadas");
int atribuidas = get<int>("atribuidas");
int semProposta = get<int>("semProposta");
int concluidas = get<int>("concluidas");
double custoTotal = get<double>("custoTotal");
for (const Message& mensagem : received()) {
	const std::string tipo = mensagem.get<std::string>("tipo");
	if (tipo == "request") {
		// Contract Net: a call for proposals to every courier, with the deadline of the answers.
		Call chamada;
		chamada.task = mensagem.get<Task>("tarefa");
		chamada.deadline = agora + get<int>("prazo");
		chamadas[chamada.task.id] = chamada;
		for (const std::string& courier : neighbors()) {
			Message& cfp = send(courier);
			cfp.set("tipo", "cfp");
			cfp.set("tarefa", chamada.task);
			cfp.set("prazo", chamada.deadline);
		}
	} else if (tipo == "propose") {
		// Only a proposal sent until the deadline counts.
		auto chamada = chamadas.find(mensagem.get<int>("tarefa"));
		if (chamada != chamadas.end() && mensagem.get<int>("enviadaEm") <= chamada->second.deadline)
			chamada->second.proposals.push_back({mensagem.sender, mensagem.get<double>("custo"), mensagem.get<int>("passos")});
	} else if (tipo == "inform") {
		concluidas++;
	}
}
// After the deadline, the cheapest proposal wins, with ties broken by the name of the courier.
for (auto chamada = chamadas.begin(); chamada != chamadas.end();) {
	if (agora <= chamada->second.deadline) {
		++chamada;
		continue;
	}
	const std::vector<Proposal>& propostas = chamada->second.proposals;
	if (propostas.empty()) {
		semProposta++;
	} else {
		const Proposal* vencedora = &propostas.front();
		for (const Proposal& proposta : propostas)
			if (proposta.cost < vencedora->cost || (proposta.cost == vencedora->cost && proposta.courier < vencedora->courier))
				vencedora = &proposta;
		for (const Proposal& proposta : propostas) {
			Message& resposta = send(proposta.courier);
			resposta.set("tipo", &proposta == vencedora ? "accept-proposal" : "reject-proposal");
			resposta.set("tarefa", chamada->second.task);
			resposta.set("passos", proposta.steps);
		}
		atribuidas++;
		custoTotal += vencedora->cost;
	}
	chamada = chamadas.erase(chamada);
}
set("chamadas", chamadas);
set("atribuidas", atribuidas);
set("semProposta", semProposta);
set("concluidas", concluidas);
set("custoTotal", custoTotal);
set("custoMedio", atribuidas > 0 ? custoTotal / atribuidas : 0.0);
)";

// State "livre", "entregando", "recarregando" or "fora", the last for a courier out of service.
inline const std::string COURIER_INITIALIZATION = R"(set("estado", "livre");
set("x", 0);
set("y", 0);
set("bateria", 100);
set("atraso", 0);
set("duracaoRecarga", 4);
set("tarefa", Task{});
set("ocupadoAte", 0);
set("entregas", 0);
set("reservaInicio", -1);
set("reservaFim", -1);
set("livreEm", 0);
set("pedindoReserva", 0);
set("respostas", std::vector<std::pair<int, Message>>{});
)";
inline const std::string COURIER_DECISION = R"(const int agora = round();
const Grid mapa = environment<Grid>("mapa");
std::string estado = get<std::string>("estado");
int x = get<int>("x");
int y = get<int>("y");
int bateria = get<int>("bateria");
int entregas = get<int>("entregas");
int ocupadoAte = get<int>("ocupadoAte");
Task tarefa = get<Task>("tarefa");
int reservaInicio = get<int>("reservaInicio");
int reservaFim = get<int>("reservaFim");
int livreEm = get<int>("livreEm");
bool pedindo = get<int>("pedindoReserva") != 0;
auto respostas = get<std::vector<std::pair<int, Message>>>("respostas");

// A delivery ends at the destination with an inform to the dispatcher, and a charge with a full battery.
if (estado == "entregando" && agora >= ocupadoAte) {
	x = tarefa.destinationX;
	y = tarefa.destinationY;
	entregas++;
	Message& aviso = send("Dispatcher");
	aviso.set("tipo", "inform");
	aviso.set("tarefa", tarefa.id);
	estado = "livre";
} else if (estado == "recarregando" && agora >= ocupadoAte) {
	bateria = 100;
	estado = "livre";
}
// A confirmed charge starts when its interval begins and the courier is free.
if (estado == "livre" && reservaInicio >= 0 && agora >= reservaInicio) {
	estado = "recarregando";
	ocupadoAte = reservaFim;
	reservaInicio = -1;
}
for (const Message& mensagem : received()) {
	const std::string tipo = mensagem.get<std::string>("tipo");
	if (tipo == "cfp") {
		// The proposal of the book: refuse when busy or without battery, otherwise the steps plus a cost for low battery.
		const Task oferta = mensagem.get<Task>("tarefa");
		int passos = -1;
		if (estado == "livre" && bateria >= oferta.minBattery) {
			const int ateColeta = routeLength(mapa, x, y, oferta.pickupX, oferta.pickupY);
			const int ateDestino = routeLength(mapa, oferta.pickupX, oferta.pickupY, oferta.destinationX, oferta.destinationY);
			if (ateColeta >= 0 && ateDestino >= 0) passos = ateColeta + ateDestino;
		}
		Message resposta;
		resposta.receiver = mensagem.sender;
		resposta.set("tarefa", oferta.id);
		if (passos >= 0 && passos <= bateria) {
			resposta.set("tipo", "propose");
			resposta.set("custo", passos + std::max(0, 30 - bateria) * 0.1);
			resposta.set("passos", passos);
		} else {
			resposta.set("tipo", "refuse");
		}
		respostas.push_back({agora + get<int>("atraso"), resposta});
	} else if (tipo == "accept-proposal") {
		tarefa = mensagem.get<Task>("tarefa");
		const int passos = mensagem.get<int>("passos");
		estado = "entregando";
		ocupadoAte = agora + passos;
		bateria -= passos;
	} else if (tipo == "inform") {
		reservaInicio = mensagem.get<int>("inicio");
		reservaFim = mensagem.get<int>("fim");
		pedindo = false;
	} else if (tipo == "failure") {
		livreEm = mensagem.get<int>("livreEm");
		pedindo = false;
	}
}
// The answers leave when their delay has passed, with the round they were sent.
std::vector<std::pair<int, Message>> adiadas;
for (const auto& [quando, resposta] : respostas) {
	if (quando <= agora) {
		Message& enviada = send(resposta.receiver);
		enviada.fields = resposta.fields;
		enviada.set("enviadaEm", agora);
	} else {
		adiadas.push_back({quando, resposta});
	}
}
// With 30 or less of battery and no interval, the courier asks the station for one, after the last conflict.
if (estado == "livre" && bateria <= 30 && reservaInicio < 0 && !pedindo) {
	const int inicio = std::max(agora + 1, livreEm);
	Message& pedido = send("Estacao");
	pedido.set("tipo", "reserve");
	pedido.set("inicio", inicio);
	pedido.set("fim", inicio + get<int>("duracaoRecarga"));
	pedindo = true;
}
set("estado", estado);
set("x", x);
set("y", y);
set("bateria", bateria);
set("entregas", entregas);
set("ocupadoAte", ocupadoAte);
set("tarefa", tarefa);
set("reservaInicio", reservaInicio);
set("reservaFim", reservaFim);
set("livreEm", livreEm);
set("pedindoReserva", pedindo ? 1 : 0);
set("respostas", adiadas);
)";

inline const std::string STATION_INITIALIZATION = R"(set("reservas", std::vector<Reservation>{});
set("confirmadas", 0);
set("conflitos", 0);
)";
inline const std::string STATION_DECISION = R"(auto reservas = get<std::vector<Reservation>>("reservas");
int confirmadas = get<int>("confirmadas");
int conflitos = get<int>("conflitos");
for (const Message& mensagem : received()) {
	if (mensagem.get<std::string>("tipo") != "reserve") continue;
	const Reservation pedido{mensagem.sender, mensagem.get<int>("inicio"), mensagem.get<int>("fim")};
	const Reservation* conflito = nullptr;
	for (const Reservation& reserva : reservas)
		if (pedido.start < reserva.end && reserva.start < pedido.end) conflito = &reserva;
	Message& resposta = send(mensagem.sender);
	if (conflito != nullptr) {
		resposta.set("tipo", "failure");
		resposta.set("livreEm", conflito->end);
		conflitos++;
	} else {
		reservas.push_back(pedido);
		resposta.set("tipo", "inform");
		resposta.set("inicio", pedido.start);
		resposta.set("fim", pedido.end);
		confirmadas++;
	}
}
set("reservas", reservas);
set("confirmadas", confirmadas);
set("conflitos", conflitos);
)";

/*!
 * \brief Builds the agents, channels and environment of CampusLogistics in \p network.
 *
 * Courier1 starts at the depot with 80 of battery and Courier2 next to it with 50. \p initialValues
 * replaces initial values of the agents by name, such as "estado=\"fora\"" or "atraso=3" of a courier
 * or "maximo=1" of the requester.
 */
inline void Build(Model* model, AgentNetwork* network, const std::map<std::string, std::string>& initialValues = {}) {
	auto* compiler = new CppCompiler(model, "Compiler");
	auto behavior = [&](const std::string& name, const std::string& initialization, const std::string& decision, const std::string& measured) {
		auto* rule = new RuleBehavior(model, name);
		rule->setCppCompiler(compiler);
		rule->setIncludes(INCLUDES);
		rule->setInitializationCode(initialization);
		rule->setDecisionCode(decision);
		rule->setMeasuredFields(measured);
		return rule;
	};
	RuleBehavior* requester = behavior("Requester", REQUESTER_INITIALIZATION, REQUESTER_DECISION, "");
	RuleBehavior* dispatcher = behavior("DispatcherAgent", DISPATCHER_INITIALIZATION, DISPATCHER_DECISION, "atribuidas semProposta custoMedio");
	RuleBehavior* courier = behavior("CourierAgent", COURIER_INITIALIZATION, COURIER_DECISION, "bateria entregas");
	RuleBehavior* station = behavior("ChargingStationAgent", STATION_INITIALIZATION, STATION_DECISION, "confirmadas conflitos");

	const std::map<std::string, std::string> defaults{{"Courier1", "x=0; y=0; bateria=80"}, {"Courier2", "x=0; y=1; bateria=50"}};
	std::map<std::string, AgentNode*> agents;
	for (const auto& [name, rule] : std::vector<std::pair<std::string, RuleBehavior*>>{
			 {"Requisitante", requester}, {"Dispatcher", dispatcher}, {"Courier1", courier}, {"Courier2", courier}, {"Estacao", station}}) {
		auto* agent = new AgentNode(model, name);
		agent->setBehavior(rule);
		auto* world = new RuleWorldModel(model);
		const auto initial = defaults.find(name);
		const auto replaced = initialValues.find(name);
		world->setInitialValues((initial != defaults.end() ? initial->second : "") + "; " + (replaced != initialValues.end() ? replaced->second : ""));
		agent->setWorldModel(world);
		network->addNode(agent);
		agents[name] = agent;
	}
	for (const auto& [source, destination] : std::vector<std::pair<std::string, std::string>>{
			 {"Requisitante", "Dispatcher"}, {"Dispatcher", "Courier1"}, {"Courier1", "Dispatcher"}, {"Dispatcher", "Courier2"}, {"Courier2", "Dispatcher"},
			 {"Courier1", "Estacao"}, {"Estacao", "Courier1"}, {"Courier2", "Estacao"}, {"Estacao", "Courier2"}}) {
		auto* channel = new AgentChannel(model, source + "_" + destination);
		channel->setSource(agents[source]);
		channel->setDestination(agents[destination]);
		channel->setAcceptedMessageTypes({Util::TypeOf<GenericMessage>()});
		network->addEdge(channel);
	}
	auto* environment = new RuleEnvironment(model, "Campus");
	environment->setCppCompiler(compiler);
	environment->setIncludes(INCLUDES);
	environment->setInitializationCode(ENVIRONMENT_INITIALIZATION);
	network->setEnvironment(environment);
}

} // namespace campus
