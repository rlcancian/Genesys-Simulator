#include <algorithm>
#include <cmath>
#include <functional>
#include <gtest/gtest.h>

#include "../../kernel/simulator/essentialPlugins/Attribute.h"
#include "kernel/simulator/Event.h"
#include "../../kernel/simulator/model/Model.h"
#include "kernel/simulator/Simulator.h"
#include "kernel/simulator/ParserDefaultImpl2.h"
#include "kernel/statistics/SamplerDefaultImpl1.h"
#include "parser/Genesys++-driver.h"
#include "../../plugins/data/DiscreteProcessing/Logic/Variable.h"

using namespace GenesysKernel;


using namespace Plugins;

class ParserExpressionsTest : public ::testing::Test {
protected:
    Simulator simulator;
    Model* model = nullptr;

    void SetUp() override {
        model = simulator.getModelManager()->newModel();
        ASSERT_NE(model, nullptr);
    }
};

class ParserAttributeInternalEventOwner : public Attribute {
public:
    ParserAttributeInternalEventOwner(Model* model, const std::string& name = "")
        : Attribute(model, name) {}

    void Noop(void*) {}
};

struct ParserAttributeEventInjector {
    Model* model = nullptr;
    ParserAttributeInternalEventOwner* owner = nullptr;
    std::string attributeName = "ParserAttrND";
    bool inserted = false;

    void OnReplicationStart(SimulationEvent*) {
        if (inserted || model == nullptr || owner == nullptr) {
            return;
        }
        Entity* entity = model->createEntity("ParserAttributeEntity", true);
        entity->setAttributeValue(attributeName, 31.0, "", true);
        entity->setAttributeValue(attributeName, 32.0, "1");
        entity->setAttributeValue(attributeName, 33.0, "1,2");
        entity->setAttributeValue(attributeName, 34.0, "1,2,3");
        entity->setAttributeValue(attributeName, 35.0, "1,2,3,4,5");
        auto* event = new InternalEvent(0.0, "Parser attribute expression probe");
        event->setEntity(entity);
        event->setEventHandler(owner, &ParserAttributeInternalEventOwner::Noop, nullptr);
        model->getFutureEvents()->insert(event);
        inserted = true;
    }
};

struct ParserAttributeProcessObserver {
    std::function<void(Entity*)> onProcess;

    void OnProcessEvent(SimulationEvent* event) {
        if (event == nullptr || event->getCurrentEvent() == nullptr || event->getCurrentEvent()->getEntity() == nullptr) {
            return;
        }
        if (onProcess) {
            onProcess(event->getCurrentEvent()->getEntity());
        }
    }
};

TEST_F(ParserExpressionsTest, ArithmeticPrecedenceAndParentheses) {
    EXPECT_DOUBLE_EQ(model->parseExpression("1+2*3"), 7.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("(1+2)*3"), 9.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("10/2+3"), 8.0);
}

TEST_F(ParserExpressionsTest, PowerIsRightAssociative) {
    EXPECT_DOUBLE_EQ(model->parseExpression("2^3^2"), 512.0);
}

TEST_F(ParserExpressionsTest, RelationalAndLogicalWordOperators) {
    EXPECT_DOUBLE_EQ(model->parseExpression("1<2 and 3>2"), 1.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("not(1<2)"), 0.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("1<>1 or 2==2"), 1.0);
}

TEST_F(ParserExpressionsTest, MathFunctionsRoundTruncFracAndSqrt) {
    EXPECT_DOUBLE_EQ(model->parseExpression("round(3.6)"), 4.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("trunc(3.9)"), 3.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("frac(3.9)"), 0.9);
    EXPECT_DOUBLE_EQ(model->parseExpression("sqrt(9)"), 3.0);
}

TEST_F(ParserExpressionsTest, DiscUsesCumulativeProbabilitiesAndRejectsInvalidParameters) {
    for (int i = 0; i < 20; ++i) EXPECT_DOUBLE_EQ(model->parseExpression("DISC(1,5)"), 5.0);
    for (const std::string expression : {
             "DISC(-0.1,1,1,2)", "DISC(1.1,1)", "DISC(0.8,1,0.6,2,1,3)",
             "DISC(0.6,1,0.9,2)", "DISC(0.6,1,1)", "DISC()",
             "DISC(0.6,1,1,2,0.5)", "DISC(0.5,1/0,1,2)"}) {
        bool success = true;
        std::string error;
        model->parseExpression(expression, success, error);
        EXPECT_FALSE(success) << expression;
        EXPECT_FALSE(error.empty()) << expression;
    }
    bool success = false;
    std::string error;
    const double value = model->parseExpression("disc(0.5,2+3,1,7)", success, error);
    EXPECT_TRUE(success) << error;
    EXPECT_TRUE(value == 5.0 || value == 7.0);
}

