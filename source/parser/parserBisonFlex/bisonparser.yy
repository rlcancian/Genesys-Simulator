// Semantic actions are disabled during syntax-only validation. Keep these guards
// when regenerating GenesysParser.cpp from this authoritative grammar.
%skeleton "lalr1.cc" /* -*- C++ -*- */
%require "3.0.4"
%defines
%define api.parser.class {genesyspp_parser} //Name of the parses class
%define api.token.constructor //let that way or change YY_DECL prototype
%define api.value.type variant
%define parse.assert //Checks for constructor and destructor(?)
%code requires
{
	#include <string>
	#include <cmath>
	#include <algorithm>
	#include <utility>
	#include <vector>
	#include "obj_t.h"
	#include "kernel/util/Util.h"
	#include "kernel/simulator/essentialPlugins/Attribute.h"
	#include "kernel/simulator/essentialPlugins/Counter.h"

	/****begin_Includes_plugins****/

		/**begin_Includes:Variable**/
		#include "plugins/data/DiscreteProcessing/Logic/Variable.h"
		/**end_Includes:Variable**/

		/**begin_Includes:Queue**/
		#include "plugins/data/DiscreteProcessing/Queue.h"
		/**end_Includes:Queue**/

		/**begin_Includes:Formula**/
		#include "plugins/data/DiscreteProcessing/Logic/Formula.h"
		/**end_Includes:Formula**/

		/**begin_Includes:Resource**/
		#include "plugins/data/DiscreteProcessing/Allocation/Resource.h"
		/**end_Includes:Resource**/

		/**begin_Includes:Set**/
		#include "plugins/data/DiscreteProcessing/Logic/Set.h"
		/**end_Includes:Set**/

	/****end_Includes_plugins****/

#ifdef YYDEBUG
  yydebug = 1;
#endif

	class genesyspp_driver;
}

//%define api.value.type {obj_t} //c++ types for semantic values
 //c++ types for semantic values
// The parsing context.
%param { genesyspp_driver& driver } //aditional params for yylex/yyparse
%locations // allows for more accurate syntax error messages.
%initial-action
{
  // Initialize the initial location.
  //@$.begin.filename = @$.end.filename = &driver.getFile();
};
 //for debugging
%define parse.error verbose //error level to show
%code
{
# include "Genesys++-driver.h"
# include <exception>
using namespace GenesysKernel;
using namespace Plugins;

namespace {

std::string buildProbError(const std::string& functionName, const std::string& details) {
	return std::string("Error evaluating ") + functionName + ": " + details;
}

void failProbFunction(genesyspp_driver& driver, const std::string& message) {
	driver.setErrorMessage(message);
	driver.setResult(-1);
}

std::string parserIndexPart(double value) {
	return GenesysKernel::SparseValueStore::makeIndexKey(std::vector<unsigned int>{static_cast<unsigned int>(value)});
}

std::string appendParserIndex(const std::string& currentKey, double value) {
	return GenesysKernel::SparseValueStore::appendIndexKeyFromDouble(currentKey, value);
}

void copyAttributeStore(genesyspp_driver& driver, const obj_t& destination, const obj_t& source) {
	Model* model = driver.getModel();
	auto* entity = model != nullptr && model->getSimulation() != nullptr && model->getSimulation()->getCurrentEvent() != nullptr
		? model->getSimulation()->getCurrentEvent()->getEntity()
		: nullptr;
	auto* destinationAttribute = dynamic_cast<Attribute*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Attribute>(), destination.id));
	auto* sourceAttribute = dynamic_cast<Attribute*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Attribute>(), source.id));
	if (entity == nullptr || destinationAttribute == nullptr || sourceAttribute == nullptr) {
		return;
	}
	entity->copyAttributeValues(destinationAttribute->getName(), sourceAttribute->getName());
}

void copyVariableStore(genesyspp_driver& driver, const obj_t& destination, const obj_t& source) {
	Model* model = driver.getModel();
	auto* destinationVariable = dynamic_cast<Variable*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), destination.id));
	auto* sourceVariable = dynamic_cast<Variable*>(model->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), source.id));
	if (destinationVariable == nullptr || sourceVariable == nullptr) {
		return;
	}
	destinationVariable->copyValuesFrom(*sourceVariable);
}

}

}

// numbers
%token <obj_t> NUMD
%token <obj_t> NUMH
%token <obj_t> CTEZERO

// relational operators
%token <obj_t> oLE
%token <obj_t> oGE
%token <obj_t> oEQ
%token <obj_t> oNE

// logic operators
%token <obj_t> oAND
%token <obj_t> oOR
%token <obj_t> oNAND
%token <obj_t> oXOR
%token <obj_t> oNOT

