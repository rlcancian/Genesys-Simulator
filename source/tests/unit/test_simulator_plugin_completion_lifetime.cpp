#include <gtest/gtest.h>

#include "kernel/simulator/Plugin.h"
#include "kernel/simulator/PluginManager.h"
#include "kernel/simulator/Simulator.h"
#include "kernel/simulator/model/ModelManager.h"
#include "kernel/util/List.h"
#include "plugins/data/DiscreteProcessing/Transfer/Sequence.h"

#include <memory>

namespace {

bool hasCompletedMetadata(PluginManager* pluginManager) {
    if (pluginManager == nullptr) {
        return false;
    }
    for (unsigned int index = 0; index < pluginManager->size(); ++index) {
        Plugin* plugin = pluginManager->getAtRank(index);
        if (plugin == nullptr || plugin->getPluginInfo() == nullptr) {
            continue;
        }
        PluginInformation* information = plugin->getPluginInfo();
        if (!information->getFields()->empty() || !information->getLanguageTemplate().empty()) {
            return true;
        }
    }
    return false;
}

} // namespace

TEST(SimulatorPluginCompletionLifetimeTest, CompletionDoesNotRegisterOrRetainTemporaryModels) {
    Simulator simulator;
    ASSERT_NE(simulator.getPluginManager(), nullptr);
    ASSERT_NE(simulator.getModelManager(), nullptr);

    const unsigned int initialModelCount = simulator.getModelManager()->size();

    {
        std::unique_ptr<List<Plugin*>> completed(
            simulator.getPluginManager()->completePluginsFieldsAndTemplates());
        ASSERT_NE(completed, nullptr);
        EXPECT_EQ(simulator.getModelManager()->size(), initialModelCount);
        EXPECT_TRUE(hasCompletedMetadata(simulator.getPluginManager()));
    }

    {
        std::unique_ptr<List<Plugin*>> completedAgain(
            simulator.getPluginManager()->completePluginsFieldsAndTemplates());
        ASSERT_NE(completedAgain, nullptr);
        EXPECT_EQ(simulator.getModelManager()->size(), initialModelCount);
    }
}

namespace {

// The metadata check and the connected wrapper are separate allocations. The
// latter must also be destroyed when a declared plugin dependency is missing.
PluginInformation* rejectedPluginInfo() {
    auto* info = new PluginInformation(
        "LifetimeRejectedPlugin",
        static_cast<StaticLoaderDataDefinitionInstance>(nullptr),
        static_cast<StaticConstructorDataDefinitionInstance>(nullptr));
    info->insertDynamicLibFileDependence("missing_lifetime_test_dependency.so");
    return info;
}

class CountedPlugin final : public Plugin {
public:
    explicit CountedPlugin(int& live) : Plugin(&rejectedPluginInfo), _live(live) {
        ++_live;
    }
    ~CountedPlugin() override { --_live; }
private:
    int& _live;
};

class RejectingConnector final : public PluginConnector_if {
public:
    RejectingConnector(int& live, int& disconnected)
        : _live(live), _disconnected(disconnected) {}
    Plugin* check(const std::string filename) override {
        return filename == "lifetime_rejected.so" ? new CountedPlugin(_live) : nullptr;
    }
    Plugin* connect(const std::string filename) override {
        return check(filename);
    }
    List<std::string>* find() override { return new List<std::string>(); }
    bool disconnect(const std::string) override { return true; }
    bool disconnect(Plugin*) override { ++_disconnected; return true; }
private:
    int& _live;
    int& _disconnected;
};

} // namespace

TEST(SimulatorPluginCompletionLifetimeTest, RejectedConnectedPluginIsDestroyed) {
    int live = 0;
    int disconnected = 0;
    Simulator simulator;
    {
        PluginManager manager(&simulator, new RejectingConnector(live, disconnected),
                              new SystemShellCommandExecutor());
        const auto originalCount = manager.size();
        EXPECT_EQ(manager.insert("lifetime_rejected.so"), nullptr);
        EXPECT_EQ(manager.size(), originalCount);
        EXPECT_EQ(disconnected, 1);
        EXPECT_EQ(live, 0);
    }
    EXPECT_EQ(live, 0);
}

TEST(SimulatorPluginCompletionLifetimeTest, SequenceStepAdoptsOrCreatesOneAssignmentList) {
    SequenceStep stationStep(static_cast<Station*>(nullptr));
    SequenceStep labelStep(static_cast<LabelDefinition*>(nullptr));
    ASSERT_NE(stationStep.getAssignments(), nullptr);
    ASSERT_NE(labelStep.getAssignments(), nullptr);
    EXPECT_TRUE(stationStep.getAssignments()->empty());
    EXPECT_TRUE(labelStep.getAssignments()->empty());
    auto* supplied = new std::list<Assignment*>();
    SequenceStep adopted(static_cast<Station*>(nullptr), supplied);
    EXPECT_EQ(adopted.getAssignments(), supplied);
}

TEST(SimulatorPluginCompletionLifetimeTest, BufferAndStandaloneAgentMetadataProbesAreReleased) {
    Simulator simulator;
    auto* manager = simulator.getPluginManager();
    const auto initialModelCount = simulator.getModelManager()->size();
    for (const char* filename : {"buffer.so", "ruleworldmodel.so", "llmworldmodel.so",
                                 "ruleenvironment.so", "publicconsultationenvironment.so"}) {
        ASSERT_NE(manager->insert(filename), nullptr) << filename;
    }
    std::unique_ptr<List<Plugin*>> completed(manager->completePluginsFieldsAndTemplates());
    ASSERT_NE(completed, nullptr);
    EXPECT_EQ(simulator.getModelManager()->size(), initialModelCount);
    for (const char* type : {"Buffer", "RuleWorldModel", "LLMWorldModel",
                             "RuleEnvironment", "PublicConsultationEnvironment"}) {
        auto* plugin = manager->find(type);
        ASSERT_NE(plugin, nullptr) << type;
        EXPECT_FALSE(plugin->getPluginInfo()->getFields()->empty()) << type;
    }
}

TEST(SimulatorPluginCompletionLifetimeTest, FullCatalogRegistrationAndTeardown) {
    // Isolate registration from model checks, event execution and GUI startup.
    // The result list is caller-owned; its Plugin entries remain manager-owned.
    Simulator simulator;
    auto* manager = simulator.getPluginManager();
    const auto initialModelCount = simulator.getModelManager()->size();
    const auto initialPluginCount = manager->size();
    std::unique_ptr<List<Plugin*>> completed(manager->autoInsertPlugins());
    ASSERT_NE(completed, nullptr);
    EXPECT_GT(manager->size(), initialPluginCount);
    EXPECT_NE(manager->find("Buffer"), nullptr);
    EXPECT_EQ(simulator.getModelManager()->size(), initialModelCount);
    const auto registeredCount = manager->size();
    std::unique_ptr<List<Plugin*>> again(manager->autoInsertPlugins());
    ASSERT_NE(again, nullptr);
    EXPECT_EQ(manager->size(), registeredCount);
    EXPECT_EQ(simulator.getModelManager()->size(), initialModelCount);
}
