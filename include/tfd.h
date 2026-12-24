// Total-order Forward Decomposition Algorithm
#pragma once

#include "planning_problem.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>

namespace tfd_cpp
{
    // Thrown when the search gets deeper than the limit given to TFD, which usually
    // means that a method keeps decomposing into itself.
    class SearchDepthExceeded : public std::runtime_error
    {
    public:
        explicit SearchDepthExceeded(std::size_t maxSearchDepth);
    };

    class TFD
    {
    public:
        using Plan = OperatorsWithParams;
        using RelevantMethods = PlanningProblem::RelevantMethods;
        using ApplicableOperators = PlanningProblem::ApplicableOperators;
        using Logger = std::function<void(const std::string& message)>;

        // Every decomposed method and every applied operator on the current branch is one level.
        static constexpr std::size_t DEFAULT_MAX_SEARCH_DEPTH = 20000;

        explicit TFD(const PlanningProblem& planningProblem, std::size_t maxSearchDepth = DEFAULT_MAX_SEARCH_DEPTH);
        ~TFD();

        // Receives a message for every step of the search. Nothing is logged by default.
        void SetLogger(const Logger& logger);

        // Returns std::nullopt if there is no plan, and an empty plan if there is nothing to do.
        // Throws SearchDepthExceeded if the search gets too deep.
        std::optional<Plan> FindPlan() const;

        // Same as FindPlan(), but returns an empty plan if there is no plan.
        Plan TryToPlan() const;

    private:
        const PlanningProblem m_planningProblem;
        const std::size_t m_maxSearchDepth;
        Logger m_logger;
    };
}