TEST_F(ParserExpressionsTest, DiscSyntaxValidationDoesNotAdvanceRandomStream) {
    SamplerDefaultImpl1 sampler;
    SamplerDefaultImpl1 untouched;
    genesyspp_driver driver(model, &sampler, true);
    EXPECT_TRUE(driver.validateSyntax("DISC(0.6,1,1,2)").isValid());
    EXPECT_DOUBLE_EQ(sampler.random(), untouched.random());
}

TEST_F(ParserExpressionsTest, DiscEvaluationConsumesOneDrawAndSupportsThreeValues) {
    SamplerDefaultImpl1 sampler;
    SamplerDefaultImpl1 reference;
    genesyspp_driver driver(model, &sampler, true);
    ASSERT_EQ(driver.parse_str("DISC(0,10,0.5,20,1,30)"), 0);
    EXPECT_TRUE(driver.getResult() == 20.0 || driver.getResult() == 30.0);
    reference.random();
    EXPECT_DOUBLE_EQ(sampler.random(), reference.random());
}

TEST_F(ParserExpressionsTest, DiscInvalidCdfDoesNotConsumeRandomDraw) {
    SamplerDefaultImpl1 sampler;
    SamplerDefaultImpl1 reference;
    genesyspp_driver driver(model, &sampler, true);
    EXPECT_THROW(driver.parse_str("DISC(0.7,1,0.6,2)"), std::string);
    EXPECT_DOUBLE_EQ(sampler.random(), reference.random());
}

TEST_F(ParserExpressionsTest, DiscSamplingFollowsSeededStatisticalDistribution) {
    // Seed 16021974, N=10000, tolerance 0.025 (>5 standard errors).
    SamplerDefaultImpl1 sampler;
    genesyspp_driver driver(model, &sampler, true);
    int ones = 0;
    constexpr int samples = 10000;
    for (int i = 0; i < samples; ++i) {
        ASSERT_EQ(driver.parse_str("DISC(0.6,1,1,2)"), 0);
        const double value = driver.getResult();
        ASSERT_TRUE(value == 1.0 || value == 2.0);
        ones += value == 1.0;
    }
    EXPECT_EQ(ones, 5989);
    EXPECT_NEAR(static_cast<double>(ones) / samples, 0.6, 0.025);
}

TEST_F(ParserExpressionsTest, VariableIndexesSupportScalarLegacyAndNDReads) {
    auto* variable = new Variable(model, "ParserVarND");
    ASSERT_NE(variable, nullptr);
    variable->setValue(10.0);
    variable->setValue(11.0, "1");
    variable->setValue(12.0, "1,2");
    variable->setValue(13.0, "1,2,3");
    variable->setValue(14.0, "1,2,3,4,5");

    EXPECT_DOUBLE_EQ(model->parseExpression("ParserVarND"), 10.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserVarND[1]"), 11.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserVarND[1,2]"), 12.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserVarND[1,2,3]"), 13.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserVarND[1,2,3,4,5]"), 14.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserVarND[1,2,3,4,6]"), 0.0);

    delete variable;
}

TEST_F(ParserExpressionsTest, VariableDirectMethodsSupportScalarLegacyAndNDAssignments) {
    auto* variable = new Variable(model, "ParserVarDirectND");
    ASSERT_NE(variable, nullptr);

    variable->setValue(10.0);
    variable->setValue(11.0, "1");
    variable->setValue(12.0, "1,2");
    variable->setValue(13.0, "1,2,3");
    variable->setValue(14.0, "1,2,3,4,5");

    EXPECT_DOUBLE_EQ(variable->getValue(""), 10.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1"), 11.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1,2"), 12.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1,2,3"), 13.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1,2,3,4,5"), 14.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1,2,3,4,6"), 0.0);

    delete variable;
}

