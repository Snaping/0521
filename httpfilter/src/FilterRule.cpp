#include "FilterRule.h"
#include <algorithm>

FilterRule::FilterRule() : m_type(FilterType::All), m_enabled(true) {}

FilterRule::FilterRule(FilterType type, const std::string& value, bool enabled)
    : m_type(type), m_value(value), m_enabled(enabled) {}

bool FilterRule::match(const HttpTransaction& tx) const {
    if (!m_enabled) return true;

    switch (m_type) {
        case FilterType::All:
            return true;
        case FilterType::HostContains:
            return matchHostContains(tx);
        case FilterType::HostEquals:
            return matchHostEquals(tx);
        case FilterType::Method:
            return matchMethod(tx);
        case FilterType::StatusCode:
            return matchStatusCode(tx);
        case FilterType::StatusCodeRange:
            return matchStatusCodeRange(tx);
        case FilterType::UrlContains:
            return matchUrlContains(tx);
        case FilterType::ContentType:
            return matchContentType(tx);
        default:
            return true;
    }
}

bool FilterRule::matchHostContains(const HttpTransaction& tx) const {
    const std::string& host = tx.getHost();
    std::string hostLower = host;
    std::transform(hostLower.begin(), hostLower.end(), hostLower.begin(), ::tolower);
    std::string valueLower = m_value;
    std::transform(valueLower.begin(), valueLower.end(), valueLower.begin(), ::tolower);
    return hostLower.find(valueLower) != std::string::npos;
}

bool FilterRule::matchHostEquals(const HttpTransaction& tx) const {
    return _stricmp(tx.getHost().c_str(), m_value.c_str()) == 0;
}

bool FilterRule::matchMethod(const HttpTransaction& tx) const {
    return _stricmp(tx.getMethod().c_str(), m_value.c_str()) == 0;
}

bool FilterRule::matchStatusCode(const HttpTransaction& tx) const {
    if (!tx.hasResponse) return false;
    try {
        int code = std::stoi(m_value);
        return tx.getStatusCode() == code;
    } catch (...) {
        return false;
    }
}

bool FilterRule::matchStatusCodeRange(const HttpTransaction& tx) const {
    if (!tx.hasResponse) return false;
    size_t dash = m_value.find('-');
    if (dash == std::string::npos) return false;
    try {
        int min = std::stoi(m_value.substr(0, dash));
        int max = std::stoi(m_value.substr(dash + 1));
        int status = tx.getStatusCode();
        return status >= min && status <= max;
    } catch (...) {
        return false;
    }
}

bool FilterRule::matchUrlContains(const HttpTransaction& tx) const {
    std::string urlLower = tx.getUrl();
    std::transform(urlLower.begin(), urlLower.end(), urlLower.begin(), ::tolower);
    std::string valueLower = m_value;
    std::transform(valueLower.begin(), valueLower.end(), valueLower.begin(), ::tolower);
    return urlLower.find(valueLower) != std::string::npos;
}

bool FilterRule::matchContentType(const HttpTransaction& tx) const {
    if (!tx.hasResponse) return false;
    std::string ct = tx.getContentType();
    std::transform(ct.begin(), ct.end(), ct.begin(), ::tolower);
    std::string valueLower = m_value;
    std::transform(valueLower.begin(), valueLower.end(), valueLower.begin(), ::tolower);
    return ct.find(valueLower) != std::string::npos;
}

std::vector<FilterRule> FilterRule::createDefaultFilters() {
    std::vector<FilterRule> rules;
    rules.emplace_back(FilterType::All, "");
    return rules;
}

FilterManager& FilterManager::instance() {
    static FilterManager inst;
    return inst;
}

FilterManager::FilterManager() : m_enabled(true) {}

void FilterManager::addRule(const FilterRule& rule) {
    m_rules.push_back(rule);
}

void FilterManager::removeRule(size_t index) {
    if (index < m_rules.size()) {
        m_rules.erase(m_rules.begin() + index);
    }
}

void FilterManager::setRuleEnabled(size_t index, bool enabled) {
    if (index < m_rules.size()) {
        m_rules[index].setEnabled(enabled);
    }
}

void FilterManager::clear() {
    m_rules.clear();
}

bool FilterManager::matchFilters(const HttpTransaction& tx) const {
    if (!m_enabled || m_rules.empty()) return true;
    for (const auto& rule : m_rules) {
        if (rule.match(tx)) return true;
    }
    return false;
}
