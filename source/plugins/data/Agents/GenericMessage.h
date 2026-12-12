#ifndef GENERICMESSAGE_H
#define GENERICMESSAGE_H

#include "AgentMessage.h"
#include "RuleCode.h"
#include "kernel/util/Util.h"

#include <utility>

/*!
 * \brief Message of rule-based agents, with fields that the code of the agents defines, including
 * the type of the message when the model distinguishes types.
 */
class GenericMessage : public AgentMessage {
public:
	GenericMessage(AgentNode* sender, AgentNode* receiver, rule::Message content)
		: AgentMessage(GenesysKernel::Util::TypeOf<GenericMessage>(), sender, receiver), _content(std::move(content)) {}
	const rule::Message& getContent() const { return _content; }
	std::string show() const override { return _content.fields.show(); }

private:
	rule::Message _content;
};

#endif /* GENERICMESSAGE_H */