TEST_F(ParserExpressionsTest, AttributeDirectMethodsSupportScalarLegacyAndNDAssignments) {
    auto* attribute = new Attribute(model, "ParserAttrDirectND");
    ASSERT_NE(attribute, nullptr);

    attribute->setInitialValue(20.0);
    attribute->setInitialValue(21.0, "1");
    attribute->setInitialValue(22.0, "1,2");
    attribute->setInitialValue(23.0, "1,2,3");
    attribute->setInitialValue(24.0, "1,2,3,4,5");

    EXPECT_DOUBLE_EQ(attribute->getInitialValue(""), 20.0);
    EXPECT_DOUBLE_EQ(attribute->getInitialValue("1"), 21.0);
    EXPECT_DOUBLE_EQ(attribute->getInitialValue("1,2"), 22.0);
    EXPECT_DOUBLE_EQ(attribute->getInitialValue("1,2,3"), 23.0);
    EXPECT_DOUBLE_EQ(attribute->getInitialValue("1,2,3,4,5"), 24.0);
    EXPECT_DOUBLE_EQ(attribute->getInitialValue("1,2,3,4,6"), 0.0);

    Entity* entity = model->createEntity("ParserAttrDirectEntity", true);
    ASSERT_NE(entity, nullptr);

    EXPECT_DOUBLE_EQ(entity->getAttributeValue("ParserAttrDirectND", ""), 20.0);
    EXPECT_DOUBLE_EQ(entity->getAttributeValue("ParserAttrDirectND", "1,2,3,4,5"), 24.0);
    EXPECT_DOUBLE_EQ(entity->getAttributeValue("ParserAttrDirectND", "1,2,3,4,6"), 0.0);

    entity->setAttributeValue("ParserAttrDirectND", 36.0, "1,2,3,4,6");
    EXPECT_DOUBLE_EQ(entity->getAttributeValue("ParserAttrDirectND", "1,2,3,4,6"), 36.0);
    EXPECT_DOUBLE_EQ(attribute->getInitialValue("1,2,3,4,6"), 0.0);

    model->removeEntity(entity);
    delete attribute;
}

TEST_F(ParserExpressionsTest, AttributeIndexesSupportLegacyAndNDReadsAndAssignmentsDuringEvent) {
    auto* attribute = new Attribute(model, "ParserAttrND");
    ASSERT_NE(attribute, nullptr);

    bool dispatched = false;
    double scalarRead = 0.0;
    double oneDRead = 0.0;
    double twoDRead = 0.0;
    double threeDRead = 0.0;
    double ndRead = 0.0;
    double missingRead = -1.0;
    double ndAssignmentResult = 0.0;
    double ndAssignedValue = 0.0;

    ParserAttributeProcessObserver observer;
    observer.onProcess = [&](Entity* entity) {
        ASSERT_NE(entity, nullptr);
        dispatched = true;
        scalarRead = model->parseExpression("ParserAttrND");
        oneDRead = model->parseExpression("ParserAttrND[1]");
        twoDRead = model->parseExpression("ParserAttrND[1,2]");
        threeDRead = model->parseExpression("ParserAttrND[1,2,3]");
        ndRead = model->parseExpression("ParserAttrND[1,2,3,4,5]");
        missingRead = model->parseExpression("ParserAttrND[1,2,3,4,6]");
        ndAssignmentResult = model->parseExpression("ParserAttrND[1,2,3,4,6]=36");
        ndAssignedValue = entity->getAttributeValue("ParserAttrND", "1,2,3,4,6");
    };

    auto* owner = new ParserAttributeInternalEventOwner(model, "ParserAttrND");
    ParserAttributeEventInjector injector{model, owner};
    model->getOnEventManager()->addOnReplicationStartHandler(&injector, &ParserAttributeEventInjector::OnReplicationStart);
    model->getOnEventManager()->addOnProcessEventHandler(&observer, &ParserAttributeProcessObserver::OnProcessEvent);
    model->getSimulation()->setReplicationLength(1.0);
    model->getSimulation()->start();

    EXPECT_TRUE(dispatched);
    EXPECT_DOUBLE_EQ(scalarRead, 31.0);
    EXPECT_DOUBLE_EQ(oneDRead, 32.0);
    EXPECT_DOUBLE_EQ(twoDRead, 33.0);
    EXPECT_DOUBLE_EQ(threeDRead, 34.0);
    EXPECT_DOUBLE_EQ(ndRead, 35.0);
    EXPECT_DOUBLE_EQ(missingRead, 0.0);
    EXPECT_DOUBLE_EQ(ndAssignmentResult, 36.0);
    EXPECT_DOUBLE_EQ(ndAssignedValue, 36.0);

    delete owner;
    delete attribute;
}

