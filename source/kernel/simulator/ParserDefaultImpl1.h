/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   ParserDefaultImpl1.h
 * Author: rafael.luiz.cancian
 *
 * Created on 2 de Agosto de 2018, 01:25
 */

#ifndef PARSERDEFAULTIMPL1_H
#define PARSERDEFAULTIMPL1_H

#include "Parser_if.h"
namespace GenesysKernel {
class Model;

class ParserDefaultImpl1 : public Parser_if {
public:
	ParserDefaultImpl1(Model* model);
	virtual ~ParserDefaultImpl1() = default;
public:
	virtual double parse(const std::string expression) override; // may throw exception
    virtual double parse(const std::string expression, bool& success, std::string& errorMessage) override;
    virtual std::string getErrorMessage() override;
private:
	Model* _model;
};
} // namespace GenesysKernel

// TEMPORARY NAMESPACE-MIGRATION BRIDGE: remove after all consumers are qualified.
using GenesysKernel::ParserDefaultImpl1;
#endif /* PARSERDEFAULTIMPL1_H */

