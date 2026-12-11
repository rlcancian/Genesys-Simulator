#include "plugins/data/ModalModel/GraphNode.h"

#include "kernel/simulator/PluginInformation.h"
#include "kernel/simulator/model/Model.h"

using namespace GenesysKernel;

#ifdef PLUGINCONNECT_DYNAMIC
extern "C" StaticGetPluginInformation GetPluginInformation() {
	return &GraphNode::GetPluginInformation;
}
#endif

GraphNode::GraphNode(Model* model, std::string name)
	: DefaultNode(model, Util::TypeOf<GraphNode>(), name) {
}

GraphNode::GraphNode(Model* model, std::string name, std::string dataDefinitionTypename)
	: DefaultNode(model, dataDefinitionTypename, name) {
}

GenesysKernel::PluginInformation* GraphNode::GetPluginInformation() {
	GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<GraphNode>(), &GraphNode::LoadInstance, &GraphNode::NewInstance);
	info->setCategory("ModalModel");
	info->setDescriptionHelp("Mathematical graph vertex used by GraphNetwork; not a process-flow ModelComponent.");
	return info;
}

ModelDataDefinition* GraphNode::LoadInstance(Model* model, PersistenceRecord* fields) {
	// Prefer the canonical ModelDataManager instance when nested network fields and
	// top-level serialization both refer to the same named node.
	const std::string name = fields->loadField("name", std::string(""));
	if (model != nullptr && !name.empty()) {
		if (GraphNode* existing = dynamic_cast<GraphNode*>(
				model->getDataManager()->getDataDefinition(Util::TypeOf<GraphNode>(), name))) {
			// Do not re-apply fields: a later top-level load must not wipe
			// associations already resolved by a nested network load.
			return existing;
		}
	}
	GraphNode* node = new GraphNode(model);
	try {
		node->_loadInstance(fields);
	} catch (const std::exception& e) {
		node->traceError("Failed to load GraphNode instance: " + std::string(e.what()));
	}
	return node;
}

ModelDataDefinition* GraphNode::NewInstance(Model* model, std::string name) {
	return new GraphNode(model, name);
}
