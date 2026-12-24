#include "tfd.h"
#include "gtest/gtest.h"
#include <optional>
#include <any>
#include <functional>

namespace {
    std::optional<tfd_cpp::State> Operator(const tfd_cpp::State& state, const tfd_cpp::Parameters& parameters)
    {
        tfd_cpp::State newState(state);
        bool status = ! std::any_cast<bool>(state.data);
        newState.data = status;
        
        return newState;
    }

    std::optional<std::vector<tfd_cpp::Task>> Method(const tfd_cpp::State& state, const tfd_cpp::Parameters& parameters)
    {
        tfd_cpp::Task task;
        task.taskName = "TestOperator";
        task.parameters.push_back(true);
        std::vector<tfd_cpp::Task> subtasks{task};

        return subtasks;
    }

    std::optional<tfd_cpp::State> AlwaysApplicable(const tfd_cpp::State& state, const tfd_cpp::Parameters& parameters)
    {
        return state;
    }

    std::optional<tfd_cpp::State> NeverApplicable(const tfd_cpp::State& state, const tfd_cpp::Parameters& parameters)
    {
        return std::nullopt;
    }

    tfd_cpp::MethodFunction DecomposeInto(const std::vector<std::string>& taskNames)
    {
        std::vector<tfd_cpp::Task> subtasks;
        for (const auto& taskName : taskNames)
        {
            subtasks.push_back({taskName, {}});
        }

        return [subtasks](const tfd_cpp::State&, const tfd_cpp::Parameters&) { return std::make_optional(subtasks); };
    }

    std::vector<std::string> TaskNames(const tfd_cpp::TFD::Plan& plan)
    {
        std::vector<std::string> taskNames;
        for (const auto& operatorWithParams : plan)
        {
            taskNames.push_back(operatorWithParams.task.taskName);
        }

        return taskNames;
    }
}

struct TFDTest : public ::testing::Test
{
    TFDTest() : 
        planningDomain("TestDomain"),
        initialState{"TestDomain", false},
        topLevelTask{"TestMethod", {}}
    {
    }

    ~TFDTest() {}

    tfd_cpp::PlanningDomain planningDomain;
    tfd_cpp::State initialState; 
    tfd_cpp::Task topLevelTask;
};

TEST_F(TFDTest, TryToPlanSucceed)
{
    planningDomain.AddOperator("TestOperator", Operator);
    planningDomain.AddMethod("TestMethod", Method);

    tfd_cpp::PlanningProblem planningProblem(planningDomain, initialState, topLevelTask);
    tfd_cpp::TFD tfd(planningProblem);

    auto solutionPlan = tfd.TryToPlan();

    // check operator
    ASSERT_FALSE(solutionPlan.empty());
    ASSERT_EQ(1, solutionPlan.size());
    ASSERT_EQ("TestOperator", solutionPlan[0].task.taskName);

    // check parameter
    ASSERT_EQ(1, solutionPlan[0].task.parameters.size());
    ASSERT_NO_THROW(std::any_cast<bool>(solutionPlan[0].task.parameters[0]));
    ASSERT_EQ(true, std::any_cast<bool>(solutionPlan[0].task.parameters[0]));
}

TEST_F(TFDTest, TryToPlanFail)
{
    planningDomain.AddOperator("TestOperator", Operator);
    planningDomain.AddMethod("TestMethod", Method);

    tfd_cpp::Task task;
    task.taskName = "Random";

    tfd_cpp::PlanningProblem planningProblem(planningDomain, initialState, task);
    tfd_cpp::TFD tfd(planningProblem);

    auto solutionPlan = tfd.TryToPlan();
    ASSERT_TRUE(solutionPlan.empty());
}

