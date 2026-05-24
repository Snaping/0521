#include "FilterRule.h"
#include <fstream>
#include <sstream>
#include <algorithm>

FilterRuleManager::FilterRuleManager() = default;

FilterRuleManager::~FilterRuleManager() = default;

FilterRuleManager& FilterRuleManager::GetInstance() {
    static FilterRuleManager instance;
    return instance;
}

std::wstring FilterRuleManager::GenerateRuleId() {
    static ULONGLONG counter = 0;
    std::wstringstream ss;
    ss << L"RULE_" << GetTickCount64() << L"_" << counter++;
    return ss.str();
}

bool FilterRuleManager::AddRule(const FilterRuleItem& rule) {
    std::lock_guard<std::mutex> lock(mutex_);

    FilterRuleItem newRule = rule;
    if (newRule.id.empty()) {
        newRule.id = GenerateRuleId();
    }

    for (const auto& r : rules_) {
        if (r.id == newRule.id) {
            return false;
        }
    }

    rules_.push_back(newRule);
    return true;
}

bool FilterRuleManager::RemoveRule(const std::wstring& id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = std::find_if(rules_.begin(), rules_.end(),
        [&id](const FilterRuleItem& rule) { return rule.id == id; });

    if (it == rules_.end()) {
        return false;
    }

    rules_.erase(it);
    return true;
}

bool FilterRuleManager::UpdateRule(const std::wstring& id, const FilterRuleItem& rule) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = std::find_if(rules_.begin(), rules_.end(),
        [&id](const FilterRuleItem& r) { return r.id == id; });

    if (it == rules_.end()) {
        return false;
    }

    FilterRuleItem updatedRule = rule;
    updatedRule.id = id;
    *it = updatedRule;
    return true;
}

FilterRuleItem* FilterRuleManager::GetRule(const std::wstring& id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = std::find_if(rules_.begin(), rules_.end(),
        [&id](const FilterRuleItem& rule) { return rule.id == id; });

    if (it == rules_.end()) {
        return nullptr;
    }

    return &(*it);
}

std::vector<FilterRuleItem> FilterRuleManager::GetAllRules() {
    std::lock_guard<std::mutex> lock(mutex_);
    return rules_;
}

std::vector<FilterRuleItem> FilterRuleManager::GetEnabledRules() {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<FilterRuleItem> result;
    for (const auto& rule : rules_) {
        if (rule.isEnabled) {
            result.push_back(rule);
        }
    }
    return result;
}

bool FilterRuleManager::MatchCondition(const FilterRuleItem& rule, const NotificationItem& notification) {
    switch (rule.condition) {
    case FilterCondition::AppName:
        if (rule.useRegex) {
            try {
                std::wregex pattern(rule.pattern);
                return std::regex_search(notification.sourceApp, pattern);
            } catch (...) {
                return false;
            }
        } else {
            return _wcsicmp(notification.sourceApp.c_str(), rule.pattern.c_str()) == 0;
        }

    case FilterCondition::TitleContains:
        if (rule.useRegex) {
            try {
                std::wregex pattern(rule.pattern);
                return std::regex_search(notification.title, pattern);
            } catch (...) {
                return false;
            }
        } else {
            return notification.title.find(rule.pattern) != std::wstring::npos;
        }

    case FilterCondition::MessageContains:
        if (rule.useRegex) {
            try {
                std::wregex pattern(rule.pattern);
                return std::regex_search(notification.message, pattern);
            } catch (...) {
                return false;
            }
        } else {
            return notification.message.find(rule.pattern) != std::wstring::npos;
        }

    case FilterCondition::PriorityAbove:
        return static_cast<int>(notification.priority) >= rule.priority;

    case FilterCondition::PriorityBelow:
        return static_cast<int>(notification.priority) <= rule.priority;

    case FilterCondition::TypeIs:
        return static_cast<int>(notification.type) == rule.priority;

    case FilterCondition::TimeAfter:
    case FilterCondition::TimeBefore:
        return true;

    default:
        return false;
    }
}

