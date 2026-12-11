#include <string>
#include <algorithm>
#include <exception>
#include <cerrno>
#include <cstdlib>
#include "Genesys++-driver.h"
//#include "../Traits.h"

using namespace GenesysKernel;

namespace {
// Deep-copy the referred-data registry so copied drivers do not share list ownership.
std::map<std::string, std::list<std::string>*>* cloneReferedDataElements(const std::map<std::string, std::list<std::string>*>* source) {
	auto* cloned = new std::map<std::string, std::list<std::string>*>();
	if (source == nullptr) {
		return cloned;
	}
	for (const auto& entry : *source) {
		cloned->insert({entry.first, entry.second != nullptr ? new std::list<std::string>(*entry.second) : nullptr});
	}
	return cloned;
}
}

genesyspp_driver::genesyspp_driver() {}

genesyspp_driver::genesyspp_driver(/*GenesysKernel::*/Model* model, Sampler_if* sampler, bool throws) {
	_model = model;
	_sampler = sampler;
	throwsException = throws;
}

// Release all dynamically allocated lists and the registry map owned by this driver.
genesyspp_driver::~genesyspp_driver() {
	clearReferedDataElements();
	delete _referedDataElements;
	_referedDataElements = nullptr;
}

// Copy constructor performs a deep copy of referred-data lists to avoid shared ownership.
genesyspp_driver::genesyspp_driver(const genesyspp_driver& other)
	: _model(other._model),
	  _sampler(other._sampler),
	  _referedDataElements(cloneReferedDataElements(other._referedDataElements)),
	  _isRegisterReferedDataElements(other._isRegisterReferedDataElements),
	  result(other.result),
	  file(other.file),
	  str_to_parse(other.str_to_parse),
	  throwsException(other.throwsException),
	  errorMessage(other.errorMessage),
	  _syntaxOnly(other._syntaxOnly),
	  _syntaxUnresolvedIdentifiers(other._syntaxUnresolvedIdentifiers),
	  _syntaxInvalidCharacters(other._syntaxInvalidCharacters) {}

// Copy assignment replaces local registry with a deep-copied registry from the source driver.
genesyspp_driver& genesyspp_driver::operator=(const genesyspp_driver& other) {
	if (this == &other) {
		return *this;
	}
	auto* newReferedDataElements = cloneReferedDataElements(other._referedDataElements);
	clearReferedDataElements();
	delete _referedDataElements;
	_model = other._model;
	_sampler = other._sampler;
	_referedDataElements = newReferedDataElements;
	_isRegisterReferedDataElements = other._isRegisterReferedDataElements;
	result = other.result;
	file = other.file;
	str_to_parse = other.str_to_parse;
	throwsException = other.throwsException;
	errorMessage = other.errorMessage;
	_syntaxOnly = other._syntaxOnly;
	_syntaxUnresolvedIdentifiers = other._syntaxUnresolvedIdentifiers;
	_syntaxInvalidCharacters = other._syntaxInvalidCharacters;
	return *this;
}

// Move constructor transfers the registry pointer and leaves source in a valid empty state.
genesyspp_driver::genesyspp_driver(genesyspp_driver&& other) noexcept
	: _model(other._model),
	  _sampler(other._sampler),
	  _referedDataElements(other._referedDataElements),
	  _isRegisterReferedDataElements(other._isRegisterReferedDataElements),
	  result(other.result),
	  file(std::move(other.file)),
	  str_to_parse(std::move(other.str_to_parse)),
	  throwsException(other.throwsException),
	  errorMessage(std::move(other.errorMessage)),
	  _syntaxOnly(other._syntaxOnly),
	  _syntaxUnresolvedIdentifiers(std::move(other._syntaxUnresolvedIdentifiers)),
	  _syntaxInvalidCharacters(std::move(other._syntaxInvalidCharacters)) {
	other._model = nullptr;
	other._sampler = nullptr;
	other._referedDataElements = nullptr;
	other._isRegisterReferedDataElements = false;
	other.result = 0.0;
	other._syntaxOnly = false;
}

