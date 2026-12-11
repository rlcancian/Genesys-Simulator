#include "LLMBehavior.h"
#include "AgentNode.h"
#include "LLMDecision.h"
#include "LLMWorldModel.h"
#include "TextMessage.h"

#include "kernel/simulator/PluginInformation.h"
#include "kernel/simulator/essentialPlugins/StatisticsCollector.h"

using namespace Plugins;
#include "kernel/simulator/model/Model.h"
#include "plugins/data/AI/AISupport.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>

using namespace GenesysKernel;

#ifdef PLUGINCONNECT_DYNAMIC
extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &LLMBehavior::GetPluginInformation;
}
#endif

namespace {
/*!
 * Reads a response that must be one JSON object, with only spaces around it, and keeps its fields. The value of a
 * field is kept only when it is a text, so that a required text of another type is told apart from a missing field.
 */
class JsonReader {
public:
	using Fields = std::map<std::string, std::optional<std::string>>;

	static Fields Object(const std::string& text) {
		JsonReader reader(text);
		Fields fields;
		reader._object(&fields);
		reader._space();
		if (reader._position != text.size()) {
			reader._fail("text after the object");
		}
		return fields;
	}

private:
	explicit JsonReader(const std::string& text) : _text(text) {}

	[[noreturn]] void _fail(const std::string& reason) const {
		throw std::invalid_argument("response is not one JSON object, " + reason + " at position " + std::to_string(_position) + ": " + _text);
	}
	char _peek() const { return _position < _text.size() ? _text[_position] : '\0'; }
	void _space() {
		while (std::isspace(static_cast<unsigned char>(_peek()))) _position++;
	}
	bool _next(char c) {
		_space();
		if (_peek() != c) return false;
		_position++;
		return true;
	}
	void _expect(char c) {
		if (!_next(c)) _fail(std::string("expected '") + c + "'");
	}
	bool _literal(const std::string& word) {
		if (_text.compare(_position, word.size(), word) != 0) return false;
		_position += word.size();
		return true;
	}
	// An object, whose fields are kept in \p fields when it is given.
	void _object(Fields* fields) {
		_expect('{');
		if (_next('}')) return;
		do {
			_space();
			const std::string name = _string();
			_expect(':');
			const std::optional<std::string> value = _value();
			if (fields != nullptr) (*fields)[name] = value;
		} while (_next(','));
		_expect('}');
	}
	// A value of any type, returned only when it is a text.
	std::optional<std::string> _value() {
		_space();
		if (_peek() == '"') return _string();
		if (_peek() == '{') {
			_object(nullptr);
		} else if (_peek() == '[') {
			_position++;
			if (!_next(']')) {
				do {
					_value();
				} while (_next(','));
				_expect(']');
			}
		} else if (!_literal("true") && !_literal("false") && !_literal("null")) {
			_number();
		}
		return std::nullopt;
	}
	void _number() {
		auto digits = [this]() {
			if (!std::isdigit(static_cast<unsigned char>(_peek()))) _fail("expected a value");
			while (std::isdigit(static_cast<unsigned char>(_peek()))) _position++;
		};
		if (_peek() == '-') _position++;
		if (_peek() == '0') {
			_position++;
		} else {
			digits();
		}
		if (_peek() == '.') {
			_position++;
			digits();
		}
		if (_peek() == 'e' || _peek() == 'E') {
			_position++;
			if (_peek() == '+' || _peek() == '-') _position++;
			digits();
		}
	}
	std::string _string() {
		if (_peek() != '"') _fail("expected a text");
		_position++;
		std::string result;
		while (true) {
			if (_position >= _text.size()) _fail("text without its closing quote");
			const unsigned char c = _text[_position++];
			if (c == '"') return result;
			if (c < 0x20) _fail("control character in a text");
			if (c != '\\') {
				result += static_cast<char>(c);
				continue;
			}
			const char escape = _peek();
			_position++;
			switch (escape) {
				case '"': case '\\': case '/': result += escape; break;
				case 'b': result += '\b'; break;
				case 'f': result += '\f'; break;
				case 'n': result += '\n'; break;
				case 'r': result += '\r'; break;
				case 't': result += '\t'; break;
				case 'u': _utf8(_codePoint(), result); break;
				default: _fail("invalid escape");
			}
		}
	}
	// Code point of a \u escape, joining a surrogate pair.
	unsigned int _codePoint() {
		unsigned int code = _hex();
		if (code >= 0xD800 && code <= 0xDBFF) {
			if (!_literal("\\u")) _fail("high surrogate without its pair");
			const unsigned int low = _hex();
			if (low < 0xDC00 || low > 0xDFFF) _fail("invalid surrogate pair");
			code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
		} else if (code >= 0xDC00 && code <= 0xDFFF) {
			_fail("low surrogate without its pair");
		}
		return code;
	}
	unsigned int _hex() {
		unsigned int code = 0;
		for (int i = 0; i < 4; i++) {
			const char c = _peek();
			if (!std::isxdigit(static_cast<unsigned char>(c))) _fail("invalid \\u escape");
			code = code * 16 + (std::isdigit(static_cast<unsigned char>(c)) ? c - '0' : std::tolower(static_cast<unsigned char>(c)) - 'a' + 10);
			_position++;
		}
		return code;
	}
	static void _utf8(unsigned int code, std::string& text) {
		if (code < 0x80) {
			text += static_cast<char>(code);
		} else if (code < 0x800) {
			text += static_cast<char>(0xC0 | (code >> 6));
			text += static_cast<char>(0x80 | (code & 0x3F));
		} else if (code < 0x10000) {
			text += static_cast<char>(0xE0 | (code >> 12));
			text += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
			text += static_cast<char>(0x80 | (code & 0x3F));
		} else {
			text += static_cast<char>(0xF0 | (code >> 18));
			text += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
			text += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
			text += static_cast<char>(0x80 | (code & 0x3F));
		}
	}