TEST_F(ParserExpressionsTest, ParserAssignmentSupportsIndexedAttributeWritesDuringEventWithAssignName) {
    auto* attribute = new Attribute(model, "ParserAssignAttrND");
    ASSERT_NE(attribute, nullptr);
    ASSERT_NE(model->getDataManager()->getDataDefinition(Util::TypeOf<Attribute>(), "ParserAssignAttrND"), nullptr);

    bool dispatched = false;
    double scalarWrite = 0.0;
    double indexedWrite = 0.0;
    double missingRead = -1.0;

    ParserAttributeProcessObserver observer;
    observer.onProcess = [&](Entity* entity) {
        ASSERT_NE(entity, nullptr);
        dispatched = true;

        bool success = false;
        std::string errorMessage;
        scalarWrite = model->parseExpression("ParserAssignAttrND=31", success, errorMessage);
        EXPECT_TRUE(success) << errorMessage;
        EXPECT_TRUE(errorMessage.empty());

        indexedWrite = model->parseExpression("ParserAssignAttrND[1,2,3]=34", success, errorMessage);
        EXPECT_TRUE(success) << errorMessage;
        EXPECT_TRUE(errorMessage.empty());

        missingRead = model->parseExpression("ParserAssignAttrND[1,2,3,4,6]");
        EXPECT_DOUBLE_EQ(entity->getAttributeValue("ParserAssignAttrND", ""), 31.0);
        EXPECT_DOUBLE_EQ(entity->getAttributeValue("ParserAssignAttrND", "1,2,3"), 34.0);
        EXPECT_DOUBLE_EQ(entity->getAttributeValue("ParserAssignAttrND", "1,2,3,4,6"), 0.0);
    };

    auto* owner = new ParserAttributeInternalEventOwner(model, "ParserAssignAttrND");
    ParserAttributeEventInjector injector{model, owner, "ParserAssignAttrND"};
    model->getOnEventManager()->addOnReplicationStartHandler(&injector, &ParserAttributeEventInjector::OnReplicationStart);
    model->getOnEventManager()->addOnProcessEventHandler(&observer, &ParserAttributeProcessObserver::OnProcessEvent);
    model->getSimulation()->setReplicationLength(1.0);
    model->getSimulation()->start();

    EXPECT_TRUE(dispatched);
    EXPECT_DOUBLE_EQ(scalarWrite, 31.0);
    EXPECT_DOUBLE_EQ(indexedWrite, 34.0);
    EXPECT_DOUBLE_EQ(missingRead, 0.0);

    delete owner;
    delete attribute;
}

TEST_F(ParserExpressionsTest, ParserAssignmentSupportsIndexedVariableWrites) {
    auto* variable = new Variable(model, "ParserAssignVarND");
    ASSERT_NE(variable, nullptr);

    EXPECT_DOUBLE_EQ(model->parseExpression("ParserAssignVarND=21"), 21.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserAssignVarND[1]=22"), 22.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserAssignVarND[1,2]=23"), 23.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserAssignVarND[1,2,3]=24"), 24.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserAssignVarND[1,2,3,4,5]=25"), 25.0);

    EXPECT_DOUBLE_EQ(variable->getValue(""), 21.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1"), 22.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1,2"), 23.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1,2,3"), 24.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1,2,3,4,5"), 25.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1,2,3,4,6"), 0.0);

    delete variable;
}

TEST_F(ParserExpressionsTest, VariableIndexesSupportScalarLegacyAndNDAssignments) {
    auto* variable = new Variable(model, "ParserAssignVarND");
    ASSERT_NE(variable, nullptr);

    EXPECT_DOUBLE_EQ(model->parseExpression("ParserAssignVarND=21"), 21.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserAssignVarND[1]=22"), 22.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserAssignVarND[1,2]=23"), 23.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserAssignVarND[1,2,3]=24"), 24.0);
    EXPECT_DOUBLE_EQ(model->parseExpression("ParserAssignVarND[1,2,3,4,5]=25"), 25.0);

    EXPECT_DOUBLE_EQ(variable->getValue(""), 21.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1"), 22.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1,2"), 23.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1,2,3"), 24.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1,2,3,4,5"), 25.0);

    delete variable;
}

TEST_F(ParserExpressionsTest, ProbabilisticFunctionsValidExpressionsWithThrowsExceptionTrue) {
    bool success = false;
    std::string errorMessage;

    const double unifValue = model->parseExpression("unif(0.8,1.0)", success, errorMessage);
    EXPECT_TRUE(success);
    EXPECT_TRUE(errorMessage.empty());
    EXPECT_TRUE(std::isfinite(unifValue));
    EXPECT_GE(unifValue, 0.8);
    EXPECT_LE(unifValue, 1.0);

    errorMessage.clear();
    const double triaValue = model->parseExpression("tria(1,2,3)", success, errorMessage);
    EXPECT_TRUE(success);
    EXPECT_TRUE(errorMessage.empty());
    EXPECT_TRUE(std::isfinite(triaValue));
    EXPECT_GE(triaValue, 1.0);
    EXPECT_LE(triaValue, 3.0);

    errorMessage.clear();
    const double expoValue = model->parseExpression("expo(2.0)", success, errorMessage);
    EXPECT_TRUE(success);
    EXPECT_TRUE(errorMessage.empty());
    EXPECT_TRUE(std::isfinite(expoValue));
    EXPECT_GE(expoValue, 0.0);

    errorMessage.clear();
    const double weibValue = model->parseExpression("weib(2,3)", success, errorMessage);
    EXPECT_TRUE(success);
    EXPECT_TRUE(errorMessage.empty());
    EXPECT_TRUE(std::isfinite(weibValue));
    EXPECT_GE(weibValue, 0.0);
}

