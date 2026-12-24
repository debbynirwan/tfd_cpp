#include "planning_domain.h"

#include <stdexcept>

namespace tfd_cpp {

    PlanningDomain::PlanningDomain(const std::string& domainName) : 
        m_domainName(domainName) {}

    PlanningDomain::~PlanningDomain() {}

    void PlanningDomain::AddOperator(const std::string& taskName, const OperatorFunction& operatorFunc)
    {
        if (TaskIsMethod(taskName))
        {
            throw std::invalid_argument(taskName + " is already the name of a method");
        }

        m_operatorTable[taskName].push_back(operatorFunc);
    }

    void PlanningDomain::AddMethod(const std::string& taskName, const MethodFunction& methodFunc)
    {
        if (TaskIsOperator(taskName))
        {
            throw std::invalid_argument(taskName + " is already the name of an operator");
        }

        m_methodTable[taskName].push_back(methodFunc);
    }

    std::optional<OperatorsWithParams> PlanningDomain::GetApplicableOperators(const State& currentState, const Task& task) const
    {
        OperatorsWithParams operatorsWithParams;

        if (m_operatorTable.empty())
        {
            return std::nullopt;
        }

        if (const auto* operators = FindOperators(task.taskName))
        {
            for (const auto& _operator : *operators)
            {
                if (_operator(currentState, task.parameters))
                {
                    operatorsWithParams.emplace_back(task, _operator);
                }
            }
        }

        return operatorsWithParams;
    }

    std::optional<MethodsWithParams> PlanningDomain::GetRelevantMethods(const State& currentState, const Task& task) const
    {
        MethodsWithParams methodsWithParams;

        if (m_methodTable.empty())
        {
            return std::nullopt;
        }
        
        if (const auto* methods = FindMethods(task.taskName))
        {
            for (const auto& method : *methods)
            {
                if (method(currentState, task.parameters))
                {
                    methodsWithParams.emplace_back(task, method);
                }
            }
        }

        return methodsWithParams;
    }

    const Operators* PlanningDomain::FindOperators(const std::string& taskName) const
    {
        const auto operators = m_operatorTable.find(taskName);
        return operators == m_operatorTable.end() ? nullptr : &operators->second;
    }

    const Methods* PlanningDomain::FindMethods(const std::string& taskName) const
    {
        const auto methods = m_methodTable.find(taskName);
        return methods == m_methodTable.end() ? nullptr : &methods->second;
    }

    bool PlanningDomain::TaskIsOperator(const std::string& taskName) const
    {
        return FindOperators(taskName) != nullptr;
    }

    bool PlanningDomain::TaskIsMethod(const std::string& taskName) const
    {
        return FindMethods(taskName) != nullptr;
    }

    std::ostream& operator<<(std::ostream& os, const Task& task)
    {
        os << task.taskName << " with " << task.parameters.size() << " parameters.";
        return os;
    }

    std::ostream& operator<<(std::ostream& os, const State& state)
    {
        os << "State variable for: " << state.domainName << "\n";
        return os;
    }

}
