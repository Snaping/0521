#pragma once
#include "Common.h"

enum class FilterType {
    All,
    HostContains,
    HostEquals,
    Method,
    StatusCode,
    StatusCodeRange,
    UrlContains,
    ContentType
};

class FilterRule {
public:
    FilterRule();
    FilterRule(FilterType type, const std::string& value, bool enabled = true);

    bool match(const HttpTransaction& tx) const;

    FilterType getType() const { return m_type; }
    std::string getValue() const { return m_value; }
    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled) { m_enabled = enabled; }

    static std::vector<FilterRule> createDefaultFilters();

private:
    FilterType m_type;
    std::string m_value;
    bool m_enabled;

    bool matchHostContains(const HttpTransaction& tx) const;
    bool matchHostEquals(const HttpTransaction& tx) const;
    bool matchMethod(const HttpTransaction& tx) const;
    bool matchStatusCode(const HttpTransaction& tx) const;
    bool matchStatusCodeRange(const HttpTransaction& tx) const;
    bool matchUrlContains(const HttpTransaction& tx) const;
    bool matchContentType(const HttpTransaction& tx) const;
};

class FilterManager {
public:
    static FilterManager& instance();

    void addRule(const FilterRule& rule);
    void removeRule(size_t index);
    void setRuleEnabled(size_t index, bool enabled);
    void clear();

    bool matchFilters(const HttpTransaction& tx) const;
    const std::vector<FilterRule>& getRules() const { return m_rules; }
    size_t getRuleCount() const { return m_rules.size(); }

    void setEnabled(bool enabled) { m_enabled = enabled; }
    bool isEnabled() const { return m_enabled; }

private:
    FilterManager();
    std::vector<FilterRule> m_rules;
    bool m_enabled;
};