// Move assignment safely releases current resources before taking over source ownership.
genesyspp_driver& genesyspp_driver::operator=(genesyspp_driver&& other) noexcept {
	if (this == &other) {
		return *this;
	}
	clearReferedDataElements();
	delete _referedDataElements;
	_model = other._model;
	_sampler = other._sampler;
	_referedDataElements = other._referedDataElements;
	_isRegisterReferedDataElements = other._isRegisterReferedDataElements;
	result = other.result;
	file = std::move(other.file);
	str_to_parse = std::move(other.str_to_parse);
	throwsException = other.throwsException;
	errorMessage = std::move(other.errorMessage);
	_syntaxOnly = other._syntaxOnly;
	_syntaxUnresolvedIdentifiers = std::move(other._syntaxUnresolvedIdentifiers);
	_syntaxInvalidCharacters = std::move(other._syntaxInvalidCharacters);
	other._model = nullptr;
	other._sampler = nullptr;
	other._referedDataElements = nullptr;
	other._isRegisterReferedDataElements = false;
	other.result = 0.0;
	other._syntaxOnly = false;
	return *this;
}

/*
void genesyspp_driver::scan_begin_file() {
	// IMPLEMENTED IN LEXPARSER.LL
}

void genesyspp_driver::scan_end_file() {
	// IMPLEMENTED IN LEXPARSER.LL
}
 

void genesyspp_driver::scan_begin_str() {
	// // IMPLEMENTED IN LEXPARSER.LL
}

void genesyspp_driver::scan_end_str() {
	// IMPLEMENTED IN LEXPARSER.LL
}
 */
int genesyspp_driver::parse_file(const std::string &f) {
	result = 0;
	file = f;
	setErrorMessage("");
	scan_begin_file();
	yy::genesyspp_parser parser(*this);
	int res = -1;
	try {
		res = parser.parse();
	} catch (const std::string& e) {
		setErrorMessage(e);
		setResult(-1);
		scan_end_file();
		if (throwsException) {
			throw std::string(e);
		}
		return res;
	} catch (const std::exception& e) {
		const std::string message = e.what();
		setErrorMessage(message);
		setResult(-1);
		scan_end_file();
		if (throwsException) {
			throw std::string(message);
		}
		return res;
	} catch (...) {
		const std::string message = "Unknown parser error";
		setErrorMessage(message);
		setResult(-1);
		scan_end_file();
		if (throwsException) {
			throw std::string(message);
		}
		return res;
	}
	scan_end_file();
	return res;
}

int genesyspp_driver::parse_str(const std::string &str) {
	result = 0;
	str_to_parse = str;
	setErrorMessage("");
	scan_begin_str();
	yy::genesyspp_parser parser(*this);
	int res = -1;
	try {
		res = parser.parse();
	} catch (const std::string& e) {
		setErrorMessage(e);
		setResult(-1);
		scan_end_str();
		if (throwsException) {
			throw std::string(e);
		}
		return res;
	} catch (const std::exception& e) {
		const std::string message = e.what();
		setErrorMessage(message);
		setResult(-1);
		scan_end_str();
		if (throwsException) {
			throw std::string(message);
		}
		return res;
	} catch (...) {
		const std::string message = "Unknown parser error";
		setErrorMessage(message);
		setResult(-1);
		scan_end_str();
		if (throwsException) {
			throw std::string(message);
		}
		return res;
	}
	scan_end_str();
	return res;
}

