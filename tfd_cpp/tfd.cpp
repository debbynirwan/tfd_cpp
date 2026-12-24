#include "tfd.h"

#include <deque>
#include <memory>
#include <vector>

namespace tfd_cpp
{
    namespace
    {
        // The remaining tasks form a linked list, so that branches of the search can share them.
        struct Agenda
        {
            Task task;
            const Agenda* next;
        };

        // A point in the search where one of several operators or methods has to be chosen.
        struct ChoicePoint
        {
            const Agenda* agenda;
            std::shared_ptr<const State> state;
            std::size_t nextAlternative;

            // Sizes to go back to before trying another alternative
            std::size_t planSize;
            std::size_t agendaSize;
        };
    }

    SearchDepthExceeded::SearchDepthExceeded(std::size_t maxSearchDepth) : 
        std::runtime_error("TFD search exceeded the maximum depth of " + std::to_string(maxSearchDepth)) {}

    TFD::TFD(const PlanningProblem& planningProblem, std::size_t maxSearchDepth) : 
        m_planningProblem(planningProblem),
        m_maxSearchDepth(maxSearchDepth) {}

    TFD::~TFD() {}

    void TFD::SetLogger(const Logger& logger)
    {
        m_logger = logger;
    }

    // Depth-first search with backtracking. It keeps its own stack instead of being recursive,
    // so that long plans cannot overflow the call stack.
    std::optional<TFD::Plan> TFD::FindPlan() const
    {
        const auto log = [this](const char* message, const std::string& taskName)
        {
            if (m_logger)
            {
                m_logger(message + taskName);
            }
        };

        const PlanningDomain& domain = m_planningProblem.GetPlanningDomain();
        Plan plan;
        std::deque<Agenda> agendas; // growing or shrinking at the end keeps pointers valid
        std::vector<ChoicePoint> choicePoints;

        agendas.push_back({m_planningProblem.GetTopLevelTask(), nullptr});
        choicePoints.push_back({&agendas.back(), 
                                std::make_shared<const State>(m_planningProblem.GetInitialState()), 
                                0, plan.size(), agendas.size()});

        while (not choicePoints.empty())
        {
            ChoicePoint& current = choicePoints.back();

            if (current.agenda == nullptr)
            {
                log("Found a plan", "");
                return plan;
            }

            if (choicePoints.size() > m_maxSearchDepth)
            {
                throw SearchDepthExceeded(m_maxSearchDepth);
            }

            // Undo what the previous alternative has added.
            while (plan.size() > current.planSize)
            {
                plan.pop_back();
            }
            while (agendas.size() > current.agendaSize)
            {
                agendas.pop_back();
            }

            const Task& task = current.agenda->task;
            std::optional<ChoicePoint> next;

            if (const Operators* operators = domain.FindOperators(task.taskName))
            {
                while (not next and current.nextAlternative < operators->size())
                {
                    const auto& chosenOperator = (*operators)[current.nextAlternative++];
                    if (auto newState = chosenOperator(*current.state, task.parameters))
                    {
                        log("Applying operator ", task.taskName);
                        plan.emplace_back(task, chosenOperator);
                        next = ChoicePoint{current.agenda->next, 
                                           std::make_shared<const State>(std::move(*newState)), 
                                           0, plan.size(), agendas.size()};
                    }
                }
            }
            else if (const Methods* methods = domain.FindMethods(task.taskName))
            {
                while (not next and current.nextAlternative < methods->size())
                {
                    const auto& chosenMethod = (*methods)[current.nextAlternative++];
                    if (auto subtasks = chosenMethod(*current.state, task.parameters))
                    {
                        log("Decomposing ", task.taskName);
                        const Agenda* agenda = current.agenda->next;
                        for (auto subtask = subtasks->rbegin(); subtask != subtasks->rend(); ++subtask)
                        {
                            agendas.push_back({std::move(*subtask), agenda});
                            agenda = &agendas.back();
                        }
                        next = ChoicePoint{agenda, current.state, 0, plan.size(), agendas.size()};
                    }
                }
            }
            else
            {
                log("No operator or method is defined for ", task.taskName);
            }

            if (next)
            {
                choicePoints.push_back(std::move(*next));
            }
            else
            {
                log("Backtracking from ", task.taskName);
                choicePoints.pop_back();
            }
        }

        log("There is no plan", "");
        return std::nullopt;
    }

    TFD::Plan TFD::TryToPlan() const
    {
        return FindPlan().value_or(Plan{});
    }
}