	const std::string& _text;
	std::size_t _position = 0;
};

// One line per message with its sender, as the agent reads it in the prompt.
std::string lines(const std::vector<std::shared_ptr<AgentMessage>>& messages, const std::string& kind) {
	std::string text;
	for (const std::shared_ptr<AgentMessage>& message : messages) {
		text += (message->getSender() != nullptr ? kind + " message from " + message->getSender()->getName() : std::string("Environment"))
				+ ": " + message->show() + "\n";
	}
	return text;
}
}

LLMBehavior::LLMBehavior(Model* model, std::string name)
	: AgentBehavior(model, Util::TypeOf<LLMBehavior>(), name) {
	auto* support = new SimulationControlString(
		[this]() { return _aiSupport != nullptr ? _aiSupport->getName() : std::string(""); },
		[this](std::string name) { setAISupport(_findAISupport(_parentModel, name)); },
		Util::TypeOf<LLMBehavior>(), getName(), "AISupport", "AISupport consulted by the agents of this behavior.");
	auto* promptTemplate = new SimulationControlString(
		std::bind(&LLMBehavior::getPromptTemplate, this), std::bind(&LLMBehavior::setPromptTemplate, this, std::placeholders::_1),
		Util::TypeOf<LLMBehavior>(), getName(), "PromptTemplate", "Instructions written at the end of the prompt, after what the agent is, remembers and perceives.");
	promptTemplate->setPreferredEditorHint(SimulationControlEditorHint::MultiLineText);
	for (GenesysKernel::SimulationControl* control : std::vector<GenesysKernel::SimulationControl*>{support, promptTemplate}) {
		_parentModel->getControls()->insert(control);
		_addSimulationControl(control);
	}
}

GenesysKernel::PluginInformation* LLMBehavior::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<LLMBehavior>(), &LLMBehavior::LoadInstance, &LLMBehavior::NewInstance);
	info->setCategory("Agents");
	info->insertDynamicLibFileDependence("aisupport.so");
	info->setDescriptionHelp("Behavior of LLM agents: builds the prompt with the persona, the memory and the perception of each agent and consults an AISupport.");
	return info;
}

ModelDataDefinition* LLMBehavior::LoadInstance(Model* model, PersistenceRecord* fields) {
	// The AISupport is another element of the model. Until it is loaded, the loader tries this behavior again.
	const std::string support = fields->loadField("aiSupport", std::string(""));
	if (!support.empty() && _findAISupport(model, support) == nullptr) {
		return nullptr;
	}
	LLMBehavior* behavior = new LLMBehavior(model);
	behavior->_loadInstance(fields);
	return behavior;
}

ModelDataDefinition* LLMBehavior::NewInstance(Model* model, std::string name) {
	return new LLMBehavior(model, name);
}