bool FilterRuleManager::ShouldProcessNotification(const NotificationItem& notification) {
    std::lock_guard<std::mutex> lock(mutex_);

    for (const auto& rule : rules_) {
        if (rule.isEnabled && rule.action == FilterAction::Block) {
            if (MatchCondition(rule, notification)) {
                return false;
            }
        }
    }
    return true;
}

FilterAction FilterRuleManager::GetActionForNotification(const NotificationItem& notification) {
    std::lock_guard<std::mutex> lock(mutex_);

    FilterAction result = FilterAction::Allow;

    for (const auto& rule : rules_) {
        if (rule.isEnabled && MatchCondition(rule, notification)) {
            if (rule.action == FilterAction::Block) {
                return FilterAction::Block;
            }
            result = rule.action;
        }
    }

    return result;
}

NotificationItem FilterRuleManager::ApplyFilters(const NotificationItem& notification) {
    std::lock_guard<std::mutex> lock(mutex_);

    NotificationItem result = notification;

    for (const auto& rule : rules_) {
        if (rule.isEnabled && MatchCondition(rule, notification)) {
            switch (rule.action) {
            case FilterAction::MarkAsRead:
                result.isRead = true;
                break;
            case FilterAction::HighPriority:
                result.priority = NotificationPriority::High;
                break;
            case FilterAction::LowPriority:
                result.priority = NotificationPriority::Low;
                break;
            default:
                break;
            }
        }
    }

    return result;
}

void FilterRuleManager::EnableRule(const std::wstring& id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = std::find_if(rules_.begin(), rules_.end(),
        [&id](const FilterRuleItem& rule) { return rule.id == id; });

    if (it != rules_.end()) {
        it->isEnabled = true;
    }
}

void FilterRuleManager::DisableRule(const std::wstring& id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = std::find_if(rules_.begin(), rules_.end(),
        [&id](const FilterRuleItem& rule) { return rule.id == id; });

    if (it != rules_.end()) {
        it->isEnabled = false;
    }
}

bool FilterRuleManager::SaveRules(const std::wstring& filePath) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::wofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    file << rules_.size() << std::endl;

    for (const auto& rule : rules_) {
        file << rule.id << L"|"
             << rule.name << L"|"
             << (rule.isEnabled ? 1 : 0) << L"|"
             << static_cast<int>(rule.action) << L"|"
             << static_cast<int>(rule.condition) << L"|"
             << rule.pattern << L"|"
             << (rule.useRegex ? 1 : 0) << L"|"
             << rule.priority << std::endl;
    }

    file.close();
    return true;
}

bool FilterRuleManager::LoadRules(const std::wstring& filePath) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::wifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    rules_.clear();

    size_t count = 0;
    file >> count;
    file.ignore();

    for (size_t i = 0; i < count; i++) {
        std::wstring line;
        std::getline(file, line);

        std::vector<std::wstring> parts;
        size_t pos = 0;
        std::wstring token;
        size_t fieldCount = 0;

        while (fieldCount < 7 && (pos = line.find(L'|')) != std::wstring::npos) {
            token = line.substr(0, pos);
            parts.push_back(token);
            line.erase(0, pos + 1);
            fieldCount++;
        }
        parts.push_back(line);

        if (parts.size() >= 8) {
            FilterRuleItem rule;
            rule.id = parts[0];
            rule.name = parts[1];
            rule.isEnabled = (parts[2] == L"1");
            rule.action = static_cast<FilterAction>(std::stoi(parts[3]));
            rule.condition = static_cast<FilterCondition>(std::stoi(parts[4]));
            rule.pattern = parts[5];
            rule.useRegex = (parts[6] == L"1");
            rule.priority = std::stoi(parts[7]);

            rules_.push_back(rule);
        }
    }

    file.close();
    return true;
}