TEST_F(ParserExpressionsTest, UniformConditionExpressionEvaluatesAsBoolean) {
    bool success = false;
    std::string errorMessage;
    unsigned int trueCount = 0;
    constexpr unsigned int samples = 100;

    for (unsigned int i = 0; i < samples; ++i) {
        errorMessage.clear();
        const double value = model->parseExpression("unif(0,1) < 0.5", success, errorMessage);
        ASSERT_TRUE(success) << errorMessage;
        ASSERT_TRUE(errorMessage.empty());
        ASSERT_TRUE(value == 0.0 || value == 1.0);
        trueCount += value != 0.0 ? 1u : 0u;
    }

    EXPECT_GT(trueCount, 0u);
    EXPECT_LT(trueCount, samples);
}

TEST_F(ParserExpressionsTest, AdditionalProbabilisticFunctionsValidExpressionsWithThrowsExceptionTrue) {
    bool success = false;
    std::string errorMessage;

    const double normValue = model->parseExpression("norm(0,1)", success, errorMessage);
    EXPECT_TRUE(success);
    EXPECT_TRUE(errorMessage.empty());
    EXPECT_TRUE(std::isfinite(normValue));

    errorMessage.clear();
    const double lognValue = model->parseExpression("logn(2,0.5)", success, errorMessage);
    EXPECT_TRUE(success);
    EXPECT_TRUE(errorMessage.empty());
    EXPECT_TRUE(std::isfinite(lognValue));
    EXPECT_GE(lognValue, 0.0);

    errorMessage.clear();
    const double gammValue = model->parseExpression("gamm(2,3)", success, errorMessage);
    EXPECT_TRUE(success);
    EXPECT_TRUE(errorMessage.empty());
    EXPECT_TRUE(std::isfinite(gammValue));
    EXPECT_GE(gammValue, 0.0);

    errorMessage.clear();
    const double erlaValue = model->parseExpression("erla(4,2)", success, errorMessage);
    EXPECT_TRUE(success);
    EXPECT_TRUE(errorMessage.empty());
    EXPECT_TRUE(std::isfinite(erlaValue));
    EXPECT_GE(erlaValue, 0.0);

    errorMessage.clear();
    const double betaValue = model->parseExpression("beta(2,3,0,1)", success, errorMessage);
    EXPECT_TRUE(success);
    EXPECT_TRUE(errorMessage.empty());
    EXPECT_TRUE(std::isfinite(betaValue));
    EXPECT_GE(betaValue, 0.0);
    EXPECT_LE(betaValue, 1.0);
}

TEST_F(ParserExpressionsTest, ProbabilisticFunctionsInvalidExpressionsAreRecoverableWithThrowsExceptionTrue) {
    bool success = true;
    std::string errorMessage;

    (void) model->parseExpression("unif(1,0.8)", success, errorMessage);
    EXPECT_FALSE(success);
    EXPECT_FALSE(errorMessage.empty());
    EXPECT_NE(errorMessage.find("unif"), std::string::npos);

    errorMessage.clear();
    (void) model->parseExpression("tria(3,2,1)", success, errorMessage);
    EXPECT_FALSE(success);
    EXPECT_FALSE(errorMessage.empty());
    EXPECT_NE(errorMessage.find("tria"), std::string::npos);

    errorMessage.clear();
    (void) model->parseExpression("weib(-1,2)", success, errorMessage);
    EXPECT_FALSE(success);
    EXPECT_FALSE(errorMessage.empty());
    EXPECT_NE(errorMessage.find("weib"), std::string::npos);
}