// Keep expression validation separate from evaluation. A fresh driver can be
// used by a GUI without a sampler; semantic actions are suppressed by Bison.
ExpressionSyntaxValidation genesyspp_driver::validateSyntax(const std::string& expression,
                                                               bool registerReferences) {
	ExpressionSyntaxValidation validation;
	if (expression.find_first_not_of(" \t\r\n") == std::string::npos) {
		validation.errorMessage = "Empty expression";
		return validation;
	}

	const bool previousMode = _syntaxOnly;
	const bool previousThrows = throwsException;
	const bool previousRegisterReferences = _isRegisterReferedDataElements;
	_syntaxOnly = true;
	_isRegisterReferedDataElements = registerReferences;
	throwsException = false;
	_syntaxUnresolvedIdentifiers.clear();
	_syntaxInvalidCharacters.clear();

	int parseStatus = -1;
	try {
		parseStatus = parse_str(expression);
	} catch (...) {
		_syntaxOnly = previousMode;
		_isRegisterReferedDataElements = previousRegisterReferences;
		throwsException = previousThrows;
		throw;
	}

	validation.unresolvedIdentifiers = _syntaxUnresolvedIdentifiers;
	const std::string parserError = getErrorMessage();
	if (!_syntaxInvalidCharacters.empty()) {
		validation.errorMessage = "Invalid character: " + _syntaxInvalidCharacters.front();
	} else if (!validation.unresolvedIdentifiers.empty()) {
		validation.status = ExpressionSyntaxValidation::Status::UnresolvedIdentifiers;
		validation.errorMessage = "Unresolved identifier: " + validation.unresolvedIdentifiers.front();
		if (parseStatus != 0) {
			validation.errorMessage += "; syntax cannot be determined until identifiers are resolved";
		}
	} else if (parseStatus == 0 && parserError.empty()) {
		validation.status = ExpressionSyntaxValidation::Status::Valid;
	} else {
		validation.errorMessage = parserError.empty() ? "Invalid expression syntax" : parserError;
	}

	_syntaxOnly = previousMode;
	_isRegisterReferedDataElements = previousRegisterReferences;
	throwsException = previousThrows;
	return validation;
}

void genesyspp_driver::noteUnresolvedIdentifier(const std::string& identifier) {
	if (_syntaxOnly && std::find(_syntaxUnresolvedIdentifiers.begin(),
	                            _syntaxUnresolvedIdentifiers.end(), identifier) == _syntaxUnresolvedIdentifiers.end()) {
		_syntaxUnresolvedIdentifiers.push_back(identifier);
	}
}

void genesyspp_driver::noteInvalidCharacter(const std::string& character) {
	if (_syntaxOnly) {
		_syntaxInvalidCharacters.push_back(character);
	}
}

void genesyspp_driver::setResult(double value) {
	result = value;
}

double genesyspp_driver::getResult() {
	return result;
}

bool genesyspp_driver::getThrowsException() {
	return throwsException;
}

void genesyspp_driver::setThrowsException(bool throws) {
	throwsException = throws;
}

void genesyspp_driver::setErrorMessage(std::string message) {
	errorMessage = message;
}

std::string genesyspp_driver::getErrorMessage() {
	return errorMessage;
}

/*GenesysKernel::*/Model* genesyspp_driver::getModel() {
	return _model;
}

std::string genesyspp_driver::getFile() {
	return file;
}

void genesyspp_driver::setFile(std::string f) {
	file = f;
}

std::string genesyspp_driver::getStrToParse() {
	return str_to_parse;
}

void genesyspp_driver::setStrToParse(std::string str) {
	str_to_parse = str;
}

void genesyspp_driver::setSampler(Sampler_if* _sampler) {
	this->_sampler = _sampler;
}

Sampler_if* genesyspp_driver::getSampler() const {
	return _sampler;
}

void genesyspp_driver::setRegisterReferedDataElements(bool value) {
	_isRegisterReferedDataElements = value;
}

bool genesyspp_driver::getRegisterReferedDataElements() {
	return _isRegisterReferedDataElements;
}

std::map<std::string, std::list<std::string>*>* genesyspp_driver::getReferedDataElements() {
	return _referedDataElements;
}
void genesyspp_driver::clearReferedDataElements() {
	// Delete each allocated list before clearing the map to avoid leaking referred-name lists.
	if (_referedDataElements == nullptr) {
		return;
	}
	for (auto& entry : *_referedDataElements) {
		delete entry.second;
		entry.second = nullptr;
	}
	_referedDataElements->clear();
}

