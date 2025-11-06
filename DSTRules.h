/**
 * DSTRules.h
 *
 * Daylight Saving Time rules and detection for weather station
 * Automatically adjusts timezone offset based on current date
 * Supports major DST regions worldwide
 */

#ifndef DST_RULES_H
#define DST_RULES_H

#include <Arduino.h>
#include <time.h>

/**
 * DST Rule structure
 * Defines when DST starts and ends for a region
 */
struct DSTRule {
    const char* timezone_name;      // Timezone identifier (e.g., "America/New_York")
    int base_offset_seconds;        // Base UTC offset without DST (in seconds)
    int dst_offset_seconds;         // UTC offset during DST (in seconds)
    uint8_t dst_start_month;        // Month DST starts (1-12)
    uint8_t dst_start_day_type;     // 0=fixed date, 1=nth weekday (e.g., 2nd Sunday)
    uint8_t dst_start_week;         // Week number (1-4, 0=last) when day_type=1
    uint8_t dst_start_weekday;      // Weekday (0=Sunday, 6=Saturday) when day_type=1
    uint8_t dst_end_month;          // Month DST ends (1-12)
    uint8_t dst_end_day_type;       // 0=fixed date, 1=nth weekday
    uint8_t dst_end_week;           // Week number (1-4, 0=last)
    uint8_t dst_end_weekday;        // Weekday (0=Sunday, 6=Saturday)
};

/**
 * DST Detection Engine
 * Handles DST calculations and automatic offset detection
 */
class DSTDetector {
public:
    /**
     * Check if a given date is in DST period
     * @param rule DST rule for the timezone
     * @param year Current year
     * @param month Current month (1-12)
     * @param day Current day (1-31)
     * @return true if in DST period, false otherwise
     */
    static bool isInDST(const DSTRule& rule, uint16_t year, uint8_t month, uint8_t day);

    /**
     * Get effective timezone offset including DST
     * @param rule DST rule for the timezone
     * @param year Current year
     * @param month Current month (1-12)
     * @param day Current day (1-31)
     * @return Effective offset in seconds
     */
    static int getEffectiveOffset(const DSTRule& rule, uint16_t year, uint8_t month, uint8_t day);

    /**
     * Find DST rule by timezone name
     * @param timezone_name Timezone identifier
     * @return Pointer to DSTRule or nullptr if not found
     */
    static const DSTRule* findDSTRule(const char* timezone_name);

    /**
     * Get DST rule by index
     * @param index Index in DST rules table
     * @return Pointer to DSTRule or nullptr if invalid index
     */
    static const DSTRule* getDSTRuleByIndex(uint8_t index);

    /**
     * Get number of available DST rules
     * @return Count of DST rules in database
     */
    static uint8_t getDSTRuleCount();

private:
    /**
     * Calculate nth occurrence of a weekday in a month
     * @param year Year
     * @param month Month (1-12)
     * @param week Week number (1-4, 0=last)
     * @param weekday Weekday (0=Sunday, 6=Saturday)
     * @return Day of month (1-31)
     */
    static uint8_t getNthWeekday(uint16_t year, uint8_t month, uint8_t week, uint8_t weekday);

    /**
     * Get day of week for a date (0=Sunday, 6=Saturday)
     * Uses Zeller's congruence algorithm
     */
    static uint8_t getDayOfWeek(uint16_t year, uint8_t month, uint8_t day);

    /**
     * Check if year is leap year
     */
    static bool isLeapYear(uint16_t year);

    /**
     * Get days in month
     */
    static uint8_t getDaysInMonth(uint16_t year, uint8_t month);
};

/**
 * DST Rules Database
 * Contains DST rules for major regions worldwide
 */
namespace DSTDatabase {
    // North America
    constexpr DSTRule US_Eastern = {
        "America/New_York",
        -18000,  // EST: UTC-5
        -14400,  // EDT: UTC-4
        3,       // March
        1, 2, 0, // 2nd Sunday (day_type=1, week=2, weekday=0)
        11,      // November
        1, 1, 0  // 1st Sunday
    };

