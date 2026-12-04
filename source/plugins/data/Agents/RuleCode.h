#ifndef RULECODE_H
#define RULECODE_H

/*
 * What the C++ code written by the modeler in a RuleBehavior or a RuleEnvironment sees.
 *
 * This header uses only the standard library, so the code compiled at the model check needs no
 * symbol of GenESyS. RuleBehavior and RuleEnvironment fill the data structures below, and the
 * generated code wraps them in the Agent and Environment classes, whose methods the modeler calls.
 */

#include <any>
#include <charconv>
#include <cmath>
#include <deque>
#include <functional>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace rule {

/*!
 * \brief Named fields, each with a copy of a number, a text or an object.
 *
 * Every number is kept as a double and every text as a std::string, so get<int>() reads a field
 * set with a double and get<std::string>() reads a field set with a string literal. An object is
 * read with its own type, which the code of the sender and of the receiver must both declare.
 */
class Fields {
public:
	template<typename T>
	void set(const std::string& name, T&& value) {
		using V = std::decay_t<T>;
		static_assert(std::is_convertible_v<V, std::string_view> || !(std::is_pointer_v<V> || std::is_member_pointer_v<V>),
		              "a field cannot keep a pointer, so that an agent never reaches the state of another");
		if constexpr (std::is_arithmetic_v<V>) {
			_fields[name] = static_cast<double>(value);
		} else if constexpr (std::is_convertible_v<V, std::string_view>) {
			_fields[name] = std::string(std::string_view(value));
		} else {
			_fields[name] = V(std::forward<T>(value));
		}
	}

	/*! \brief Copy of the field \p name. Throws when the field does not exist, has another type or has a number \p T cannot represent. */
	template<typename T>
	T get(const std::string& name) const {
		using V = std::decay_t<T>;
		auto it = _fields.find(name);
		if (it == _fields.end()) {
			throw std::invalid_argument("missing field \"" + name + "\"");
		}
		if constexpr (std::is_arithmetic_v<V>) {
			if (const double* number = std::any_cast<double>(&it->second)) {
				if (!representable<V>(*number)) {
					throw std::out_of_range("field \"" + name + "\" has a number that the type read cannot represent");
				}
				return static_cast<V>(*number);
			}
		} else if (const V* value = std::any_cast<V>(&it->second)) {
			return *value;
		}
		throw std::invalid_argument("field \"" + name + "\" has another type");
	}

	bool has(const std::string& name) const { return _fields.count(name) > 0; }
	bool isNumber(const std::string& name) const {
		auto it = _fields.find(name);
		return it != _fields.end() && std::any_cast<double>(&it->second) != nullptr;
	}
	bool empty() const { return _fields.empty(); }
	void clear() { _fields.clear(); }
	/*! \brief Copies every field of \p other over the fields of this one. */
	void merge(const Fields& other) {
		for (const auto& [name, value] : other._fields) {
			_fields[name] = value;
		}
	}

	/*! \brief Fields as "name=value; ...", with texts in quotes and objects only as <object>. */
	std::string show() const {
		std::string text;
		for (const auto& [name, value] : _fields) {
			text += (text.empty() ? "" : "; ") + name + "=";
			if (const double* number = std::any_cast<double>(&value)) {
				char digits[32];
				text += std::string(digits, std::to_chars(digits, digits + sizeof(digits), *number).ptr);
			} else if (const std::string* string = std::any_cast<std::string>(&value)) {
				text += "\"" + *string + "\"";
			} else {
				text += "<object>";
			}
		}
		return text;
	}

private:
	/*!
	 * \brief Whether \p value converts to \p V without undefined behavior. Integers and float refuse NaN, infinity and values
	 * out of their range, and an integer truncates the fractional part. The bounds of an integer are 2^digits, a power of
	 * two and so exact in a double, unlike the maximum of a 64-bit integer.
	 */
	template<typename V>
	static bool representable(double value) {
		if constexpr (std::is_integral_v<V> && !std::is_same_v<V, bool>) {
			const double above = std::ldexp(1.0, std::numeric_limits<V>::digits);
			const double truncated = std::trunc(value);
			return truncated >= (std::is_signed_v<V> ? -above : 0.0) && truncated < above;
		} else if constexpr (std::is_same_v<V, float>) {
			return std::isfinite(value) && std::abs(value) <= std::numeric_limits<float>::max();
		} else {
			return true;
		}
	}

