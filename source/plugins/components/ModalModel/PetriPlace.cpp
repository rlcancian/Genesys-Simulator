#include "plugins/components/ModalModel/PetriPlace.h"
#include "kernel/simulator/PluginInformation.h"
#include "kernel/simulator/model/Model.h"

using namespace GenesysKernel;

PetriPlace::PetriPlace(Model* model, std::string name) : DefaultNode(model, Util::TypeOf<PetriPlace>(), name) {
}

PetriPlace::~PetriPlace() {
	delete _tokensByColor;
}

unsigned int PetriPlace::getTokens(std::string color) const {
	auto it = _tokensByColor->find(color);
	if (it == _tokensByColor->end()) {
		return 0;
	}
	return it->second;
}

void PetriPlace::setTokens(unsigned int quantity, std::string color) {
	(*_tokensByColor)[color] = quantity;
}

void PetriPlace::addTokens(unsigned int quantity, std::string color) {
	(*_tokensByColor)[color] += quantity;
}

bool PetriPlace::removeTokens(unsigned int quantity, std::string color) {
	unsigned int tokens = getTokens(color);
	if (tokens < quantity) {
		return false;
	}
	(*_tokensByColor)[color] = tokens - quantity;
	return true;
}

void PetriPlace::clearTokens() {
	_tokensByColor->clear();
}

std::map<std::string, unsigned int>* PetriPlace::getAllTokens() {
	return _tokensByColor;
}

GenesysKernel::PluginInformation* PetriPlace::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<PetriPlace>(), &PetriPlace::LoadInstance, &PetriPlace::NewInstance);
	info->setCategory("ModalModel");
	info->setDescriptionHelp("Petri net place with colored tokens.");
	info->setReceiveTransfer(true); // Petri paces do not need to form a process flow
	info->setSendTransfer(true);
	return info;
}

ModelDataDefinition* PetriPlace::LoadInstance(Model* model, PersistenceRecord *fields) {
	// Prefer the canonical ModelDataManager instance when nested network fields and
	// top-level serialization both refer to the same named place.
	const std::string name = fields->loadField("name", std::string(""));
	if (model != nullptr && !name.empty()) {
		if (PetriPlace* existing = dynamic_cast<PetriPlace*>(
				model->getDataManager()->getDataDefinition(Util::TypeOf<PetriPlace>(), name))) {
			// Do not re-apply fields: a later top-level load must not wipe
			// associations already resolved by a nested network load.
			return existing;
		}
	}
	PetriPlace* component = new PetriPlace(model);
	component->_loadInstance(fields);
	return component;
}

ModelDataDefinition* PetriPlace::NewInstance(Model* model, std::string name) {
	return new PetriPlace(model, name);
}

bool PetriPlace::_loadInstance(PersistenceRecord *fields) {
	bool res = DefaultNode::_loadInstance(fields);
	if (res) {
		_tokensByColor->clear();
		unsigned int colors = fields->loadField("petriColors", 0u);
		for (unsigned int i = 0; i < colors; i++) {
			std::string color = fields->loadField("petriColor" + Util::StrIndex(i), "default");
			unsigned int qty = fields->loadField("petriTokens" + Util::StrIndex(i), 0u);
			(*_tokensByColor)[color] = qty;
		}
	}
	return res;
}

void PetriPlace::_saveInstance(PersistenceRecord *fields, bool saveDefaultValues) {
	DefaultNode::_saveInstance(fields, saveDefaultValues);
	fields->saveField("petriColors", _tokensByColor->size(), 0u, saveDefaultValues);
	unsigned int i = 0;
	for (const auto& pair : *_tokensByColor) {
		fields->saveField("petriColor" + Util::StrIndex(i), pair.first, "default", saveDefaultValues);
		fields->saveField("petriTokens" + Util::StrIndex(i), pair.second, 0u, saveDefaultValues);
		i++;
	}
}
