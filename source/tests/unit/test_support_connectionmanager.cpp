#include <gtest/gtest.h>

#include "kernel/simulator/ConnectionManager.h"

TEST(SupportConnectionManagerClassTest, StartsEmpty) {
    GenesysKernel::ConnectionManager manager;

    EXPECT_EQ(manager.size(), 0u);
    EXPECT_EQ(manager.getFrontConnection(), nullptr);
    EXPECT_EQ(manager.getConnectionAtPort(0), nullptr);
}

TEST(SupportConnectionManagerClassTest, InsertCreatesConnectionAtPortZero) {
    GenesysKernel::ConnectionManager manager;

    manager.insert(static_cast<GenesysKernel::ModelComponent*>(nullptr));

    EXPECT_EQ(manager.size(), 1u);
    EXPECT_NE(manager.getFrontConnection(), nullptr);
    EXPECT_EQ(manager.getConnectionAtPort(0), manager.getFrontConnection());
}

TEST(SupportConnectionManagerClassTest, RemoveAtPortClearsInsertedConnection) {
    GenesysKernel::ConnectionManager manager;
    manager.insert(static_cast<GenesysKernel::ModelComponent*>(nullptr));

    manager.removeAtPort(0);

    EXPECT_EQ(manager.size(), 0u);
    EXPECT_EQ(manager.getConnectionAtPort(0), nullptr);
}

TEST(SupportConnectionManagerClassTest, InsertAtPortReplacesExistingConnectionWithoutGrowingSize) {
    GenesysKernel::ConnectionManager manager;
    // Build two raw connections to validate replacement and ownership in the same port.
    GenesysKernel::Connection* first = new GenesysKernel::Connection{nullptr, {0, ""}};
    GenesysKernel::Connection* second = new GenesysKernel::Connection{nullptr, {0, ""}};

    manager.insertAtPort(0, first);
    manager.insertAtPort(0, second);

    EXPECT_EQ(manager.size(), 1u);
    EXPECT_EQ(manager.getConnectionAtPort(0), second);
}

TEST(SupportConnectionManagerClassTest, RemovingUnknownConnectionKeepsStateUnchanged) {
    GenesysKernel::ConnectionManager manager;
    GenesysKernel::Connection* inserted = new GenesysKernel::Connection{nullptr, {0, ""}};
    GenesysKernel::Connection* neverInserted = new GenesysKernel::Connection{nullptr, {1, ""}};

    // Inserts one connection and validates that removing an unknown pointer keeps the existing mapping intact.
    manager.insertAtPort(0, inserted);
    manager.remove(neverInserted);

    EXPECT_EQ(manager.size(), 1u);
    EXPECT_EQ(manager.getConnectionAtPort(0), inserted);

    delete neverInserted;
}

TEST(SupportConnectionManagerClassTest, ReplaceSamePointerDoesNotChangeSize) {
    GenesysKernel::ConnectionManager manager;
    GenesysKernel::Connection* reused = new GenesysKernel::Connection{nullptr, {0, ""}};

    // Reinserts the same pointer in the same port to validate the defensive no-growth replace path.
    manager.insertAtPort(0, reused);
    manager.insertAtPort(0, reused);

    EXPECT_EQ(manager.size(), 1u);
    EXPECT_EQ(manager.getConnectionAtPort(0), reused);
}