TEST_F(TFDTest, FailedMethodLeavesNoOperatorsInPlan)
{
    planningDomain.AddOperator("Step", AlwaysApplicable);
    planningDomain.AddOperator("DeadEnd", NeverApplicable);
    planningDomain.AddOperator("Good", AlwaysApplicable);
    planningDomain.AddMethod("TestMethod", DecomposeInto({"Step", "Step", "DeadEnd"}));
    planningDomain.AddMethod("TestMethod", DecomposeInto({"Good"}));

    tfd_cpp::TFD tfd(tfd_cpp::PlanningProblem(planningDomain, initialState, topLevelTask));

    ASSERT_EQ(std::vector<std::string>({"Good"}), TaskNames(tfd.TryToPlan()));
}

TEST_F(TFDTest, FailedOperatorIsReplacedByAlternative)
{
    // Both operators apply, but only the second one makes "NeedsTrue" applicable.
    planningDomain.AddOperator("Set", AlwaysApplicable);
    planningDomain.AddOperator("Set", Operator);
    planningDomain.AddOperator("NeedsTrue", [](const tfd_cpp::State& state, const tfd_cpp::Parameters&)
    {
        return std::any_cast<bool>(state.data) ? std::make_optional(state) : std::nullopt;
    });
    planningDomain.AddMethod("TestMethod", DecomposeInto({"Set", "NeedsTrue"}));

    tfd_cpp::TFD tfd(tfd_cpp::PlanningProblem(planningDomain, initialState, topLevelTask));

    ASSERT_EQ(std::vector<std::string>({"Set", "NeedsTrue"}), TaskNames(tfd.TryToPlan()));
}

TEST_F(TFDTest, MethodWithoutSubtasksSucceeds)
{
    planningDomain.AddOperator("Step", AlwaysApplicable);
    planningDomain.AddMethod("AlreadyDone", DecomposeInto({}));
    planningDomain.AddMethod("TestMethod", DecomposeInto({"Step", "AlreadyDone", "Step"}));

    tfd_cpp::TFD tfd(tfd_cpp::PlanningProblem(planningDomain, initialState, topLevelTask));

    ASSERT_EQ(std::vector<std::string>({"Step", "Step"}), TaskNames(tfd.TryToPlan()));
}

TEST_F(TFDTest, FindPlanDistinguishesEmptyPlanFromNoPlan)
{
    planningDomain.AddOperator("DeadEnd", NeverApplicable);
    planningDomain.AddMethod("AlreadyDone", DecomposeInto({}));

    tfd_cpp::TFD nothingToDo(tfd_cpp::PlanningProblem(planningDomain, initialState, {"AlreadyDone", {}}));
    auto solutionPlan = nothingToDo.FindPlan();
    ASSERT_TRUE(solutionPlan.has_value());
    ASSERT_TRUE(solutionPlan->empty());

    tfd_cpp::TFD impossible(tfd_cpp::PlanningProblem(planningDomain, initialState, {"DeadEnd", {}}));
    ASSERT_FALSE(impossible.FindPlan().has_value());
}

TEST_F(TFDTest, EndlessRecursionThrows)
{
    planningDomain.AddMethod("TestMethod", DecomposeInto({"TestMethod"}));

    tfd_cpp::TFD tfd(tfd_cpp::PlanningProblem(planningDomain, initialState, topLevelTask));

    ASSERT_THROW(tfd.FindPlan(), tfd_cpp::SearchDepthExceeded);
    ASSERT_THROW(tfd.TryToPlan(), tfd_cpp::SearchDepthExceeded);
}

TEST_F(TFDTest, MaxSearchDepthIsConfigurable)
{
    // One level for the method and one for each of the two operators.
    planningDomain.AddOperator("Step", AlwaysApplicable);
    planningDomain.AddMethod("TestMethod", DecomposeInto({"Step", "Step"}));
    tfd_cpp::PlanningProblem planningProblem(planningDomain, initialState, topLevelTask);

    ASSERT_EQ(2, tfd_cpp::TFD(planningProblem, 3).TryToPlan().size());
    ASSERT_THROW(tfd_cpp::TFD(planningProblem, 2).TryToPlan(), tfd_cpp::SearchDepthExceeded);
}