// trigonometric functions
%token <obj_t> fSIN
%token <obj_t> fCOS

// math functions
%token <obj_t> fROUND
%token <obj_t> fMOD
%token <obj_t> fTRUNC
%token <obj_t> fFRAC
%token <obj_t> fEXP
%token <obj_t> fSQRT
%token <obj_t> fLOG
%token <obj_t> fLN
%token <obj_t> mathMIN
%token <obj_t> mathMAX

// string functions
%token <obj_t> fVAL
%token <obj_t> fEVAL
%token <obj_t> fLENG

// probability distributionsformulaValue
%token <obj_t> fRND1
%token <obj_t> fEXPO
%token <obj_t> fNORM
%token <obj_t> fUNIF
%token <obj_t> fWEIB
%token <obj_t> fLOGN
%token <obj_t> fGAMM
%token <obj_t> fERLA
%token <obj_t> fTRIA
%token <obj_t> fBETA
%token <obj_t> fDISC

// simulation infos
%token <obj_t> fTNOW
%token <obj_t> fTFIN
%token <obj_t> fMAXREP
%token <obj_t> fNUMREP
%token <obj_t> fIDENT
%token <obj_t> simulEntitiesWIP

// algoritmic functions
%token <obj_t> cIF
%token <obj_t> cELSE
%token <obj_t> cFOR
%token <obj_t> cTO
%token <obj_t> cDO

// kernel elements
%token <obj_t> ATRIB
%token <obj_t> CSTAT
%token <obj_t> COUNTER
%token <obj_t> SIMRESP
%token <obj_t> SIMCTRL

// kernel elements' functions
%token <obj_t> fTAVG
%token <obj_t> fCOUNT

// not found, wrong, illegal
%token <obj_t> ILLEGAL     /* illegal token */

/****begin_Tokens_plugins****/

	/**begin_Tokens:Resource**/
	%token <obj_t> RESOURCE
	%token <obj_t> fNR
	%token <obj_t> fMR
	%token <obj_t> fIRF
	%token <obj_t> fRESSEIZES
	%token <obj_t> fSTATE
	%token <obj_t> fSETSUM
	%token <obj_t> fRESUTIL
	/**end_Tokens:Resource**/

	/**begin_Tokens:Queue**/
	%token <obj_t> QUEUE
	%token <obj_t> fNQ
	%token <obj_t> fFIRSTINQ
	%token <obj_t> fLASTINQ
	%token <obj_t> fSAQUE
	%token <obj_t> fAQUE
	%token <obj_t> fENTATRANK
	/**end_Tokens:Queue**/

	/**begin_Tokens:Set**/
	%token <obj_t> SET
	%token <obj_t> fNUMSET
	/**end_Tokens:Set**/

	/**begin_Tokens:Variable**/
	%token <obj_t> VARI
	/**end_Tokens:Variable**/

	/**begin_Tokens:Formula**/
	%token <obj_t> FORM
	/**end_Tokens:Formula**/

	/**begin_Tokens:EntityGroup**/
	%token <obj_t> fNUMGR
	%token <obj_t> fATRGR
	/**end_Tokens:EntityGroup**/

/****end_Tokens_plugins****/

%token LPAREN "("
%token RPAREN ")"
%token LBRACKET "["
%token RBRACKET "]"
%token PLUS "+"
%token MINUS "-"
%token STAR "*"
%token POWER "^"
%token SLASH "/"
%token LESS "<"
%token GREATER ">"
%token ASSIGN "="
%token COMMA ","
%token END 0 "end of file" //need to declare, as bison doesnt in especific situation

%type <obj_t> input
%type <obj_t> expression
%type <obj_t> primary
%type <obj_t> unary
%type <obj_t> power
%type <obj_t> multiplicative
%type <obj_t> additive
%type <obj_t> relational
%type <obj_t> logicalNot
%type <obj_t> logicalAnd
%type <obj_t> logicalXor
%type <obj_t> logicalOr
%type <obj_t> command
%type <obj_t> commandIF
%type <obj_t> commandFOR
%type <obj_t> function
%type <obj_t> number
%type <obj_t> attribute
%type <obj_t> simulationResponse
%type <obj_t> simulationControl
%type <obj_t> assigment
%type <obj_t> kernelFunction
%type <obj_t> trigonFunction
%type <obj_t> mathFunction
%type <obj_t> probFunction
%type <obj_t> pluginFunction
%type <obj_t> userFunction
%type <obj_t> elementFunction
%type <std::vector<std::pair<double, double>>> listaparm
%type <obj_t> illegal
%type <std::string> indexList