TEST_F(ParserExpressionsTest, AdditionalProbabilisticFunctionsInvalidExpressionsAreRecoverableWithThrowsExceptionTrue) {
    bool success = true;
    std::string errorMessage;

    (void) model->parseExpression("norm(0,-1)", success, errorMessage);
    EXPECT_FALSE(success);
    EXPECT_FALSE(errorMessage.empty());
    EXPECT_NE(errorMessage.find("norm"), std::string::npos);

    errorMessage.clear();
    (void) model->parseExpression("logn(0,0.5)", success, errorMessage);
    EXPECT_FALSE(success);
    EXPECT_FALSE(errorMessage.empty());
    EXPECT_NE(errorMessage.find("logn"), std::string::npos);

    errorMessage.clear();
    (void) model->parseExpression("logn(2,-0.5)", success, errorMessage);
    EXPECT_FALSE(success);
    EXPECT_FALSE(errorMessage.empty());
    EXPECT_NE(errorMessage.find("logn"), std::string::npos);

    errorMessage.clear();
    (void) model->parseExpression("gamm(2,0)", success, errorMessage);
    EXPECT_FALSE(success);
    EXPECT_FALSE(errorMessage.empty());
    EXPECT_NE(errorMessage.find("gamm"), std::string::npos);

    errorMessage.clear();
    (void) model->parseExpression("erla(4,0)", success, errorMessage);
    EXPECT_FALSE(success);
    EXPECT_FALSE(errorMessage.empty());
    EXPECT_NE(errorMessage.find("erla"), std::string::npos);

    errorMessage.clear();
    (void) model->parseExpression("beta(2,3,1,0)", success, errorMessage);
    EXPECT_FALSE(success);
    EXPECT_FALSE(errorMessage.empty());
    EXPECT_NE(errorMessage.find("beta"), std::string::npos);
}

TEST(ParserDriverThrowsFalseTest, ProbabilisticFunctionsRecoverWithoutThrowing) {
    SamplerDefaultImpl1 sampler;
    genesyspp_driver driver(nullptr, &sampler, false);

    EXPECT_NO_THROW({
        const int parseResult = driver.parse_str("unif(0.8,1.0)");
        EXPECT_EQ(parseResult, 0);
        EXPECT_TRUE(driver.getErrorMessage().empty());
        const double value = driver.getResult();
        EXPECT_TRUE(std::isfinite(value));
        EXPECT_GE(value, 0.8);
        EXPECT_LE(value, 1.0);
    });

    EXPECT_NO_THROW({
        const int parseResult = driver.parse_str("unif(1,0.8)");
        EXPECT_NE(parseResult, 0);
        EXPECT_EQ(driver.getResult(), -1.0);
        const std::string message = driver.getErrorMessage();
        EXPECT_FALSE(message.empty());
        EXPECT_NE(message.find("unif"), std::string::npos);
    });

    EXPECT_NO_THROW({
        const int parseResult = driver.parse_str("tria(3,2,1)");
        EXPECT_NE(parseResult, 0);
        EXPECT_EQ(driver.getResult(), -1.0);
        const std::string message = driver.getErrorMessage();
        EXPECT_FALSE(message.empty());
        EXPECT_NE(message.find("tria"), std::string::npos);
    });

    EXPECT_NO_THROW({
        const int parseResult = driver.parse_str("weib(-1,2)");
        EXPECT_NE(parseResult, 0);
        EXPECT_EQ(driver.getResult(), -1.0);
        const std::string message = driver.getErrorMessage();
        EXPECT_FALSE(message.empty());
        EXPECT_NE(message.find("weib"), std::string::npos);
    });

    EXPECT_NO_THROW({
        const int parseResult = driver.parse_str("logn(2,-0.5)");
        EXPECT_NE(parseResult, 0);
        EXPECT_EQ(driver.getResult(), -1.0);
        const std::string message = driver.getErrorMessage();
        EXPECT_FALSE(message.empty());
        EXPECT_NE(message.find("logn"), std::string::npos);
    });
}


class CountingSampler final : public Sampler_if {
public:
    explicit CountingSampler(int* destroyedCounter, bool* destroyedFlag = nullptr)
        : _destroyedCounter(destroyedCounter), _destroyedFlag(destroyedFlag) {}

    ~CountingSampler() override {
        if (_destroyedCounter != nullptr) {
            ++(*_destroyedCounter);
        }
        if (_destroyedFlag != nullptr) {
            *_destroyedFlag = true;
        }
    }

    double random() override { return 0.5; }
    double sampleBeta(double, double, double infLimit, double) override { return infLimit; }
    double sampleBeta(double, double) override { return 0.5; }
    double sampleErlang(double, int, double offset = 0.0) override { return offset; }
    double sampleExponential(double, double offset = 0.0) override { return offset; }
    double sampleGamma(double, double, double offset = 0.0) override { return offset; }
    double sampleGumbell(double mode, double) override { return mode; }
    double sampleLogNormal(double, double, double offset = 0.0) override { return offset; }
    double sampleNormal(double mean, double) override { return mean; }
    double sampleTriangular(double min, double, double) override { return min; }
    double sampleUniform(double min, double) override { return min; }
    double sampleWeibull(double, double) override { return 0.0; }
    double sampleBinomial(int, double) override { return 0.0; }
    double sampleBernoulli(double) override { return 0.0; }
    double sampleDiscrete(double, double, ...) override { return 0.0; }
    double sampleDiscrete(double*, double*, int) override { return 0.0; }
    double sampleGeometric(double) override { return 0.0; }
    void setRNGparameters(RNG_Parameters*) override {}
    RNG_Parameters* getRNGparameters() const override { return nullptr; }

private:
    int* _destroyedCounter = nullptr;
    bool* _destroyedFlag = nullptr;
};