    constexpr DSTRule US_Central = {
        "America/Chicago",
        -21600,  // CST: UTC-6
        -18000,  // CDT: UTC-5
        3, 1, 2, 0,
        11, 1, 1, 0
    };

    constexpr DSTRule US_Mountain = {
        "America/Denver",
        -25200,  // MST: UTC-7
        -21600,  // MDT: UTC-6
        3, 1, 2, 0,
        11, 1, 1, 0
    };

    constexpr DSTRule US_Pacific = {
        "America/Los_Angeles",
        -28800,  // PST: UTC-8
        -25200,  // PDT: UTC-7
        3, 1, 2, 0,
        11, 1, 1, 0
    };

    constexpr DSTRule Canada_Eastern = {
        "America/Toronto",
        -18000,  // EST: UTC-5
        -14400,  // EDT: UTC-4
        3, 1, 2, 0,
        11, 1, 1, 0
    };

    // Europe
    constexpr DSTRule Europe_London = {
        "Europe/London",
        0,       // GMT: UTC+0
        3600,    // BST: UTC+1
        3, 1, 0, 0, // Last Sunday in March
        10, 1, 0, 0 // Last Sunday in October
    };

    constexpr DSTRule Europe_Paris = {
        "Europe/Paris",
        3600,    // CET: UTC+1
        7200,    // CEST: UTC+2
        3, 1, 0, 0,
        10, 1, 0, 0
    };

    constexpr DSTRule Europe_Berlin = {
        "Europe/Berlin",
        3600,    // CET: UTC+1
        7200,    // CEST: UTC+2
        3, 1, 0, 0,
        10, 1, 0, 0
    };

    constexpr DSTRule Europe_Athens = {
        "Europe/Athens",
        7200,    // EET: UTC+2
        10800,   // EEST: UTC+3
        3, 1, 0, 0,
        10, 1, 0, 0
    };

    // South America
    constexpr DSTRule Brazil_SaoPaulo = {
        "America/Sao_Paulo",
        -10800,  // BRT: UTC-3
        -7200,   // BRST: UTC-2
        10, 1, 0, 0, // October to February (Southern Hemisphere)
        2, 1, 0, 0
    };

    constexpr DSTRule Argentina_Buenos_Aires = {
        "America/Argentina/Buenos_Aires",
        -10800,  // ART: UTC-3 (Argentina doesn't always use DST, simplified)
        -10800,  // No DST
        1, 1, 0, 0,
        1, 1, 0, 0
    };

    // Australia
    constexpr DSTRule Australia_Sydney = {
        "Australia/Sydney",
        36000,   // AEST: UTC+10
        39600,   // AEDT: UTC+11
        10, 1, 0, 0, // October to April (Southern Hemisphere)
        4, 1, 0, 0
    };

    constexpr DSTRule Australia_Melbourne = {
        "Australia/Melbourne",
        36000,   // AEST: UTC+10
        39600,   // AEDT: UTC+11
        10, 1, 0, 0,
        4, 1, 0, 0
    };

    // New Zealand
    constexpr DSTRule NewZealand_Auckland = {
        "Pacific/Auckland",
        43200,   // NZST: UTC+12
        46800,   // NZDT: UTC+13
        9, 1, 0, 0,  // September (4th Sunday) to April (1st Sunday)
        4, 1, 1, 0
    };

    // List of all DST rules
    constexpr DSTRule ALL_RULES[] = {
        US_Eastern,
        US_Central,
        US_Mountain,
        US_Pacific,
        Canada_Eastern,
        Europe_London,
        Europe_Paris,
        Europe_Berlin,
        Europe_Athens,
        Brazil_SaoPaulo,
        // Argentina_Buenos_Aires, // No DST
        Australia_Sydney,
        Australia_Melbourne,
        NewZealand_Auckland
    };

    constexpr uint8_t RULE_COUNT = sizeof(ALL_RULES) / sizeof(DSTRule);
}

#endif // DST_RULES_H