/****begin_TypeObj_plugins****/

	/**begin_TypeObj::Variable**/
	%type <obj_t> variable
	/**end_TypeObj::Variable**/

	/**begin_TypeObj::Formula**/
	%type <obj_t> formula
	/**end_TypeObj::Formula**/

/****end_TypeObj_plugins****/

//%printer { yyoutput << $$; } <*>; //prints when something
%%

input: 
      expression    { if (!driver.isSyntaxOnly()) { driver.setResult($1.valor);} }
//    | error '\n'        { yyerrok; }
    ;

expression:
      assigment                        { if (!driver.isSyntaxOnly()) {$$ = $1;} }
    | command                          { if (!driver.isSyntaxOnly()) {$$ = $1;} }
    | logicalOr                        { if (!driver.isSyntaxOnly()) {$$ = $1;} }
    | illegal                           { if (!driver.isSyntaxOnly()) {$$.valor = -1;} }
    ;

logicalOr:
      logicalOr oOR logicalXor          { if (!driver.isSyntaxOnly()) { $$.valor = (int)$1.valor || (int)$3.valor; } }
    | logicalXor                        { if (!driver.isSyntaxOnly()) { $$ = $1; } }
    ;

logicalXor:
      logicalXor oXOR logicalAnd        { if (!driver.isSyntaxOnly()) { $$.valor = (!(int)$1.valor && (int)$3.valor) || ((int)$1.valor && !(int)$3.valor); } }
    | logicalAnd                        { if (!driver.isSyntaxOnly()) { $$ = $1; } }
    ;

logicalAnd:
      logicalAnd oAND logicalNot        { if (!driver.isSyntaxOnly()) { $$.valor = (int)$1.valor && (int)$3.valor; } }
    | logicalAnd oNAND logicalNot       { if (!driver.isSyntaxOnly()) { $$.valor = !((int)$1.valor && (int)$3.valor); } }
    | logicalNot                        { if (!driver.isSyntaxOnly()) { $$ = $1; } }
    ;

logicalNot:
      oNOT logicalNot                   { if (!driver.isSyntaxOnly()) { $$.valor = !(int)$2.valor; } }
    | relational                        { if (!driver.isSyntaxOnly()) { $$ = $1; } }
    ;

relational:
      relational LESS additive          { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor < $3.valor ? 1 : 0; } }
    | relational GREATER additive       { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor > $3.valor ? 1 : 0; } }
    | relational oLE additive           { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor <= $3.valor ? 1 : 0; } }
    | relational oGE additive           { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor >= $3.valor ? 1 : 0; } }
    | relational oEQ additive           { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor == $3.valor ? 1 : 0; } }
    | relational oNE additive           { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor != $3.valor ? 1 : 0; } }
    | additive                          { if (!driver.isSyntaxOnly()) { $$ = $1; } }
    ;

additive:
      additive PLUS multiplicative      { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor + $3.valor; } }
    | additive MINUS multiplicative     { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor - $3.valor; } }
    | multiplicative                    { if (!driver.isSyntaxOnly()) { $$ = $1; } }
    ;

multiplicative:
      multiplicative STAR power         { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor * $3.valor; } }
    | multiplicative SLASH power        { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor / $3.valor; } }
    | power                             { if (!driver.isSyntaxOnly()) { $$ = $1; } }
    ;

power:
      unary POWER power                 { if (!driver.isSyntaxOnly()) { $$.valor = pow($1.valor, $3.valor); } }
    | unary                             { if (!driver.isSyntaxOnly()) { $$ = $1; } }
    ;

unary:
      MINUS unary                        { if (!driver.isSyntaxOnly()) { $$.valor = -$2.valor; } }
    | PLUS unary                         { if (!driver.isSyntaxOnly()) { $$.valor = +$2.valor; } }
    | primary                            { if (!driver.isSyntaxOnly()) { $$ = $1; } }
    ;

primary:
      number                             { if (!driver.isSyntaxOnly()) {$$ = $1;} }
    | function                           { if (!driver.isSyntaxOnly()) {$$ = $1;} }
    | LPAREN expression RPAREN           { if (!driver.isSyntaxOnly()) {$$ = $2;} }
    | attribute                          { if (!driver.isSyntaxOnly()) {$$ = $1;} }
    | simulationResponse                 { if (!driver.isSyntaxOnly()) {$$ = $1;} }
    | simulationControl                  { if (!driver.isSyntaxOnly()) {$$ = $1;} }

/****begin_Expression_plugins****/

	/**begin_Expression:Variable**/
	| variable                            { if (!driver.isSyntaxOnly()) {$$ = $1;} }
	/**end_Expression:Variable**/

	/**begin_Expression:Formula**/
	| formula                             { if (!driver.isSyntaxOnly()) {$$ = $1;} }
	/**end_Expression:Formula**/