	std::map<std::string, std::any> _fields;
};

/*! \brief Message between agents, or to the environment when the receiver is empty. */
struct Message {
	std::string sender;
	std::string receiver;
	Fields fields;

	template<typename T>
	void set(const std::string& name, T&& value) { fields.set(name, std::forward<T>(value)); }
	template<typename T>
	T get(const std::string& name) const { return fields.get<T>(name); }
	bool has(const std::string& name) const { return fields.has(name); }
};

/*! \brief What RuleBehavior gives to the code of one agent and receives back. */
struct AgentData {
	std::string name;
	/*! \brief Round of the network, counted from 1 in each replication, and 0 in the initialization. */
	unsigned int round = 0;
	/*! \brief World model of the agent at the start of the round. */
	const Fields* world = nullptr;
	/*! \brief Fields the code sets, written to the world model when the decision is applied. */
	Fields changes;
	std::vector<Message> received;
	/*! \brief Agents to which the outgoing channels of the agent allow sending messages. */
	std::vector<std::string> neighbors;
	std::deque<Message> sent;
	const Fields* environment = nullptr;
	std::function<double()> random;
};

/*!
 * \brief Methods that the initialization and the decision code of a RuleBehavior call.
 *
 * get() reads the world model as it was at the start of the round, and set() writes the field to
 * the decision, so a field set in a round is read with its new value only in the next round.
 */
class Agent {
public:
	explicit Agent(AgentData& data) : _data(data) {}

	const std::string& name() const { return _data.name; }
	unsigned int round() const { return _data.round; }
	template<typename T>
	T get(const std::string& field) const { return _data.world->get<T>(field); }
	bool has(const std::string& field) const { return _data.world->has(field); }
	template<typename T>
	void set(const std::string& field, T&& value) { _data.changes.set(field, std::forward<T>(value)); }
	const std::vector<Message>& received() const { return _data.received; }
	const std::vector<std::string>& neighbors() const { return _data.neighbors; }
	/*! \brief New message to \p receiver, which needs a channel from this agent. The code fills its fields. */
	Message& send(const std::string& receiver) {
		_data.sent.push_back(Message{_data.name, receiver, {}});
		return _data.sent.back();
	}
	Message& sendToEnvironment() { return send(""); }
	template<typename T>
	T environment(const std::string& field) const {
		if (_data.environment == nullptr) {
			throw std::invalid_argument("the network has no environment with fields");
		}
		return _data.environment->get<T>(field);
	}
	/*! \brief Uniform number in [0, 1) from the sampler of GenESyS. */
	double random() { return _data.random(); }

private:
	AgentData& _data;
};

/*! \brief What RuleEnvironment gives to its code. */
struct EnvironmentData {
	Fields* fields = nullptr;
	/*! \brief Messages sent to the environment in the round, ordered by sender. */
	std::vector<Message> received;
	std::function<double()> random;
};

/*! \brief Methods that the initialization and the update code of a RuleEnvironment call. */
class Environment {
public:
	explicit Environment(EnvironmentData& data) : _data(data) {}

	template<typename T>
	T get(const std::string& field) const { return _data.fields->get<T>(field); }
	bool has(const std::string& field) const { return _data.fields->has(field); }
	template<typename T>
	void set(const std::string& field, T&& value) { _data.fields->set(field, std::forward<T>(value)); }
	const std::vector<Message>& received() const { return _data.received; }
	double random() { return _data.random(); }

private:
	EnvironmentData& _data;
};

/*! \brief Size of the data structures above, which the compiled code and GenESyS must agree on. */
inline std::size_t CodeLayout() {
	return sizeof(Fields) + sizeof(Message) * 10 + sizeof(AgentData) * 100 + sizeof(EnvironmentData) * 1000;
}

} // namespace rule

#endif /* RULECODE_H */
