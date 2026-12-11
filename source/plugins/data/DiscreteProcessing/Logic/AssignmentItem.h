/*
 * The MIT License
 *
 * Copyright 2022 rlcancian.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

/* 
 * File:   AssignmentItem.h
 * Author: Prof. Rafael Luiz Cancian, Dr. Eng.
 *
 * Created on 2 de fevereiro de 2022, 14:12
 */

#ifndef ASSIGNMENTITEM_H
#define ASSIGNMENTITEM_H

#include <functional>
#include "../../../../kernel/simulator/model/Model.h"
#include "../../../../kernel/util/List.h"

/*!
 * \brief One (destination, expression) pair used by Assign and by
 * Sequence's per-step assignments.
 *
 * \c destination is a free-form name, optionally with a `[index]` suffix
 * (parsed by the owning component, e.g. \c Assign::_destinationBaseName()/
 * \c _destinationIndex()); \c _isAttributeNotVariable selects whether it
 * names an Attribute or a Variable. \c expression is evaluated through the
 * parser at dispatch time. There is no dedicated destination kind for an
 * entity's EntityType, its picture, or an arbitrary "system variable" —
 * see Assign for the corresponding Arena divergence.
 */
class Assignment {
public:
	Assignment(Model* model, std::string destination, std::string expression="1", bool isAttributeNotVariable = true);
	Assignment(std::string destination, std::string expression, bool isAttributeNotVariable = true);
	virtual ~Assignment();
	void setDestination(std::string _destination);
	std::string getDestination() const;
	void setExpression(std::string _expression);
	std::string getExpression() const;
	void setAttributeNotVariable(bool isAttributeNotVariable);
	bool isAttributeNotVariable() const;
	void setChangeCallback(std::function<void(Assignment&)> callback);

	// TODO: don't have name
	std::string getName() const;

	GenesysKernel::List<GenesysKernel::SimulationControl*>* getSimulationControls() const;
	void ensureSimulationControls(Model* model);
    void _addSimulationControl(GenesysKernel::SimulationControl* control);

	std::string getTypeDC() {return _typeDC;};
public:
	bool loadInstance(GenesysKernel::PersistenceRecord *fields, unsigned int parentIndex);
	void saveInstance(GenesysKernel::PersistenceRecord *fields, unsigned int parentIndex, bool saveDefault);
private:
	void _updateTypeDC();
	std::string _destination = "";
	std::string _expression = "";
	bool _isAttributeNotVariable = true;
	std::string _typeDC;
	std::function<void(Assignment&)> _changeCallback = nullptr;

	GenesysKernel::List<GenesysKernel::SimulationControl*>* _simulationControls = new GenesysKernel::List<GenesysKernel::SimulationControl*>();
};


#endif /* ASSIGNMENTITEM_H */