/****end_Expression_plugins****/
    ;

number:
      NUMD                               { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor;} }
    | NUMH                               { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor;} }
    ;

command:
      commandIF	    { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor; } }
    | commandFOR    { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor; } }
    ;

commandIF:
      cIF "(" expression "," expression "," expression ")" { if (!driver.isSyntaxOnly()) { $$.valor = $3.valor != 0 ? $5.valor : $7.valor; } }
    | cIF "(" expression "," expression ")"                 { if (!driver.isSyntaxOnly()) { $$.valor = $3.valor != 0 ? $5.valor : 0; } }
    ;

// \todo: check for function/need, for now will let cout (these should be commands for program, not expression
commandFOR: 
     cFOR variable "=" expression cTO expression cDO assigment  { if (!driver.isSyntaxOnly()) {$$.valor = 0; } }
    | cFOR attribute "=" expression cTO expression cDO assigment  { if (!driver.isSyntaxOnly()) {$$.valor = 0; } }
    ;

function: 
     mathFunction        { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor; } }
    | trigonFunction     { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor; } }
    | probFunction       { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor; } }
    | kernelFunction     { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor; } }
    | elementFunction    { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor; } }
    | pluginFunction     { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor; } }
    | userFunction       { if (!driver.isSyntaxOnly()) { $$.valor = $1.valor; } }
    ;

kernelFunction:
      fTNOW      { if (!driver.isSyntaxOnly()) { $$.valor = driver.getModel()->getSimulation()->getSimulatedTime();} }
    | fTFIN      { if (!driver.isSyntaxOnly()) { $$.valor = driver.getModel()->getSimulation()->getReplicationLength();} }
    | fMAXREP    { if (!driver.isSyntaxOnly()) { $$.valor = driver.getModel()->getSimulation()->getNumberOfReplications();} }
    | fNUMREP    { if (!driver.isSyntaxOnly()) { $$.valor = driver.getModel()->getSimulation()->getCurrentReplicationNumber();} }
    | fIDENT     { if (!driver.isSyntaxOnly()) { $$.valor = driver.getModel()->getSimulation()->getCurrentEvent()->getEntity()->getId();} }
	| simulEntitiesWIP  { if (!driver.isSyntaxOnly()) { $$.valor = driver.getModel()->getDataManager()->getNumberOfDataDefinitions(Util::TypeOf<Entity>());} }
	;

elementFunction:
    //| CSTAT		 { $$.valor = 0; }
      fTAVG  "(" CSTAT ")"     { if (!driver.isSyntaxOnly()) {
                    StatisticsCollector* cstat = ((StatisticsCollector*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<StatisticsCollector>(), $3.id)));
                    double value = cstat->getStatistics()->average();
                    $$.valor = value; } }
	| fCOUNT "(" COUNTER ")" { if (!driver.isSyntaxOnly()) {
					Counter* counter = ((Counter*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Counter>(), $3.id)));
                    double value = counter->getCountValue();
                    $$.valor = value; } }
   ;

trigonFunction:
      fSIN   "(" expression ")"   { if (!driver.isSyntaxOnly()) { $$.valor = sin($3.valor); } }
    | fCOS   "(" expression ")"   { if (!driver.isSyntaxOnly()) { $$.valor = cos($3.valor); } }
    ;

mathFunction:
      fROUND "(" expression ")"		{ if (!driver.isSyntaxOnly()) { $$.valor = round($3.valor);} }
    | fFRAC  "(" expression ")"		{ if (!driver.isSyntaxOnly()) { $$.valor = $3.valor - (int) $3.valor;} }
    | fTRUNC "(" expression ")"		{ if (!driver.isSyntaxOnly()) { $$.valor = trunc($3.valor);} }
    | fEXP "(" expression ")"	    { if (!driver.isSyntaxOnly()) { $$.valor = exp($3.valor);} }
    | fSQRT "(" expression ")"	    { if (!driver.isSyntaxOnly()) { $$.valor = sqrt($3.valor);} }
    | fLOG "(" expression ")"	    { if (!driver.isSyntaxOnly()) { $$.valor = log10($3.valor);} }
    | fLN "(" expression ")"	    { if (!driver.isSyntaxOnly()) { $$.valor = log($3.valor);} }
    | fMOD   "(" expression "," expression ")" { if (!driver.isSyntaxOnly()) { $$.valor = (int) $3.valor % (int) $5.valor; } }
    | mathMIN "(" expression "," expression ")" { if (!driver.isSyntaxOnly()) { $$.valor = std::min($3.valor, $5.valor); } }
    | mathMAX "(" expression "," expression ")" { if (!driver.isSyntaxOnly()) { $$.valor = std::max($3.valor, $5.valor); } }
    ;

