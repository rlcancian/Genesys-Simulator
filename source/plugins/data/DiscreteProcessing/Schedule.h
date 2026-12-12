/*
 * Click nbfs://nbhost/SystemFileSystem/Templates/Licenses/license-default.txt to change this license
 * Click nbfs://nbhost/SystemFileSystem/Templates/cppFiles/class.h to edit this template
 */

/* 
 * File:   Schedule.h
 * Author: Prof. Rafael Luiz Cancian, Dr. Eng.
 *
 * Created on 14 de dezembro de 2022, 04:24
 */

#ifndef SCHEDULE_H
#define SCHEDULE_H

#include "../../../kernel/simulator/model/ModelDataDefinition.h"
#include "kernel/simulator/PluginInformation.h"
#include "kernel/util/List.h"

/*!
 * \brief One (expression, duration, rule) triple inside a Schedule.
 *
 * \c expression is evaluated to produce the value that applies for
 * \c duration time units before moving to the next item; this is the
 * closest correspondence to one row of Arena's Schedule module
 * "Durations" repeat group (Value/Duration pairs), generalized from a
 * static value to a parsed expression. \c rule mirrors Arena's per-resource
 * "Schedule Rule" (ignore/preempt/wait a busy unit on a capacity decrease),
 * attached here per schedule item rather than per Resource; see Resource
 * for the open question of how/whether the two map onto each other.
 */
class SchedulableItem {
public:

	enum class Rule : int {
		IGNORE = 1, PREEMPT = 2, WAIT = 3
	};

public:

    SchedulableItem(std::string expression, double duration, SchedulableItem::Rule rule = SchedulableItem::Rule::IGNORE) {
		this->expression = expression;
		this->duration = duration;
		this->rule = rule;
	}
public:

	void setDuration(double duration) {
		this->duration = duration;
	}

	double getDuration() const {
		return duration;
	}

	void setExpression(std::string expression) {
		this->expression = expression;
	}

	std::string getExpression() const {
		return expression;
	}

	void setRule(SchedulableItem::Rule rule) {
		this->rule = rule;
	}

	SchedulableItem::Rule getRule() const {
		return rule;
	}

protected:
private:
	std::string expression;
	double duration;
	SchedulableItem::Rule rule;
};

//class SchedulableResourceItem : public SchedulableItem {
//};

class Schedule : public ModelDataDefinition {
public:
	Schedule(Model* model, std::string name = "");
	virtual ~Schedule() override;
public: // static
	static ModelDataDefinition* LoadInstance(Model* model, GenesysKernel::PersistenceRecord *fields);
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");
public: // virtual
	virtual std::string show() override;
public:
	std::string getExpression();
	GenesysKernel::List<SchedulableItem*>* getSchedulableItems() const;
	void setRepeatAfterLast(bool _repeatAfterLast);
	bool isRepeatAfterLast() const;
protected: // must be overriden 
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord *fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord *fields, bool saveDefaultValues) override;
protected: // could be overriden by derived classes
	virtual bool _check(std::string& errorMessage) override;
	/*! This method returns all changes in the parser that are needed by plugins of this ModelDatas. When connecting a new plugin, ParserChangesInformation are used to change parser source code, whch is after compiled and dinamically linked to to simulator kernel to reflect the changes */
	virtual GenesysKernel::ParserChangesInformation* _getParserChangesInformation() override;
	virtual void _initBetweenReplications() override;
	virtual void _addSimulationControl(GenesysKernel::SimulationControl* property) override;
protected:
	// virtual void _createInternalStatisticReporters() override;
	// virtual void _createNonEditableDataDefinitions() override;
	// virtual void _createEditableDataDefinitions() override;
	// virtual void _createAttachedAttributes() override;

private:

	const struct DEFAULT_VALUES {
		//const std::string someString = "Test";
		//const unsigned int someUint = 1;
		bool repeatAfterLast = true;
	} DEFAULT;
	bool _repeatAfterLast = DEFAULT.repeatAfterLast;
	GenesysKernel::List<SchedulableItem*>* _schedulableItems = new GenesysKernel::List<SchedulableItem*>();
	//std::string _someString = DEFAULT.someString;
	//unsigned int _someUint = DEFAULT.someUint;
};

#endif /* SCHEDULE_H */