std::unique_ptr<AgentDecision> LLMBehavior::decide(const AgentPerception& perception, const AgentWorldModel* worldModel) {
	const auto* world = static_cast<const LLMWorldModel*>(worldModel);
	auto decision = std::make_unique<LLMDecision>();
	decision->received = lines(perception.messages, "Private");
	std::string receivers;
	for (AgentNode* neighbor : perception.neighbors) {
		receivers += (receivers.empty() ? "" : ", ") + neighbor->getName();
	}
	const std::string prompt = "Agent: " + perception.agent->getName() + "\nPersona: " + world->getPersona()
			+ "\nMemory:\n" + world->getMemory() + "Perceived now:\n" + lines(perception.environment, "Public") + decision->received
			+ "Agents you can send private messages to: " + receivers + "\n" + _promptTemplate;

	// The memory is in the world model, so the conversation in the AISupport is cleared right after the call.
	const std::string key = getName() + ":" + perception.agent->getName();
	const auto start = std::chrono::steady_clock::now();
	const AIConversationResponse answer = _aiSupport->converse(key, prompt);
	decision->latency = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	_aiSupport->clearConversation(key);
	if (!answer.success) {
		throw std::runtime_error(answer.errorMessage);
	}
	decision->tokens = answer.inputTokens + answer.outputTokens;

	// Each action requires its fields, all of them texts.
	const JsonReader::Fields response = JsonReader::Object(answer.content);
	auto field = [&](const std::string& name) {
		auto it = response.find(name);
		if (it == response.end() || !it->second.has_value()) {
			throw std::invalid_argument("response without the text field \"" + name + "\": " + answer.content);
		}
		return *it->second;
	};
	const std::string action = field("action");
	if (action == "publish") {
		const std::string text = field("text");
		decision->messages.push_back(std::make_shared<TextMessage>(perception.agent, nullptr, text));
		decision->response = "publish: " + text;
	} else if (action == "send") {
		const std::string to = field("to");
		const std::string text = field("text");
		auto receiver = std::find_if(perception.neighbors.begin(), perception.neighbors.end(), [&](AgentNode* neighbor) { return neighbor->getName() == to; });
		if (receiver == perception.neighbors.end()) {
			throw std::invalid_argument("response sends to unknown agent \"" + to + "\"");
		}
		decision->messages.push_back(std::make_shared<TextMessage>(perception.agent, *receiver, text));
		decision->response = "send to " + to + ": " + text;
	} else if (action == "none") {
		decision->response = "none";
	} else {
		throw std::invalid_argument("response with unknown action \"" + action + "\"");
	}
	return decision;
}

void LLMBehavior::apply(AgentDecision* decision, AgentWorldModel* worldModel) {
	auto* llmDecision = static_cast<LLMDecision*>(decision);
	static_cast<LLMWorldModel*>(worldModel)->remember(llmDecision->received + "Decided: " + llmDecision->response + "\n");
	if (_tokens != nullptr) {
		_tokens->getStatistics()->getCollector()->addValue(llmDecision->tokens);
		_latency->getStatistics()->getCollector()->addValue(llmDecision->latency);
	}
}

std::string LLMBehavior::worldModelType() const {
	return Util::TypeOf<LLMWorldModel>();
}

std::vector<std::string> LLMBehavior::producedMessageTypes() const {
	return {Util::TypeOf<TextMessage>()};
}

std::vector<std::string> LLMBehavior::acceptedMessageTypes() const {
	return {Util::TypeOf<TextMessage>()};
}

void LLMBehavior::setAISupport(AISupport* support) {
	_aiSupport = support;
	if (support != nullptr) {
		_attachedDataInsert("AISupport", support);
	} else {
		_attachedDataRemove("AISupport");
	}
}

AISupport* LLMBehavior::getAISupport() const {
	return _aiSupport;
}

void LLMBehavior::setPromptTemplate(const std::string& promptTemplate) {
	_promptTemplate = promptTemplate;
}

std::string LLMBehavior::getPromptTemplate() const {
	return _promptTemplate;
}

bool LLMBehavior::_loadInstance(PersistenceRecord* fields) {
	bool res = AgentBehavior::_loadInstance(fields);
	if (res) {
		setAISupport(_findAISupport(_parentModel, fields->loadField("aiSupport", std::string(""))));
		_promptTemplate = fields->loadField("promptTemplate", DEFAULT_PROMPT_TEMPLATE);
	}
	return res;
}

void LLMBehavior::_saveInstance(PersistenceRecord* fields, bool saveDefaultValues) {
	AgentBehavior::_saveInstance(fields, saveDefaultValues);
	fields->saveField("aiSupport", _aiSupport != nullptr ? _aiSupport->getName() : std::string(""));
	fields->saveField("promptTemplate", _promptTemplate, DEFAULT_PROMPT_TEMPLATE, saveDefaultValues);
}

bool LLMBehavior::_check(std::string& errorMessage) {
	if (_aiSupport == nullptr) {
		errorMessage += "LLMBehavior \"" + getName() + "\" has no AISupport. ";
		return false;
	}
	return true;
}

void LLMBehavior::_createInternalStatisticReporters() {
	_statisticReportersClear();
	_tokens = nullptr;
	_latency = nullptr;
	if (_reportStatistics) {
		_tokens = new StatisticsCollector(_parentModel, getName() + ".Tokens", this);
		_latency = new StatisticsCollector(_parentModel, getName() + ".Latency", this);
		_statisticReporterInsert("Tokens", _tokens);
		_statisticReporterInsert("Latency", _latency);
	}
}

AISupport* LLMBehavior::_findAISupport(Model* model, const std::string& name) {
	return dynamic_cast<AISupport*>(model->getDataManager()->getDataDefinition(Util::TypeOf<AISupport>(), name));
}
