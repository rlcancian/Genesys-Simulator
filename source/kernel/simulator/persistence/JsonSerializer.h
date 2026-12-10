#ifndef JSONSERIALIZER_H
#define JSONSERIALIZER_H

#include <unordered_map>
#include<memory>

#include "Serializer.h"
#include "../model/Model.h"

namespace GenesysKernel {

class JsonSerializer : public Serializer {
public:
	explicit JsonSerializer(Model *model);

public: // Serializer interface
	PersistenceRecord* newPersistenceRecord() override;
	bool dump(std::ostream& output) override;
	bool load(std::istream& input) override;
	bool get(const std::string& name, PersistenceRecord *entry) override;
	bool put(const std::string name, const std::string type, const Util::identification id, PersistenceRecord *fields) override;
	int for_each(std::function<int(const std::string&) > delegate) override;

private:
	Model *_model{};
	std::unordered_map<std::string, std::unique_ptr<PersistenceRecord>> _metaobjects
	{
	};
	std::unordered_map<std::string, std::unique_ptr<PersistenceRecord>> _components
	{
	};
};

} // namespace GenesysKernel

// TEMPORARY NAMESPACE-MIGRATION BRIDGE: remove after all consumers use
// GenesysKernel::JsonSerializer explicitly.
using GenesysKernel::JsonSerializer;

#endif // JSONSERIALIZER_H