TEST_F(ParserExpressionsTest, ParserDefaultImpl2SetSamplerDeletesPreviousOwnedSamplerAndDoesNotDeleteExternalSampler) {
    int destroyedCounter = 0;
    bool externalDestroyed = false;

    auto* initiallyOwnedSampler = new CountingSampler(&destroyedCounter);
    CountingSampler externalSampler(&destroyedCounter, &externalDestroyed);

    {
        ParserDefaultImpl2 parser(model, initiallyOwnedSampler, false);
        parser.setSampler(&externalSampler);
        EXPECT_EQ(parser.getSampler(), &externalSampler);
        EXPECT_EQ(destroyedCounter, 1);
        EXPECT_FALSE(externalDestroyed);
    }

    EXPECT_FALSE(externalDestroyed);
    EXPECT_EQ(destroyedCounter, 1);
}

TEST_F(ParserExpressionsTest, ParserDefaultImpl2SetSamplerSameExternalPointerDoesNotDeleteIt) {
    int destroyedCounter = 0;
    bool externalDestroyed = false;

    auto* initiallyOwnedSampler = new CountingSampler(&destroyedCounter);
    CountingSampler externalSampler(&destroyedCounter, &externalDestroyed);

    {
        ParserDefaultImpl2 parser(model, initiallyOwnedSampler, false);
        parser.setSampler(&externalSampler);
        parser.setSampler(&externalSampler);
        EXPECT_EQ(parser.getSampler(), &externalSampler);
        EXPECT_EQ(destroyedCounter, 1);
        EXPECT_FALSE(externalDestroyed);
    }

    EXPECT_FALSE(externalDestroyed);
    EXPECT_EQ(destroyedCounter, 1);
}


// Expression Builder prerequisite: validation must use the actual grammar but
// must never execute reductions, access the current entity or sample RNGs.
TEST_F(ParserExpressionsTest, SyntaxOnlyAcceptsGrammarWithoutEvaluatingFunctions) {
    genesyspp_driver driver(model, nullptr, false); // any RNG call would be unsafe
    const auto validation = driver.validateSyntax("unif(10,1) + norm(0,-1) + rnd + ident + tnow");
    EXPECT_TRUE(validation.isValid()) << validation.errorMessage;
    EXPECT_TRUE(validation.unresolvedIdentifiers.empty());
}

TEST_F(ParserExpressionsTest, SyntaxOnlyNeverAssignsToModelVariables) {
    auto* variable = new Variable(model, "ParserSyntaxVariable");
    ASSERT_NE(variable, nullptr);
    variable->setValue(42.0);

    genesyspp_driver driver(model, nullptr, false);
    const auto scalar = driver.validateSyntax("ParserSyntaxVariable = norm(0,1)");
    const auto indexed = driver.validateSyntax("ParserSyntaxVariable[1,2] = rnd");
    EXPECT_TRUE(scalar.isValid()) << scalar.errorMessage;
    EXPECT_TRUE(indexed.isValid()) << indexed.errorMessage;
    EXPECT_DOUBLE_EQ(variable->getValue(), 42.0);
    EXPECT_DOUBLE_EQ(variable->getValue("1,2"), 0.0);

    delete variable;
}

