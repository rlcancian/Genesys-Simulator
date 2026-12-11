/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   GenesysTerminalAppApp.h
 * Author: rafael.luiz.cancian
 *
 * Created on 23 de Maio de 2019, 13:02
 */

#ifndef GENESYSSHELL_H
#define GENESYSSHELL_H

#include "../BaseGenesysTerminalApplication.h"
#include "kernel/simulator/SimulatorFacade.h"
#include "kernel/simulator/Simulator.h"
#include "kernel/util/List.h"
#include "kernel/util/Util.h"
#include <memory>
#include <regex>
#include <fstream>
#include <assert.h>

class GenesysShell : public BaseGenesysTerminalApplication {
private:
	typedef std::function<void() > ExecuterMember;

	template<typename Class>
	ExecuterMember DefineExecuterMember(Class * object, void (Class::*function)()) {
		return std::bind(function, object); //, std::placeholders::_1
	}

	class ShellCommand {
	public:

		ShellCommand(std::string shortname, std::string longname, std::string parameters, std::string descrition, ExecuterMember executer) {
			this->descrition = descrition;
			this->longname = longname;
			this->parameters = parameters;
			this->shortname = shortname;
			this->executer = executer;
		}
		std::string shortname;
		std::string longname;
		std::string parameters;
		std::string descrition;
		ExecuterMember executer;
	};
public:
	GenesysShell();
	GenesysShell(const GenesysShell& orig);
	virtual ~GenesysShell() = default;
public:
	virtual int main(int argc, char** argv) override;
	std::string getVersionName() const { return _versionName; }
	unsigned int getVersionNumber() const { return _versionNumber; }
public: // commands
	void cmdScript();
	void cmdExecuteScript();
	void cmdHelp();
	void cmdQuit();
	void cmdBash();
	void cmdFacade();
	void cmdLicence();
	void cmdInfo();
	void cmdSim();
	void cmdData();
	void cmdComponent();
	void cmdExperiment();
	void cmdParser();
	void cmdTraceLevel();
	void cmdPlugin();
	//void cmdPluginInfo();
	//void cmdPluginAdd();
	//void cmdPluginRemove();
	void cmdSimulation();
	//void cmdSimulationStep();
	//void cmdSimulationStop();
	//void cmdSimulationInfo();
	void cmdReplication();
	//void cmdShowReport();
	void cmdModel();
	//void cmdModelClose();
	void cmdModelLoad();
	//void cmdModelCheck();
	void cmdModelSave();
	//void cmdModelShow();
	//void cmdModelSetInfos();
private:
	void defineCommands();
	void run(GenesysKernel::List<std::string>* arguments);
	void Trace(std::string message);
	//void tryExecuteCommand(std::string inputText, const char* shortPrefix, const char* longPrefix, std::string separator);
	void tryExecuteCommand(std::string inputText);
	std::vector<std::string> split(std::string text, std::string separatorRegex);
	std::string joinArguments(std::size_t firstArgumentIndex = 1) const;
	std::string lowercase(std::string text) const;
	bool requireCurrentModel(const std::string& actionDescription);
	bool parseUnsigned(const std::string& text, unsigned int& value) const;
	bool parseInt(const std::string& text, int& value) const;
	bool parseDouble(const std::string& text, double& value) const;
	bool parseBool(const std::string& text, bool& value) const;
	bool parseTraceLevel(const std::string& text, GenesysKernel::TraceManager::Level& level) const;
	bool parseTimeUnit(const std::string& text, GenesysKernel::Util::TimeUnit& timeUnit) const;
private:
	const std::string _versionName = "inaiera";
	const unsigned int _versionNumber = 261115;
	std::unique_ptr<Simulator> simulator;
	GenesysKernel::SimulatorFacade facade;
	Model* model = nullptr;
	std::vector<std::string> *_typedWords = new std::vector<std::string>();
	std::vector<std::string> *_history = new std::vector<std::string>();
	GenesysKernel::List<ShellCommand*>* _commands = new GenesysKernel::List<ShellCommand*>();
	std::string _prompt = "$genesys> ";
	bool _exitRequested = false;
};
#endif /* GENESYSSHELL_H */
