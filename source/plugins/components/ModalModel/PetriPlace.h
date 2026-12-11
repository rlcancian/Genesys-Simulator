#pragma once

#include "DefaultNode.h"
#include <map>

class PetriPlace : public DefaultNode {
public:
	PetriPlace(Model* model, std::string name = "");
	virtual ~PetriPlace() override;

public:
	unsigned int getTokens(std::string color = "default") const;
	void setTokens(unsigned int quantity, std::string color = "default");
	void addTokens(unsigned int quantity, std::string color = "default");
	bool removeTokens(unsigned int quantity, std::string color = "default");
	void clearTokens();
	std::map<std::string, unsigned int>* getAllTokens();

public: // static
	static GenesysKernel::PluginInformation* GetPluginInformation();
	static ModelDataDefinition* LoadInstance(Model* model, GenesysKernel::PersistenceRecord *fields);
	static ModelDataDefinition* NewInstance(Model* model, std::string name = "");

protected:
	virtual bool _loadInstance(GenesysKernel::PersistenceRecord *fields) override;
	virtual void _saveInstance(GenesysKernel::PersistenceRecord *fields, bool saveDefaultValues) override;

private:
	std::map<std::string, unsigned int>* _tokensByColor = new std::map<std::string, unsigned int>();
};