void genesyspp_driver::addRefered(std::pair<std::string,std::string> referedElement) { // pair<DataElementTypename, name>
	// Syntax-only probes normally stay side-effect free. Reference discovery is
	// the one explicit exception: it sets this flag on a private parser copy so
	// identifiers can be collected without evaluating expressions or sampling.
	if (_syntaxOnly && !_isRegisterReferedDataElements) {
		return;
	}
	if (_isRegisterReferedDataElements) {
		std::list<std::string> *listNamesRefered;
		if (_referedDataElements->find(referedElement.first) == _referedDataElements->end()) { // dataElemTyper never refered before
			_referedDataElements->insert({referedElement.first, new std::list<std::string>()});
		}
		auto it = _referedDataElements->find(referedElement.first);
		listNamesRefered = (*it).second;
		if (listNamesRefered==nullptr) {
			listNamesRefered = new std::list<std::string>();
			(*it).second = listNamesRefered;
		}
		for(std::string name: *listNamesRefered) {
			if (name==referedElement.second)
				return; // already exists. return and do not insert again
		}
		// not found. insert
		listNamesRefered->insert(listNamesRefered->end(), referedElement.second);
	}
	//_referedDataElements->insert(_referedDataElements->end(), referedElement);
}

void genesyspp_driver::error(const yy::location& l, const std::string& m) {
	//std::cout << "Location: "<<l.begin<<" - "<<l.end<<std::endl;
	std::string erro(m);
	erro.append(" from line "+ std::to_string(l.begin.line) + " column "+std::to_string(l.begin.column));
	erro.append(" to line "+std::to_string(l.end.line)+" column "+std::to_string(l.end.column));
	erro.append("\n");
	// Preserve existing runtime diagnostics; expose token locations only in the
	// non-executing syntax editor, where they help users repair expressions.
	setErrorMessage(_syntaxOnly ? erro : m);
	setResult(-1);
}

void
genesyspp_driver::error(const std::string& m) {
	setErrorMessage(m);
	setResult(-1);
}

GenesysKernel::SimulationResponse* genesyspp_driver::findSimulationResponse(const std::string& name) const {
	if (_model == nullptr || _model->getResponses() == nullptr || _model->getResponses()->list() == nullptr) {
		return nullptr;
	}
	for (GenesysKernel::SimulationResponse* response : *_model->getResponses()->list()) {
		if (response != nullptr && response->getName() == name) {
			return response;
		}
	}
	return nullptr;
}

GenesysKernel::SimulationControl* genesyspp_driver::findSimulationControl(const std::string& name) const {
	if (_model == nullptr || _model->getControls() == nullptr || _model->getControls()->list() == nullptr) {
		return nullptr;
	}
	for (GenesysKernel::SimulationControl* control : *_model->getControls()->list()) {
		if (control != nullptr && control->getName() == name) {
			return control;
		}
	}
	return nullptr;
}

double genesyspp_driver::getSimulationResponseValueAsDouble(const std::string& name) const {
	GenesysKernel::SimulationResponse* response = findSimulationResponse(name);
	if (response == nullptr) {
		return 0.0;
	}
	return stringToDoubleOrWarn("GenesysKernel::SimulationResponse", name, response->getValue());
}

double genesyspp_driver::getSimulationControlValueAsDouble(const std::string& name) const {
	GenesysKernel::SimulationControl* control = findSimulationControl(name);
	if (control == nullptr) {
		return 0.0;
	}
	return stringToDoubleOrWarn("GenesysKernel::SimulationControl", name, control->getValue());
}

double genesyspp_driver::stringToDoubleOrWarn(const std::string& sourceType, const std::string& symbolName, const std::string& valueText) const {
	char* endPtr = nullptr;
	errno = 0;
	const double converted = std::strtod(valueText.c_str(), &endPtr);
	const bool noDigitsFound = (endPtr == valueText.c_str());
	const bool hasTrailingChars = (endPtr != nullptr && *endPtr != '\0');
	const bool outOfRange = (errno == ERANGE);
	if (!noDigitsFound && !hasTrailingChars && !outOfRange) {
		return converted;
	}
	traceWarning(sourceType + " \"" + symbolName + "\" has non-numeric value \"" + valueText + "\"; assuming 0.0");
	return 0.0;
}

void genesyspp_driver::traceWarning(const std::string& message) const {
	if (_model != nullptr && _model->getTracer() != nullptr) {
		_model->getTracer()->trace(TraceManager::Level::L4_warning, message);
	}
}
