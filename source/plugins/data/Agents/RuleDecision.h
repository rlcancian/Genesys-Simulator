#ifndef RULEDECISION_H
#define RULEDECISION_H

#include "AgentDecision.h"
#include "RuleCode.h"

/*! \brief Fields that the decision code of a rule-based agent set, written to its world model in apply(). */
class RuleDecision : public AgentDecision {
public:
	std::string show() const override { return fields.show(); }

public:
	rule::Fields fields;
};

#endif /* RULEDECISION_H */
