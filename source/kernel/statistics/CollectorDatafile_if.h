/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   CollectorDatafile_if.h
 * Author: rafael.luiz.cancian
 *
 * Created on 30 de Agosto de 2018, 16:45
 */

#ifndef COLLECTORDATAFILE_IF_H
#define COLLECTORDATAFILE_IF_H

#include "Collector_if.h"

namespace GenesysKernel {

/*!
 * \brief Collector interface specialized in file-backed value storage.
 *
 * Besides standard collection operations, implementations provide sequential/random
 * access to persisted samples and filename management for the underlying dataset.
 */
class CollectorDatafile_if : public Collector_if {
public:
	virtual ~CollectorDatafile_if() = default;
	/*!
	 * \brief getValue
	 * \param rank
	 * \return
	 */
	virtual double getValue(unsigned int rank) = 0; /**< Get a value from a specific position */
	/*!
	 * \brief seekFirstValue
	 */
	virtual void seekFirstValue() = 0; /**< Set the pointer to the first value in the file */
	/*!
	 * \brief getNextValue
	 * \return
	 */
	virtual double getNextValue() = 0; /**< Get the next value in the file and advances the pointer */
	/*!
	 * \brief getDataFilename
	 * \return
	 */
	/*! \brief Returns the filename used to persist collected values. */
	virtual std::string getDataFilename() = 0;
	/*!
	 * \brief setDataFilename
	 * \param filename
	 */
	/*! \brief Sets/updates the filename used to store collected data. */
	virtual void setDataFilename(std::string filename) = 0;
};

} // namespace GenesysKernel

// TEMPORARY NAMESPACE-MIGRATION BRIDGE: remove after all consumers use
// GenesysKernel::CollectorDatafile_if explicitly.
using GenesysKernel::CollectorDatafile_if;

#endif /* COLLECTORDATAFILE_IF_H */