TEST_F(ParserExpressionsTest, SyntaxOnlyDoesNotRegisterReferedDataElements) {
    auto* variable = new Variable(model, "ParserSyntaxDependencyVariable");
    auto* attribute = new Attribute(model, "ParserSyntaxDependencyAttribute");
    ASSERT_NE(variable, nullptr);
    ASSERT_NE(attribute, nullptr);
    variable->setValue(8.0);

    genesyspp_driver driver(model, nullptr, false);
    driver.setRegisterReferedDataElements(true);

    const auto syntax = driver.validateSyntax(
        "ParserSyntaxDependencyVariable + ParserSyntaxDependencyAttribute");
    EXPECT_TRUE(syntax.isValid()) << syntax.errorMessage;
    ASSERT_NE(driver.getReferedDataElements(), nullptr);
    EXPECT_TRUE(driver.getReferedDataElements()->empty())
        << "Syntax validation must not register model-element references";

    // The previous setting must remain enabled: normal evaluation is still
    // expected to register dependencies for orphan-data-element analysis.
    EXPECT_TRUE(driver.getRegisterReferedDataElements());
    EXPECT_EQ(driver.parse_str("ParserSyntaxDependencyVariable + 1"), 0);
    EXPECT_DOUBLE_EQ(driver.getResult(), 9.0);

    const auto* references = driver.getReferedDataElements();
    const auto it = references->find(Util::TypeOf<Variable>());
    ASSERT_NE(it, references->end());
    ASSERT_NE(it->second, nullptr);
    EXPECT_NE(std::find(it->second->begin(), it->second->end(),
                        "ParserSyntaxDependencyVariable"), it->second->end());

    delete attribute;
    delete variable;
}

TEST_F(ParserExpressionsTest, SyntaxOnlyAcceptsDangerousArithmeticWithoutExecutingIt) {
    genesyspp_driver driver(model, nullptr, false);
    EXPECT_TRUE(driver.validateSyntax("1/0").isValid());
    EXPECT_TRUE(driver.validateSyntax("mod(5,0)").isValid());
}

TEST_F(ParserExpressionsTest, SyntaxOnlyReportsInvalidSyntaxAndCharacters) {
    genesyspp_driver driver(model, nullptr, false);
    for (const auto* expression : {"1+(", "norm(1)", "1+2)", "@"}) {
        const auto validation = driver.validateSyntax(expression);
        EXPECT_EQ(validation.status, ExpressionSyntaxValidation::Status::InvalidSyntax)
            << expression << ": " << validation.errorMessage;
        EXPECT_FALSE(validation.errorMessage.empty());
    }
}

TEST_F(ParserExpressionsTest, SyntaxOnlyDiagnosticsIncludeParserLocation) {
    genesyspp_driver driver(model, nullptr, false);
    const auto validation = driver.validateSyntax("1 + (");
    EXPECT_EQ(validation.status, ExpressionSyntaxValidation::Status::InvalidSyntax);
    EXPECT_NE(validation.errorMessage.find("line"), std::string::npos);
    EXPECT_NE(validation.errorMessage.find("column"), std::string::npos);
}

TEST_F(ParserExpressionsTest, SyntaxOnlySeparatesUnknownIdentifiersFromGrammarErrors) {
    genesyspp_driver driver(model, nullptr, false);
    const auto validation = driver.validateSyntax("ParserUnknownSymbol + 2");
    EXPECT_EQ(validation.status, ExpressionSyntaxValidation::Status::UnresolvedIdentifiers);
    ASSERT_EQ(validation.unresolvedIdentifiers.size(), 1u);
    EXPECT_EQ(validation.unresolvedIdentifiers.front(), "ParserUnknownSymbol");
    EXPECT_FALSE(validation.errorMessage.empty());
}

TEST_F(ParserExpressionsTest, SyntaxOnlyDoesNotNeedModelOrSamplerForPureExpressions) {
    genesyspp_driver driver(nullptr, nullptr, false);
    const auto validation = driver.validateSyntax("1 + exp(2) + rnd + tnow");
    EXPECT_TRUE(validation.isValid()) << validation.errorMessage;
}

TEST_F(ParserExpressionsTest, SyntaxOnlyRejectsBlankInput) {
    genesyspp_driver driver(model, nullptr, false);
    const auto validation = driver.validateSyntax(" \t\n ");
    EXPECT_EQ(validation.status, ExpressionSyntaxValidation::Status::InvalidSyntax);
    EXPECT_FALSE(validation.errorMessage.empty());
}

TEST_F(ParserExpressionsTest, SyntaxOnlyCanInspectAttributesWithoutCurrentEntity) {
    auto* attribute = new Attribute(model, "ParserSyntaxAttribute");
    ASSERT_NE(attribute, nullptr);
    genesyspp_driver driver(model, nullptr, false);
    const auto validation = driver.validateSyntax("ParserSyntaxAttribute[1,2] + 3");
    EXPECT_TRUE(validation.isValid()) << validation.errorMessage;
    delete attribute;
}

TEST_F(ParserExpressionsTest, SyntaxOnlyRestoresNormalEvaluationMode) {
    genesyspp_driver driver(model, nullptr, false);
    EXPECT_TRUE(driver.validateSyntax("1+2*3").isValid());
    EXPECT_EQ(driver.parse_str("1+2*3"), 0);
    EXPECT_DOUBLE_EQ(driver.getResult(), 7.0);
}