probFunction:
	  fRND1					     { if (!driver.isSyntaxOnly()) {
		try { $$.valor = driver.getSampler()->sampleUniform(0.0,1.0); }
		catch (const std::exception& e) {
			std::string msg = buildProbError("rnd", e.what());
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (const std::string& e) {
			std::string msg = buildProbError("rnd", e);
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (...) {
			std::string msg = "Error evaluating rnd: unknown error";
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		}
	} }
	| fEXPO  "(" expression ")"  { if (!driver.isSyntaxOnly()) {
		try { $$.valor = driver.getSampler()->sampleExponential($3.valor); }
		catch (const std::exception& e) {
			std::string msg = buildProbError("expo", e.what());
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (const std::string& e) {
			std::string msg = buildProbError("expo", e);
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (...) {
			std::string msg = "Error evaluating expo: unknown error";
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		}
	} }
	| fNORM  "(" expression "," expression ")"  { if (!driver.isSyntaxOnly()) {
		try { $$.valor = driver.getSampler()->sampleNormal($3.valor,$5.valor); }
		catch (const std::exception& e) {
			std::string msg = buildProbError("norm", e.what());
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (const std::string& e) {
			std::string msg = buildProbError("norm", e);
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (...) {
			std::string msg = "Error evaluating norm: unknown error";
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		}
	} }
	| fUNIF  "(" expression "," expression ")"  { if (!driver.isSyntaxOnly()) {
		try { $$.valor = driver.getSampler()->sampleUniform($3.valor,$5.valor); }
		catch (const std::exception& e) {
			std::string msg = buildProbError("unif", e.what());
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (const std::string& e) {
			std::string msg = buildProbError("unif", e);
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (...) {
			std::string msg = "Error evaluating unif: unknown error";
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		}
	} }
	| fWEIB  "(" expression "," expression ")"  { if (!driver.isSyntaxOnly()) {
		try { $$.valor = driver.getSampler()->sampleWeibull($3.valor,$5.valor); }
		catch (const std::exception& e) {
			std::string msg = buildProbError("weib", e.what());
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (const std::string& e) {
			std::string msg = buildProbError("weib", e);
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (...) {
			std::string msg = "Error evaluating weib: unknown error";
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		}
	} }
	| fLOGN  "(" expression "," expression ")"  { if (!driver.isSyntaxOnly()) {
		try { $$.valor = driver.getSampler()->sampleLogNormal($3.valor,$5.valor); }
		catch (const std::exception& e) {
			std::string msg = buildProbError("logn", e.what());
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (const std::string& e) {
			std::string msg = buildProbError("logn", e);
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (...) {
			std::string msg = "Error evaluating logn: unknown error";
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		}
	} }
	| fGAMM  "(" expression "," expression ")"  { if (!driver.isSyntaxOnly()) {
		try { $$.valor = driver.getSampler()->sampleGamma($3.valor,$5.valor); }
		catch (const std::exception& e) {
			std::string msg = buildProbError("gamm", e.what());
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (const std::string& e) {
			std::string msg = buildProbError("gamm", e);
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (...) {
			std::string msg = "Error evaluating gamm: unknown error";
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		}
	} }
	| fERLA  "(" expression "," expression ")"  { if (!driver.isSyntaxOnly()) {
		try { $$.valor = driver.getSampler()->sampleErlang($3.valor,$5.valor); }
		catch (const std::exception& e) {
			std::string msg = buildProbError("erla", e.what());
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (const std::string& e) {
			std::string msg = buildProbError("erla", e);
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (...) {
			std::string msg = "Error evaluating erla: unknown error";
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		}
	} }
	| fTRIA  "(" expression "," expression "," expression ")"   { if (!driver.isSyntaxOnly()) {
		try { $$.valor = driver.getSampler()->sampleTriangular($3.valor,$5.valor,$7.valor); }
		catch (const std::exception& e) {
			std::string msg = buildProbError("tria", e.what());
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (const std::string& e) {
			std::string msg = buildProbError("tria", e);
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (...) {
			std::string msg = "Error evaluating tria: unknown error";
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		}
	} }
	| fBETA  "(" expression "," expression "," expression "," expression ")"  { if (!driver.isSyntaxOnly()) {
		try { $$.valor = driver.getSampler()->sampleBeta($3.valor,$5.valor,$7.valor,$9.valor); }
		catch (const std::exception& e) {
			std::string msg = buildProbError("beta", e.what());
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (const std::string& e) {
			std::string msg = buildProbError("beta", e);
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (...) {
			std::string msg = "Error evaluating beta: unknown error";
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		}
	} }
	| fDISC  "(" listaparm ")"                  { if (!driver.isSyntaxOnly()) {
		try {
			std::vector<double> probabilities;
			std::vector<double> values;
			probabilities.reserve($3.size());
			values.reserve($3.size());
			double previous = 0.0;
			for (const auto& [cumulative, value] : $3) {
				if (!std::isfinite(cumulative) || !std::isfinite(value) ||
					cumulative < 0.0 || cumulative > 1.0 || cumulative < previous) {
					throw std::invalid_argument("expected finite values and nondecreasing cumulative probabilities in [0,1]");
				}
				probabilities.push_back(cumulative - previous);
				values.push_back(value);
				previous = cumulative;
			}
			// Accept rounding of the final cumulative probability within 1e-12.
			if (probabilities.empty() || 1.0 - previous > 1e-12) {
				throw std::invalid_argument("final cumulative probability must equal 1");
			}
			probabilities.back() += 1.0 - previous;
			$$.valor = driver.getSampler()->sampleDiscrete(probabilities.data(), values.data(), static_cast<int>(values.size()));
		} catch (const std::exception& e) {
			std::string msg = buildProbError("disc", e.what());
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		} catch (const std::string& e) {
			std::string msg = buildProbError("disc", e);
			failProbFunction(driver, msg);
			if (driver.getThrowsException()) throw std::string(msg);
			YYERROR;
		}
	} }
    ;


//Maybe user defined functions, check if continues on the parser, for now returns the value of expression
userFunction: 
      "USER" "(" expression ")"         { if (!driver.isSyntaxOnly()) { $$.valor = $3.valor; } }
    ;

listaparm: 
	  listaparm "," expression "," expression    { if (!driver.isSyntaxOnly()) { $$ = std::move($1); $$.emplace_back($3.valor, $5.valor); } }
	| expression "," expression                  { if (!driver.isSyntaxOnly()) { $$.emplace_back($1.valor, $3.valor); } }
    ;

indexList:
      expression                                  { if (!driver.isSyntaxOnly()) { $$ = parserIndexPart($1.valor); } }
    | indexList COMMA expression                  { if (!driver.isSyntaxOnly()) { $$ = appendParserIndex($1, $3.valor); } }
    ;

//If illegal token, verifies if throws exception or set error message
illegal: 
	ILLEGAL           { if (!driver.isSyntaxOnly()) {
		driver.setResult(-1);
		std::string lexema = $1.tipo;
		bool hasLexema = !lexema.empty();
		std::string literalMsg = hasLexema ? std::string("Literal nao encontrado: \"") + lexema + "\"" : std::string("Literal nao encontrado");
		std::string caracterMsg = hasLexema ? std::string("Caracter invalido encontrado: \"") + lexema + "\"" : std::string("Caracter invalido encontrado");
		if(driver.getThrowsException()){
			if($1.valor == 0){
			  throw literalMsg;
			}else if($1.valor == 1){
			  throw caracterMsg;
			}
		} else {
			if($1.valor == 0){
			  driver.setErrorMessage(literalMsg);
			}else if($1.valor == 1){
				driver.setErrorMessage(caracterMsg);
			}
		}
	} }
	;


// 20181003  ATRIB now returns the attribute ID not the attribute value anymore. So, now get the attribute value for the current entity
	attribute:
	ATRIB      { if (!driver.isSyntaxOnly()) {  
		double attributeValue = 0.0;
		//std::cout << "Tentando..." << std::endl;
		if (driver.getModel()->getSimulation()->getCurrentEvent() != nullptr) {
			// it could crach because there may be no current entity, if the parse is running before simulation and therefore there is no CurrentEntity
			attributeValue = driver.getModel()->getSimulation()->getCurrentEvent()->getEntity()->getAttributeValue($1.id);
		}
		//std::cout << "Passei" << std::endl;
		$$.valor = attributeValue;
		$$.isReference = true;
		$$.isAttributeReference = true;
	} }
	| ATRIB LBRACKET indexList RBRACKET  { if (!driver.isSyntaxOnly()) {
		double attributeValue = 0.0;
		if (driver.getModel()->getSimulation()->getCurrentEvent() != nullptr) {
			// it could crach because there may be no current entity, if the parse is running before simulation and therefore there is no CurrentEntity
			attributeValue = driver.getModel()->getSimulation()->getCurrentEvent()->getEntity()->getAttributeValue($1.id, $3);
		}
		$$.valor = attributeValue;
		$$.isReference = false;
		$$.isAttributeReference = true;
	} }
	;

simulationResponse:
	SIMRESP    { if (!driver.isSyntaxOnly()) {
		$$.valor = driver.getSimulationResponseValueAsDouble($1.tipo);
	} }
	;

simulationControl:
	SIMCTRL    { if (!driver.isSyntaxOnly()) {
		$$.valor = driver.getSimulationControlValueAsDouble($1.tipo);
	} }
	;

/****begin_ExpressionProdution_plugins****/

	/**begin_ExpressionProdution:Variable**/
	variable    : VARI  { if (!driver.isSyntaxOnly()) {
					$$.valor = ((Variable*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), $1.id)))->getValue();
					$$.isReference = true;
					$$.isAttributeReference = false;
				} } 
				| VARI LBRACKET indexList RBRACKET	    { if (!driver.isSyntaxOnly()) {
					$$.valor = ((Variable*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), $1.id)))->getValue($3);
					$$.isReference = false;
					$$.isAttributeReference = false;
				} }
				;
	/**end_ExpressionProdution:Variable**/

	/**begin_ExpressionProdution:Formula**/
	// \todo: THERE IS A SERIOUS PROBLEM WITH FORMULA: TO EVALUATE THE FORMULA EXPRESSION, PARSER IS REINVOKED, AND THEN IT CRASHES (NO REENTRACE?)
	formula     : FORM	    { if (!driver.isSyntaxOnly()) { 
					std::string index = "";
					Formula* formula = dynamic_cast<Formula*>(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Formula>(), $1.id));
					std::string expression = formula->getExpression(index);
					//std::cout << "Formula["<< index <<"]="<< expression << std::endl;
					double value = 0.0; //@TODO: Can't parse the epression!  //formula->getValue(index);
					$$.valor = value;} }
				| FORM LBRACKET expression RBRACKET { if (!driver.isSyntaxOnly()) {
					std::string index = std::to_string(static_cast<unsigned int>($3.valor));
					Formula* formula = dynamic_cast<Formula*>(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Formula>(), $1.id));
					std::string expression = formula->getExpression(index);
					//std::cout << "Formula["<< index <<"]="<< expression << std::endl;
					double value = 0.0; //@TODO: Can't parse the epression!  //formula->getValue(index);
					$$.valor = value;} }
				| FORM LBRACKET expression "," expression RBRACKET { if (!driver.isSyntaxOnly()) {
					std::string index = std::to_string(static_cast<unsigned int>($3.valor)) +","+std::to_string(static_cast<unsigned int>($5.valor));
					Formula* formula = dynamic_cast<Formula*>(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Formula>(), $1.id));
					std::string expression = formula->getExpression(index);
					//std::cout << "Formula["<< index <<"]="<< expression << std::endl;
					double value = 0.0; //@TODO: Can't parse the epression!  //formula->getValue(index);
					$$.valor = value;} }
				| FORM LBRACKET expression "," expression "," expression RBRACKET { if (!driver.isSyntaxOnly()) {
					std::string index = std::to_string(static_cast<unsigned int>($3.valor)) +","+std::to_string(static_cast<unsigned int>($5.valor))+","+std::to_string(static_cast<unsigned int>($7.valor));
					Formula* formula = dynamic_cast<Formula*>(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Formula>(), $1.id));
					std::string expression = formula->getExpression(index);
					//std::cout << "Formula["<< index <<"]="<< expression << std::endl;
					double value = 0.0; //@TODO: Can't parse the epression!  //formula->getValue(index);
					$$.valor = value;} }
				;
	/**end_ExpressionProdution:Formula**/
	/****end_ExpressionProdution_plugins****/

	//Check if want to set the attribute or variable with expression or just return the expression value, for now just returns expression value
	assigment  : ATRIB ASSIGN expression    { if (!driver.isSyntaxOnly()) { 
					// @TODO: getCurrentEvent()->getEntity() may be nullptr if simulation hasn't started yet
					if ($3.isReference && $3.isAttributeReference) {
						copyAttributeStore(driver, $1, $3);
					} else {
						driver.getModel()->getSimulation()->getCurrentEvent()->getEntity()->setAttributeValue($1.id, $3.valor);
					}
					$$.valor = $3.valor; } }
				| ATRIB LBRACKET indexList RBRACKET ASSIGN expression    { if (!driver.isSyntaxOnly()) {
					driver.getModel()->getSimulation()->getCurrentEvent()->getEntity()->setAttributeValue($1.id, $6.valor, $3);
					$$.valor = $6.valor; } }
	/****begin_Assignment_plugins****/
	/**begin_Assignment:Variable**/
				| VARI ASSIGN expression        { if (!driver.isSyntaxOnly()) {
					if ($3.isReference && !$3.isAttributeReference) {
						copyVariableStore(driver, $1, $3);
					} else {
						((Variable*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), $1.id)))->setValue($3.valor);
					}
					$$.valor = $3.valor; 
					} }
				| VARI LBRACKET indexList RBRACKET ASSIGN expression    { if (!driver.isSyntaxOnly()) {
					((Variable*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Variable>(), $1.id)))->setValue($6.valor, $3);
					$$.valor = $6.valor; } }
	/**end_Assignment:Variable**/

/****end_Assignment_plugins****/
            ;


pluginFunction  : 
      CTEZERO                                        { if (!driver.isSyntaxOnly()) { $$.valor = 0; } }
/**begin_FunctionProdution_plugins**/
/**begin_FunctionProdution:Queue**/
    | fNQ       "(" QUEUE ")"	    { if (!driver.isSyntaxOnly()) {   //std::cout << "Queue ID: " << $3.id << ", Size: " << ((Queue*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), $3.id)))->size() << std::endl; 
                                        $$.valor = ((Queue*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), $3.id)))->size();} }
    | fLASTINQ  "(" QUEUE ")"       { if (!driver.isSyntaxOnly()) {/*For now does nothing because need acces to list of QUEUE, or at least the last element*/ } }
    | fFIRSTINQ "(" QUEUE ")"       { if (!driver.isSyntaxOnly()) { 
                if (((Queue*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), $3.id)))->size() > 0){
                    //id da 1a entidade da fila, talvez pegar nome
                    $$.valor = ((Queue*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), $3.id)))->first()->getEntity()->getId();
                }else{
                    $$.valor = 0;
                } } }
    | fSAQUE "(" QUEUE "," ATRIB ")"   { if (!driver.isSyntaxOnly()) {   
                //Util::identification queueID = $3.id;
                Util::identification attrID = $5.id;
                double sum = ((Queue*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), $3.id)))->sumAttributesFromWaiting(attrID);
                $$.valor = sum; } }
    | fAQUE "(" QUEUE "," NUMD "," ATRIB ")" { if (!driver.isSyntaxOnly()) {
                //Util::identification queueID = $3.id;
                Util::identification attrID = $7.id;
                double value = ((Queue*)(driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Queue>(), $3.id)))->getAttributeFromWaitingRank($5.valor-1, attrID); // rank starts on 0 in genesys
                $$.valor = value; } }
