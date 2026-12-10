/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   Collector_if.h
 * Author: rafael.luiz.cancian
 *
 * Created on 14 de Agosto de 2018, 14:16
 */

#ifndef COLLECTOR_IF_H
#define COLLECTOR_IF_H

#include <string>
#include <functional>

namespace GenesysKernel {

/*!
 */
typedef std::function<void(double, double) > CollectorAddValueHandler;

template<typename Class>
CollectorAddValueHandler setCollectorAddValueHandler(void (Class::*function)(double, double), Class * object) {
	return std::bind(function, object, std::placeholders::_1, std::placeholders::_2);
}

typedef std::function<void() > CollectorClearHandler;

template<typename Class>
CollectorClearHandler setCollectorClearHandler(void (Class::*function)(), Class * object) {
	return std::bind(function, object);
}

/*!
 * \brief Interface responsible for collecting observations of a stochastic variable.
 *
 * A collector stores values generated during simulation and optionally supports
 * callbacks for integration with online statistics, tracing or UI updates.
 */
class Collector_if {
public:
	virtual ~Collector_if() = default;
	/*!
	 * \brief clear
	 */
	/*! \brief Clears all collected values and resets internal state. */
	virtual void clear() = 0;
	/*!
	 * \brief addValue
	 * \param value
	 * \param weight
	 */
	/*! \brief Adds a new observed value (with optional weight). */
	virtual void addValue(double value, double weight=1) = 0;
	/*!
	 * \brief getLastValue
	 * \return
	 */
	/*! \brief Returns the last collected value. */
	virtual double getLastValue() = 0;
	/*!
	 * \brief numElements
	 * \return
	 */
	/*! \brief Returns the number of stored observations. */
	virtual unsigned long numElements() = 0;
public:
	/*!
	 * \brief setAddValueHandler
	 * \param addValueHandler
	 */
	/*! \brief Registers a callback triggered after each added value. */
	virtual void setAddValueHandler(CollectorAddValueHandler addValueHandler) = 0;
	/*!
	 * \brief setClearHandler
	 * \param clearHandler
	 */
	/*! \brief Registers a callback triggered when the collector is cleared. */
	virtual void setClearHandler(CollectorClearHandler clearHandler) = 0;
};

} // namespace GenesysKernel

// TEMPORARY NAMESPACE-MIGRATION BRIDGE: remove after all consumers use
// GenesysKernel-qualified collector types explicitly.
using GenesysKernel::CollectorAddValueHandler;
using GenesysKernel::setCollectorAddValueHandler;
using GenesysKernel::CollectorClearHandler;
using GenesysKernel::setCollectorClearHandler;
using GenesysKernel::Collector_if;

#endif /* COLLECTOR_IF_H */
