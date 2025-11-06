/**
 * DSTRules.cpp
 *
 * Implementation of DST detection and timezone offset calculation
 */

#include "DSTRules.h"

/**
 * Check if year is leap year
 */
bool DSTDetector::isLeapYear(uint16_t year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

/**
 * Get days in a month
 */
uint8_t DSTDetector::getDaysInMonth(uint16_t year, uint8_t month) {
    static const uint8_t days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month < 1 || month > 12) return 0;

    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month];
}

/**
 * Get day of week using Zeller's congruence
 * 0=Sunday, 1=Monday, ..., 6=Saturday
 */
uint8_t DSTDetector::getDayOfWeek(uint16_t year, uint8_t month, uint8_t day) {
    // Adjust for Zeller's formula (Jan/Feb are months 13/14 of previous year)
    if (month < 3) {
        month += 12;
        year--;
    }

    uint16_t q = day;
    uint16_t m = month;
    uint16_t k = year % 100;
    uint16_t j = year / 100;

    uint16_t h = (q + (13 * (m + 1)) / 5 + k + k / 4 + j / 4 - 2 * j) % 7;

    // Convert from Zeller (0=Sat) to standard (0=Sun)
    return (h + 6) % 7;
}

/**
 * Calculate nth occurrence of a weekday in a month
 * week: 1-4 for 1st-4th occurrence, 0 for last occurrence
 * weekday: 0=Sunday, 6=Saturday
 */
uint8_t DSTDetector::getNthWeekday(uint16_t year, uint8_t month, uint8_t week, uint8_t weekday) {
    uint8_t daysInMonth = getDaysInMonth(year, month);

    if (week == 0) {
        // Find last occurrence of weekday in month
        for (int8_t day = daysInMonth; day >= 1; day--) {
            if (getDayOfWeek(year, month, day) == weekday) {
                return day;
            }
        }
    } else {
        // Find nth occurrence
        uint8_t count = 0;
        for (uint8_t day = 1; day <= daysInMonth; day++) {
            if (getDayOfWeek(year, month, day) == weekday) {
                count++;
                if (count == week) {
                    return day;
                }
            }
        }
    }

    return 1; // Fallback (shouldn't happen)
}

/**
 * Check if a given date is in DST period
 */
bool DSTDetector::isInDST(const DSTRule& rule, uint16_t year, uint8_t month, uint8_t day) {
    // Get start date
    uint8_t startDay = rule.dst_start_day_type == 1
        ? getNthWeekday(year, rule.dst_start_month, rule.dst_start_week, rule.dst_start_weekday)
        : rule.dst_start_day_type;

    // Get end date
    uint8_t endDay = rule.dst_end_day_type == 1
        ? getNthWeekday(year, rule.dst_end_month, rule.dst_end_week, rule.dst_end_weekday)
        : rule.dst_end_day_type;

    // Handle Southern Hemisphere (end month < start month)
    if (rule.dst_end_month < rule.dst_start_month) {
        // DST wraps around year (e.g., Oct-Apr for Australia)
        bool afterStart = (month > rule.dst_start_month) ||
                         (month == rule.dst_start_month && day >= startDay);
        bool beforeEnd = (month < rule.dst_end_month) ||
                        (month == rule.dst_end_month && day < endDay);
        return afterStart || beforeEnd;
    } else {
        // Normal Northern Hemisphere (start month < end month)
        bool afterStart = (month > rule.dst_start_month) ||
                         (month == rule.dst_start_month && day >= startDay);
        bool beforeEnd = (month < rule.dst_end_month) ||
                        (month == rule.dst_end_month && day < endDay);
        return afterStart && beforeEnd;
    }
}

/**
 * Get effective timezone offset including DST
 */
int DSTDetector::getEffectiveOffset(const DSTRule& rule, uint16_t year, uint8_t month, uint8_t day) {
    if (isInDST(rule, year, month, day)) {
        return rule.dst_offset_seconds;
    } else {
        return rule.base_offset_seconds;
    }
}

/**
 * Find DST rule by timezone name
 */
const DSTRule* DSTDetector::findDSTRule(const char* timezone_name) {
    for (uint8_t i = 0; i < DSTDatabase::RULE_COUNT; i++) {
        if (strcmp(DSTDatabase::ALL_RULES[i].timezone_name, timezone_name) == 0) {
            return &DSTDatabase::ALL_RULES[i];
        }
    }
    return nullptr;
}

/**
 * Get DST rule by index
 */
const DSTRule* DSTDetector::getDSTRuleByIndex(uint8_t index) {
    if (index < DSTDatabase::RULE_COUNT) {
        return &DSTDatabase::ALL_RULES[index];
    }
    return nullptr;
}

/**
 * Get count of DST rules
 */
uint8_t DSTDetector::getDSTRuleCount() {
    return DSTDatabase::RULE_COUNT;
}