/**end_FunctionProdution:Queue**/

/**begin_FunctionProdution:Resource**/
    | fMR        "(" RESOURCE ")"	{ if (!driver.isSyntaxOnly()) { $$.valor = ((Resource*)driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Resource>(), $3.id))->getCapacity();} }
    | fNR        "(" RESOURCE ")"        { if (!driver.isSyntaxOnly()) { $$.valor = ((Resource*)driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Resource>(), $3.id))->getNumberBusy();} }
    | fRESSEIZES "(" RESOURCE ")"        { if (!driver.isSyntaxOnly()) { /*\TODO: For now does nothing because needs get Seizes, check with teacher*/} }
    | fSTATE     "(" RESOURCE ")"        { if (!driver.isSyntaxOnly()) {  $$.valor = static_cast<int>(((Resource*)driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Resource>(), $3.id))->getResourceState()); } }
    | fIRF       "(" RESOURCE ")"        { if (!driver.isSyntaxOnly()) { $$.valor = ((Resource*)driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Resource>(), $3.id))->getResourceState() == Resource::ResourceState::FAILED ? 1 : 0; } }
    | fSETSUM    "(" SET ")"  { if (!driver.isSyntaxOnly()) {
                unsigned int count=0;
                Resource* res;
                List<ModelDataDefinition*>* setList = ((Set*)driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Set>(),$3.id))->getElementSet(); 
                for (std::list<ModelDataDefinition*>::iterator it = setList->list()->begin(); it!=setList->list()->end(); it++) {
                    res = dynamic_cast<Resource*>(*it);
                    if (res != nullptr) {
                        if (res->getResourceState()==Resource::ResourceState::BUSY) {
                            count++;
                        }
                    }
                }
                $$.valor = count; } }
/**end_FunctionProdution:Resource**/

/**begin_FunctionProdution:Set**/
    | fNUMSET    "(" SET ")"	{ if (!driver.isSyntaxOnly()) { $$.valor = ((Set*)driver.getModel()->getDataManager()->getDataDefinition(Util::TypeOf<Set>(),$3.id))->getElementSet()->size(); } }

/**end_FunctionProdution:Set**/
/****end_FunctionProdution_plugins****/
    ;


%%
void
yy::genesyspp_parser::error (const location_type& l,
                          const std::string& m)
{
  driver.error (l, m);
}
