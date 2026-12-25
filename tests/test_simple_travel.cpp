#include "simple_travel_problem.h"
#include "tfd.h"
#include "gtest/gtest.h"
#include <any>

using simple_travel::SimpleTravelState;

namespace {
    tfd_cpp::State MakeState(double cash, double owe)
    {
        return {DOMAIN_NAME, SimpleTravelState({{"me", "home"}, {"taxi", "home"}}, 
                                               {{"me", cash}}, 
                                               {{"me", owe}}, 
                                               {{"home", {{"park", 8}}}})};
    }

    const auto ME = SimpleTravelState::Object("me");
    const auto TAXI = SimpleTravelState::Object("taxi");
}

TEST(SimpleTravelTest, PlanCanBeExecuted)
{
    tfd_cpp::Task task{TRAVEL, {ME, TAXI, SimpleTravelState::Location("home"), SimpleTravelState::Location("park")}};
    const auto planningProblem = simple_travel::CreatePlanningProblem(task);

    const auto plan = tfd_cpp::TFD(planningProblem).FindPlan();
    ASSERT_TRUE(plan.has_value());
    ASSERT_EQ(3, plan->size());

    auto state = planningProblem.GetInitialState();
    for (const auto& step : *plan)
    {
        auto newState = step.func(state, step.task.parameters);
        ASSERT_TRUE(newState.has_value()) << step.task.taskName;
        state = *newState;
    }

    const auto result = std::any_cast<SimpleTravelState>(state.data);
    ASSERT_EQ("park", result.LocationOf("me"));
    ASSERT_DOUBLE_EQ(20 - 5.5, result.CashOwnedBy("me").value());
    ASSERT_DOUBLE_EQ(0, result.Owe("me").value());
}

TEST(SimpleTravelTest, PayDriverNeedsEnoughCash)
{
    ASSERT_TRUE(simple_travel::PayDriver(MakeState(5.5, 5.5), {ME}));
    ASSERT_FALSE(simple_travel::PayDriver(MakeState(5, 5.5), {ME}));
}

TEST(SimpleTravelTest, RideTaxiNeedsKnownDistance)
{
    const auto home = SimpleTravelState::Location("home");

    ASSERT_TRUE(simple_travel::RideTaxi(MakeState(20, 0), {ME, TAXI, home, SimpleTravelState::Location("park")}));
    ASSERT_FALSE(simple_travel::RideTaxi(MakeState(20, 0), {ME, TAXI, home, SimpleTravelState::Location("mars")}));
}

TEST(SimpleTravelTest, CallTaxiNeedsKnownPerson)
{
    ASSERT_FALSE(simple_travel::CallTaxi(MakeState(20, 0), {SimpleTravelState::Object("stranger"), TAXI}));
}