TEST_F(TFDTest, SubtasksRunFromFirstToLast)
{
    planningDomain.AddOperator("A", AlwaysApplicable);
    planningDomain.AddOperator("B", AlwaysApplicable);
    planningDomain.AddOperator("C", AlwaysApplicable);
    planningDomain.AddMethod("Inner", DecomposeInto({"A", "B"}));
    planningDomain.AddMethod("TestMethod", DecomposeInto({"Inner", "C"}));

    tfd_cpp::TFD tfd(tfd_cpp::PlanningProblem(planningDomain, initialState, topLevelTask));

    ASSERT_EQ(std::vector<std::string>({"A", "B", "C"}), TaskNames(tfd.TryToPlan()));
}

TEST_F(TFDTest, BacktracksAcrossSeveralLevels)
{
    // "Set" succeeds without changing the state first, which only fails after "Inner" is done.
    planningDomain.AddOperator("Set", AlwaysApplicable);
    planningDomain.AddOperator("Set", Operator);
    planningDomain.AddOperator("Step", AlwaysApplicable);
    planningDomain.AddOperator("NeedsTrue", [](const tfd_cpp::State& state, const tfd_cpp::Parameters&)
    {
        return std::any_cast<bool>(state.data) ? std::make_optional(state) : std::nullopt;
    });
    planningDomain.AddMethod("Inner", DecomposeInto({"Set", "Step"}));
    planningDomain.AddMethod("TestMethod", DecomposeInto({"Inner", "Step", "NeedsTrue"}));

    tfd_cpp::TFD tfd(tfd_cpp::PlanningProblem(planningDomain, initialState, topLevelTask));

    ASSERT_EQ(std::vector<std::string>({"Set", "Step", "Step", "NeedsTrue"}), TaskNames(tfd.TryToPlan()));
}

TEST_F(TFDTest, OperatorsAndMethodsRunOncePerStep)
{
    int operatorCalls = 0;
    int methodCalls = 0;
    planningDomain.AddOperator("Step", [&](const tfd_cpp::State& state, const tfd_cpp::Parameters&)
    {
        ++operatorCalls;
        return std::make_optional(state);
    });
    planningDomain.AddMethod("TestMethod", [&](const tfd_cpp::State&, const tfd_cpp::Parameters&)
    {
        ++methodCalls;
        return std::make_optional(std::vector<tfd_cpp::Task>{{"Step", {}}, {"Step", {}}});
    });

    tfd_cpp::TFD tfd(tfd_cpp::PlanningProblem(planningDomain, initialState, topLevelTask));

    ASSERT_EQ(2, tfd.TryToPlan().size());
    ASSERT_EQ(2, operatorCalls);
    ASSERT_EQ(1, methodCalls);
}

TEST_F(TFDTest, LongPlansDoNotOverflowTheStack)
{
    const std::size_t length = 50000;
    planningDomain.AddOperator("Step", AlwaysApplicable);
    planningDomain.AddMethod("TestMethod", DecomposeInto(std::vector<std::string>(length, "Step")));

    tfd_cpp::TFD tfd(tfd_cpp::PlanningProblem(planningDomain, initialState, topLevelTask), length + 1);

    ASSERT_EQ(length, tfd.TryToPlan().size());
}

TEST_F(TFDTest, LogsOnlyToTheGivenLogger)
{
    planningDomain.AddOperator("Step", AlwaysApplicable);
    planningDomain.AddMethod("TestMethod", DecomposeInto({"Step"}));

    tfd_cpp::TFD tfd(tfd_cpp::PlanningProblem(planningDomain, initialState, topLevelTask));
    std::vector<std::string> messages;
    tfd.SetLogger([&](const std::string& message) { messages.push_back(message); });
    tfd.TryToPlan();

    ASSERT_EQ(std::vector<std::string>({"Decomposing TestMethod", "Applying operator Step", "Found a plan"}), messages);
}
