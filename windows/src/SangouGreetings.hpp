#pragma once

#include "WeeklyGreetings.hpp"

#include <array>
#include <cstdint>
#include <ctime>
#include <optional>
#include <random>
#include <string>
#include <string_view>

namespace sangou::greetings {

struct CivilDay {
    int year;
    int month;
    int day;
};

namespace detail {

enum class Festival {
    newYear, springFestival, qingming, laborDay, dragonBoat, midAutumn, nationalDay,
    lunarNewYearsEve, lanternFestival, qixi, winterSolstice
};

enum class Occasion {
    monthStart, payday, monthEnd, dayOfWeek,
    holiday, holidayEve, holidayBreak, makeupWorkday, backToWork
};

struct GreetingPlan {
    Occasion primary;
    std::optional<Festival> festival;
    std::optional<Occasion> secondary;
};

struct Vacation {
    int year;
    Festival festival;
    int firstMonthDay;
    int lastMonthDay;
};

template <std::size_t Size>
constexpr Lines lines(const Line (&copies)[Size]) {
    return {copies, Size};
}

constexpr bool isLeapYear(int year) {
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

constexpr int daysInMonth(int year, int month) {
    constexpr int lengths[]{31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return lengths[month - 1] + (month == 2 && isLeapYear(year) ? 1 : 0);
}

constexpr std::int64_t ordinal(CivilDay date) {
    constexpr int monthStarts[]{0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    // Zero is Monday, 1 January of Gregorian year 1.
    const std::int64_t years = date.year - 1;
    return years * 365 + years / 4 - years / 100 + years / 400
        + monthStarts[date.month - 1] + (date.month > 2 && isLeapYear(date.year) ? 1 : 0)
        + date.day - 1;
}

constexpr int weekday(CivilDay date) {
    return static_cast<int>(ordinal(date) % 7); // Mon 0, Fri 4, Sat 5, Sun 6.
}

constexpr CivilDay nextDay(CivilDay date) {
    if (++date.day <= daysInMonth(date.year, date.month)) return date;
    if (++date.month <= 12) return {date.year, date.month, 1};
    return {date.year + 1, 1, 1};
}

constexpr CivilDay previousDay(CivilDay date) {
    if (--date.day > 0) return date;
    if (--date.month == 0) {
        --date.year;
        date.month = 12;
    }
    return {date.year, date.month, daysInMonth(date.year, date.month)};
}

constexpr int monthDay(CivilDay date) {
    return date.month * 100 + date.day;
}

constexpr CivilDay withMonthDay(int year, int md) {
    return {year, md / 100, md % 100};
}

// Published schedules. 2026: 国办发明电〔2025〕7号; 2027: 国办发明电〔2026〕10号.
// https://www.gov.cn/zhengce/zhengceku/202511/content_7047091.htm
// https://www.gov.cn/zhengce/content/202611/content_7085101.htm
inline constexpr Vacation vacations[]{
    {2026, Festival::newYear, 101, 103},
    {2026, Festival::springFestival, 215, 223},
    {2026, Festival::qingming, 404, 406},
    {2026, Festival::laborDay, 501, 505},
    {2026, Festival::dragonBoat, 619, 621},
    {2026, Festival::midAutumn, 925, 927},
    {2026, Festival::nationalDay, 1001, 1007},
    {2027, Festival::newYear, 101, 103},
    {2027, Festival::springFestival, 205, 213},
    {2027, Festival::qingming, 403, 405},
    {2027, Festival::laborDay, 501, 505},
    {2027, Festival::dragonBoat, 609, 609},
    {2027, Festival::midAutumn, 915, 915},
    {2027, Festival::nationalDay, 1001, 1007},
};

constexpr bool hasPublishedSchedule(int year) {
    return year == 2026 || year == 2027;
}

constexpr bool isMakeupWorkday(CivilDay date) {
    constexpr int makeup2026[]{104, 214, 228, 509, 920, 1010};
    constexpr int makeup2027[]{131, 214, 508, 926, 1009};
    const int md = monthDay(date);
    if (date.year == 2026) {
        for (int candidate : makeup2026) if (candidate == md) return true;
    }
    if (date.year == 2027) {
        for (int candidate : makeup2027) if (candidate == md) return true;
    }
    return false;
}

constexpr const Vacation* vacationOn(CivilDay date) {
    const int md = monthDay(date);
    for (const auto& vacation : vacations) {
        if (vacation.year == date.year && vacation.firstMonthDay <= md && md <= vacation.lastMonthDay) {
            return &vacation;
        }
    }
    return nullptr;
}

// Gregorian month/day equivalents of lunar New Year, Lantern, Dragon Boat, Qixi and Mid-Autumn.
// Generated with the Mac edition's Foundation Chinese calendar in Asia/Shanghai.
inline constexpr int firstLunarTableYear = 1901;
inline constexpr int lastLunarTableYear = 2100;
inline constexpr std::uint16_t lunarDates[][5]{
    {219, 305, 620, 820, 927},  // 1901
    {208, 222, 610, 810, 916},  // 1902
    {129, 212, 531, 829, 1005},  // 1903
    {216, 301, 618, 817, 924},  // 1904
    {204, 218, 607, 807, 913},  // 1905
    {125, 208, 626, 826, 1002},  // 1906
    {213, 227, 615, 815, 922},  // 1907
    {202, 216, 603, 803, 910},  // 1908
    {122, 205, 622, 822, 928},  // 1909
    {210, 224, 611, 811, 918},  // 1910
    {130, 213, 601, 830, 1006},  // 1911
    {218, 303, 619, 819, 925},  // 1912
    {206, 220, 609, 808, 915},  // 1913
    {126, 209, 529, 827, 1004},  // 1914
    {214, 228, 617, 817, 923},  // 1915
    {204, 218, 605, 805, 912},  // 1916
    {123, 206, 623, 824, 930},  // 1917
    {211, 225, 613, 813, 919},  // 1918
    {201, 215, 602, 802, 1008},  // 1919
    {220, 305, 620, 820, 926},  // 1920
    {208, 222, 610, 810, 916},  // 1921
    {128, 211, 531, 829, 1005},  // 1922
    {216, 302, 618, 818, 925},  // 1923
    {205, 219, 606, 807, 913},  // 1924
    {124, 207, 625, 825, 1002},  // 1925
    {213, 227, 614, 814, 921},  // 1926
    {202, 216, 604, 804, 910},  // 1927
    {123, 206, 622, 821, 928},  // 1928
    {210, 224, 611, 811, 917},  // 1929
    {130, 213, 601, 830, 1006},  // 1930
    {217, 303, 620, 820, 926},  // 1931
    {206, 220, 608, 808, 915},  // 1932
    {126, 209, 528, 827, 1004},  // 1933
    {214, 228, 616, 816, 923},  // 1934
    {204, 218, 605, 805, 912},  // 1935
    {124, 207, 623, 823, 930},  // 1936
    {211, 225, 613, 812, 919},  // 1937
    {131, 214, 602, 802, 1008},  // 1938
    {219, 305, 621, 821, 927},  // 1939
    {208, 222, 610, 810, 916},  // 1940
    {127, 210, 530, 829, 1005},  // 1941
    {215, 301, 618, 818, 924},  // 1942
    {205, 219, 607, 807, 914},  // 1943
    {125, 208, 625, 825, 1001},  // 1944
    {213, 227, 614, 814, 920},  // 1945
    {202, 216, 604, 803, 910},  // 1946
    {122, 205, 623, 822, 929},  // 1947
    {210, 224, 611, 811, 917},  // 1948
    {129, 212, 601, 801, 1006},  // 1949
    {217, 303, 619, 820, 926},  // 1950
    {206, 220, 609, 809, 915},  // 1951
    {127, 210, 528, 826, 1003},  // 1952
    {214, 228, 615, 816, 922},  // 1953
    {203, 217, 605, 805, 911},  // 1954
    {124, 207, 624, 824, 930},  // 1955
    {212, 226, 613, 812, 919},  // 1956
    {131, 214, 602, 802, 908},  // 1957
    {218, 304, 621, 821, 927},  // 1958
    {208, 222, 610, 810, 917},  // 1959
    {128, 211, 529, 828, 1005},  // 1960
    {215, 301, 617, 817, 924},  // 1961
    {205, 219, 606, 806, 913},  // 1962
    {125, 208, 625, 825, 1002},  // 1963
    {213, 227, 614, 814, 920},  // 1964
    {202, 216, 604, 803, 910},  // 1965
    {121, 204, 623, 822, 929},  // 1966
    {209, 223, 612, 812, 918},  // 1967
    {130, 213, 531, 731, 1006},  // 1968
    {217, 303, 619, 819, 926},  // 1969
    {206, 220, 608, 808, 915},  // 1970
    {127, 210, 528, 827, 1003},  // 1971
    {215, 229, 615, 815, 922},  // 1972
    {203, 217, 605, 805, 911},  // 1973
    {123, 206, 624, 824, 930},  // 1974
    {211, 225, 614, 813, 920},  // 1975
    {131, 214, 602, 802, 908},  // 1976
    {218, 304, 621, 821, 927},  // 1977
    {207, 221, 610, 810, 917},  // 1978
    {128, 211, 530, 829, 1005},  // 1979
    {216, 301, 617, 817, 923},  // 1980
    {205, 219, 606, 806, 912},  // 1981
    {125, 208, 625, 825, 1001},  // 1982
    {213, 227, 615, 815, 921},  // 1983
    {202, 216, 604, 803, 910},  // 1984
    {220, 306, 622, 822, 929},  // 1985
    {209, 223, 611, 812, 918},  // 1986
    {129, 212, 531, 830, 1007},  // 1987
    {217, 302, 618, 818, 925},  // 1988
    {206, 220, 608, 808, 914},  // 1989
    {127, 210, 528, 826, 1003},  // 1990
    {215, 301, 616, 816, 922},  // 1991
    {204, 218, 605, 805, 911},  // 1992
    {123, 206, 624, 824, 930},  // 1993
    {210, 224, 613, 813, 920},  // 1994
    {131, 214, 602, 802, 909},  // 1995
    {219, 304, 620, 820, 927},  // 1996
    {207, 221, 609, 809, 916},  // 1997
    {128, 211, 530, 828, 1005},  // 1998
    {216, 302, 618, 817, 924},  // 1999
    {205, 219, 606, 806, 912},  // 2000
    {124, 207, 625, 825, 1001},  // 2001
    {212, 226, 615, 815, 921},  // 2002
    {201, 215, 604, 804, 911},  // 2003
    {122, 205, 622, 822, 928},  // 2004
    {209, 223, 611, 811, 918},  // 2005
    {129, 212, 531, 731, 1006},  // 2006
    {218, 304, 619, 819, 925},  // 2007
    {207, 221, 608, 807, 914},  // 2008
    {126, 209, 528, 826, 1003},  // 2009
    {214, 228, 616, 816, 922},  // 2010
    {203, 217, 606, 806, 912},  // 2011
    {123, 206, 623, 823, 930},  // 2012
    {210, 224, 612, 813, 919},  // 2013
    {131, 214, 602, 802, 908},  // 2014
    {219, 305, 620, 820, 927},  // 2015
    {208, 222, 609, 809, 915},  // 2016
    {128, 211, 530, 828, 1004},  // 2017
    {216, 302, 618, 817, 924},  // 2018
    {205, 219, 607, 807, 913},  // 2019
    {125, 208, 625, 825, 1001},  // 2020
    {212, 226, 614, 814, 921},  // 2021
    {201, 215, 603, 804, 910},  // 2022
    {122, 205, 622, 822, 929},  // 2023
    {210, 224, 610, 810, 917},  // 2024
    {129, 212, 531, 829, 1006},  // 2025
    {217, 303, 619, 819, 925},  // 2026
    {206, 220, 609, 808, 915},  // 2027
    {126, 209, 528, 826, 1003},  // 2028
    {213, 227, 616, 816, 922},  // 2029
    {203, 217, 605, 805, 912},  // 2030
    {123, 206, 624, 824, 1001},  // 2031
    {211, 225, 612, 812, 919},  // 2032
    {131, 214, 601, 801, 908},  // 2033
    {219, 305, 620, 820, 927},  // 2034
    {208, 222, 610, 810, 916},  // 2035
    {128, 211, 530, 828, 1004},  // 2036
    {215, 301, 618, 817, 924},  // 2037
    {204, 218, 607, 807, 913},  // 2038
    {124, 207, 527, 826, 1002},  // 2039
    {212, 226, 614, 814, 920},  // 2040
    {201, 215, 603, 803, 910},  // 2041
    {122, 205, 622, 822, 928},  // 2042
    {210, 224, 611, 811, 917},  // 2043
    {130, 213, 531, 731, 1005},  // 2044
    {217, 303, 619, 819, 925},  // 2045
    {206, 220, 608, 808, 915},  // 2046
    {126, 209, 529, 827, 1004},  // 2047
    {214, 228, 615, 816, 922},  // 2048
    {202, 216, 604, 805, 911},  // 2049
    {123, 206, 623, 823, 930},  // 2050
    {211, 225, 613, 812, 919},  // 2051
    {201, 215, 601, 801, 907},  // 2052
    {219, 305, 620, 820, 926},  // 2053
    {208, 222, 610, 810, 916},  // 2054
    {128, 211, 530, 829, 1005},  // 2055
    {215, 229, 617, 817, 924},  // 2056
    {204, 218, 606, 806, 913},  // 2057
    {124, 207, 625, 825, 1002},  // 2058
    {212, 226, 614, 814, 921},  // 2059
    {202, 216, 603, 802, 909},  // 2060
    {121, 204, 622, 821, 928},  // 2061
    {209, 223, 611, 811, 917},  // 2062
    {129, 212, 601, 801, 1006},  // 2063
    {217, 302, 619, 819, 925},  // 2064
    {205, 219, 608, 808, 915},  // 2065
    {126, 209, 528, 827, 1003},  // 2066
    {214, 228, 616, 816, 923},  // 2067
    {203, 217, 604, 804, 911},  // 2068
    {123, 206, 623, 823, 929},  // 2069
    {211, 225, 613, 812, 919},  // 2070
    {131, 214, 602, 802, 908},  // 2071
    {219, 304, 620, 820, 926},  // 2072
    {207, 221, 610, 810, 916},  // 2073
    {127, 210, 530, 828, 1005},  // 2074
    {215, 301, 617, 818, 924},  // 2075
    {205, 219, 606, 806, 912},  // 2076
    {124, 207, 624, 824, 1001},  // 2077
    {212, 226, 614, 814, 920},  // 2078
    {202, 216, 604, 803, 910},  // 2079
    {122, 205, 622, 821, 928},  // 2080
    {209, 223, 611, 811, 917},  // 2081
    {129, 212, 601, 731, 1006},  // 2082
    {217, 303, 619, 819, 926},  // 2083
    {206, 220, 607, 808, 914},  // 2084
    {126, 209, 527, 826, 1003},  // 2085
    {214, 228, 615, 815, 922},  // 2086
    {203, 217, 605, 805, 911},  // 2087
    {124, 207, 623, 823, 929},  // 2088
    {210, 224, 613, 812, 918},  // 2089
    {130, 213, 602, 802, 908},  // 2090
    {218, 304, 621, 821, 927},  // 2091
    {207, 221, 609, 809, 916},  // 2092
    {127, 210, 529, 828, 1005},  // 2093
    {215, 301, 617, 817, 924},  // 2094
    {205, 219, 606, 806, 913},  // 2095
    {125, 208, 624, 824, 930},  // 2096
    {212, 226, 614, 814, 920},  // 2097
    {201, 215, 604, 803, 909},  // 2098
    {121, 204, 623, 822, 929},  // 2099
    {209, 223, 612, 812, 918},  // 2100
};

constexpr const std::uint16_t* lunarDatesForYear(int year) {
    if (year < firstLunarTableYear || year > lastLunarTableYear) return nullptr;
    return lunarDates[year - firstLunarTableYear];
}

constexpr std::optional<Festival> namedFestival(CivilDay date) {
    const int md = monthDay(date);
    if (md == 101) return Festival::newYear;
    if (md == 501) return Festival::laborDay;
    if (md == 1001) return Festival::nationalDay;

    // Qingming and winter solstice from the same 2025–2037 HKO tables as the Mac edition.
    constexpr int qingming[]{4, 5, 5, 4, 4, 5, 5, 4, 4, 5, 5, 4, 4};
    constexpr int solstice[]{21, 22, 22, 21, 21, 22, 22, 21, 21, 22, 22, 21, 21};
    if (date.year >= 2025 && date.year <= 2037) {
        const int index = date.year - 2025;
        if (md == 400 + qingming[index]) return Festival::qingming;
        if (md == 1200 + solstice[index]) return Festival::winterSolstice;
    }

    if (const auto* lunar = lunarDatesForYear(date.year)) {
        if (md == lunar[0]) return Festival::springFestival;
        if (monthDay(nextDay(date)) == lunar[0]) return Festival::lunarNewYearsEve;
        if (md == lunar[1]) return Festival::lanternFestival;
        if (md == lunar[2]) return Festival::dragonBoat;
        if (md == lunar[3]) return Festival::qixi;
        if (md == lunar[4]) return Festival::midAutumn;
    }
    return std::nullopt;
}

constexpr std::optional<Festival> statutoryRestFestival(CivilDay date) {
    if (monthDay(date) == 502) return Festival::laborDay;
    if (monthDay(date) == 1002 || monthDay(date) == 1003) return Festival::nationalDay;
    if (const auto* lunar = lunarDatesForYear(date.year)) {
        const auto daysSinceNewYear = ordinal(date) - ordinal(withMonthDay(date.year, lunar[0]));
        if (daysSinceNewYear == 1 || daysSinceNewYear == 2) return Festival::springFestival;
    }
    return std::nullopt;
}

constexpr bool isWorkday(CivilDay date) {
    if (hasPublishedSchedule(date.year)) {
        if (isMakeupWorkday(date)) return true;
        return weekday(date) < 5 && !vacationOn(date);
    }
    if (weekday(date) >= 5 || statutoryRestFestival(date)) return false;
    const auto festival = namedFestival(date);
    return !festival || *festival == Festival::lanternFestival
        || *festival == Festival::qixi || *festival == Festival::winterSolstice;
}

constexpr CivilDay adjustedPayday(int year, int month) {
    CivilDay date{year, month, 5};
    while (!isWorkday(date)) date = previousDay(date);
    return date;
}

constexpr bool followsLongVacation(CivilDay date) {
    for (int daysAgo = 1; daysAgo <= 3; ++daysAgo) {
        date = previousDay(date);
        if (const auto* vacation = vacationOn(date)) {
            return ordinal(withMonthDay(date.year, vacation->lastMonthDay))
                - ordinal(withMonthDay(date.year, vacation->firstMonthDay)) >= 4;
        }
        if (weekday(date) < 5 || isMakeupWorkday(date)) return false;
    }
    return false;
}

inline std::optional<GreetingPlan> holidayPlan(CivilDay date) {
    if (const auto festival = namedFestival(date)) {
        return GreetingPlan{Occasion::holiday, festival, std::nullopt};
    }
    if (const auto* vacation = vacationOn(date)) {
        return GreetingPlan{Occasion::holidayBreak, vacation->festival, std::nullopt};
    }
    if (!hasPublishedSchedule(date.year)) {
        if (const auto festival = statutoryRestFestival(date)) {
            return GreetingPlan{Occasion::holidayBreak, festival, std::nullopt};
        }
    }

    const CivilDay tomorrow = nextDay(date);
    if (hasPublishedSchedule(tomorrow.year)) {
        const auto* vacation = vacationOn(tomorrow);
        if (vacation && vacation->firstMonthDay == monthDay(tomorrow)) {
            return GreetingPlan{Occasion::holidayEve, vacation->festival, std::nullopt};
        }
        return std::nullopt;
    }

    const auto festival = namedFestival(tomorrow);
    if (!festival || *festival == Festival::lanternFestival
        || *festival == Festival::qixi || *festival == Festival::winterSolstice) {
        return std::nullopt;
    }
    return GreetingPlan{Occasion::holidayEve,
                       *festival == Festival::lunarNewYearsEve ? Festival::springFestival : *festival,
                       std::nullopt};
}

// Name placeholders are filled when a greeting is shown.
inline Lines festivalLines(Festival festival) {
    switch (festival) {
        case Festival::newYear: {
            static constexpr Line copy[]{
                {L"元旦快乐，愿新的一年有好觉和好心情。", L"Happy New Year! Here's to good sleep and good days."},
                {L"元旦好呀，新的一年也一起慢慢来。", L"Happy New Year! Let's ease into it together."},
            };
            return lines(copy);
        }
        case Festival::springFestival: {
            static constexpr Line copy[]{
                {L"新春快乐！愿你团圆，也睡得香。", L"Happy Lunar New Year! Wishing you warmth and rest."},
                {L"过年啦，愿你吃得香、笑得自在！", L"Happy Lunar New Year! Eat well and laugh freely."},
            };
            return lines(copy);
        }
        case Festival::lunarNewYearsEve: {
            static constexpr Line copy[]{
                {L"除夕好呀，{pet}给今天盖个红爪印！", L"Happy Lunar New Year's Eve! A red paw stamp for today."},
                {L"除夕啦，愿你吃口热乎的，过个暖暖的夜。", L"Happy Lunar New Year's Eve! Eat well and stay cozy."},
                {L"除夕到，{pet}先送你一声软乎乎的喵！", L"Happy Lunar New Year's Eve! A soft meow just for you."},
            };
            return lines(copy);
        }
        case Festival::lanternFestival: {
            static constexpr Line copy[]{
                {L"元宵快乐，{pet}给你点一盏小灯！", L"Happy Lantern Festival! {pet} lit a little lantern."},
                {L"元宵好呀，愿今天甜得像一碗汤圆。", L"Happy Lantern Festival! May your day be sweet as tangyuan."},
                {L"元宵到，记得给今晚留一口甜！", L"Happy Lantern Festival! Save a little sweetness for tonight."},
            };
            return lines(copy);
        }
        case Festival::qixi: {
            static constexpr Line copy[]{
                {L"七夕好呀，{pet}送你一颗爪印星星！", L"Happy Qixi! {pet} sends you a little paw-print star."},
                {L"七夕到，给自己留一点喜欢的时间。", L"Happy Qixi! Keep a little time for something you love."},
                {L"七夕夜，愿你抬头碰见一颗顺眼的星。", L"Happy Qixi! Hope a lovely little star catches your eye."},
            };
            return lines(copy);
        }
        case Festival::winterSolstice: {
            static constexpr Line copy[]{
                {L"冬至好呀，{pet}把暖乎乎的祝福递给你。", L"Happy winter solstice! {pet} sends warm wishes."},
                {L"冬至啦，给自己备一碗热乎乎的晚饭！", L"Happy winter solstice! How about a nice warm dinner?"},
                {L"冬至到，{pet}先把小围巾裹紧啦！", L"It's the winter solstice! {pet} is snug in a scarf."},
            };
            return lines(copy);
        }
        case Festival::qingming: {
            static constexpr Line copy[]{
                {L"清明安好，今天给心里留一点安静。", L"Wishing you a peaceful Qingming."},
                {L"清明时节，愿思念温柔，日子从容。", L"May Qingming bring gentle memories and quiet moments."},
            };
            return lines(copy);
        }
        case Festival::laborDay: {
            static constexpr Line copy[]{
                {L"五一快乐，今天也给自己留个歇脚的空儿！", L"Happy May Day! Make a little room to rest."},
                {L"劳动节快乐，愿你忙里也有一点闲。", L"Happy Labor Day! Hope you find a moment to yourself."},
            };
            return lines(copy);
        }
        case Festival::dragonBoat: {
            static constexpr Line copy[]{
                {L"端午安康，{pet}送你一份粽香好运！", L"Happy Dragon Boat Festival! Good luck and good zongzi."},
                {L"端午安康，愿今天有粽子也有空闲。", L"Wishing you zongzi and a restful Dragon Boat Festival."},
            };
            return lines(copy);
        }
        case Festival::midAutumn: {
            static constexpr Line copy[]{
                {L"中秋快乐，今晚记得抬头看看月亮。", L"Happy Mid-Autumn! Look up at the moon tonight."},
                {L"月亮圆圆，祝你中秋吃得香、心情好！", L"Happy Mid-Autumn! Good food and a full moon."},
            };
            return lines(copy);
        }
        case Festival::nationalDay: {
            static constexpr Line copy[]{
                {L"国庆快乐，愿你今天有空做点喜欢的事。", L"Happy National Day! Make time for something you love."},
                {L"国庆好呀，愿你慢慢享受这个秋日。", L"Happy National Day! Enjoy this autumn day at your pace."},
            };
            return lines(copy);
        }
    }
    return {};
}

inline Lines eveLines(Festival festival) {
    switch (festival) {
        case Festival::newYear: {
            static constexpr Line copy[]{
                {L"元旦假期快到啦，给新年留个好心情！", L"New Year's break is almost here!"},
                {L"元旦在前面招手啦，愿今天顺利收尾。", L"The New Year break is close. Wrap up smoothly!"},
            };
            return lines(copy);
        }
        case Festival::springFestival: {
            static constexpr Line copy[]{
                {L"春节长假快到，{pet}给你拜个早年！", L"Lunar New Year break is close. Early happy New Year!"},
                {L"快过年啦，愿你路上平安，假期睡个好觉。", L"Lunar New Year is near. Safe travels and good rest."},
            };
            return lines(copy);
        }
        case Festival::qingming: {
            static constexpr Line copy[]{
                {L"清明假期快到，愿你有一点安静的时光。", L"Qingming is near. Wishing you a quiet break."},
                {L"清明小假期将至，给自己留点从容。", L"The Qingming break is close. Give yourself time."},
            };
            return lines(copy);
        }
        case Festival::laborDay: {
            static constexpr Line copy[]{
                {L"五一假期快到啦，让待办也歇会儿！", L"May Day break is close. Give that to-do list a rest!"},
                {L"马上放五一啦，先想想假期吃点啥！", L"May Day break is near. What's on the holiday menu?"},
            };
            return lines(copy);
        }
        case Festival::dragonBoat: {
            static constexpr Line copy[]{
                {L"端午快到，隔着日历都闻到粽香啦！", L"Dragon Boat Festival is close. Zongzi time soon!"},
                {L"端午假期将至，愿你忙完就能歇一歇。", L"Dragon Boat break is close. Hope you can get some rest."},
            };
            return lines(copy);
        }
        case Festival::midAutumn: {
            static constexpr Line copy[]{
                {L"中秋快到啦，给月饼和休息都留个位置！", L"Mid-Autumn is close. Make room for mooncakes and rest!"},
                {L"明天迎中秋，愿你有空和喜欢的人聊聊。", L"Mid-Autumn is near. Call someone you love if you can."},
            };
            return lines(copy);
        }
        case Festival::nationalDay: {
            static constexpr Line copy[]{
                {L"国庆长假快到啦，今天慢慢收个尾！", L"The National Day break is almost here!"},
                {L"马上放国庆假啦，愿你一路顺风、好好歇。", L"National Day break is near. Safe travels and good rest."},
            };
            return lines(copy);
        }
        default: return festivalLines(festival);
    }
}

inline Lines linesFor(GreetingPlan plan, CivilDay date, GreetingPeriod period) {
    switch (plan.primary) {
        case Occasion::monthStart: {
            static constexpr Line copy[]{
                {L"新的一月来啦，离发薪又近一点！", L"New month, one step closer to payday!"},
                {L"一号报到，祝你这个月事事顺手！", L"It's the first! Hope this month goes smoothly."},
                {L"新的一月，愿你有干劲也有好觉。", L"A new month of good energy and good sleep."},
                {L"今天是新一月的第一天，给自己充个电！", L"Fresh month! Give yourself a little recharge."},
                {L"新一月好呀，愿好事一点点来。", L"Happy new month! May little good things find you."},
                {L"新的一页翻开啦，{pet}先按个爪印！", L"A fresh page! {pet} left a paw print on it."},
                {L"一号到啦，{pet}的期待清单多了一页！", L"It's the first! A new page of things to look forward to."},
                {L"新的一月，给待办留一格写「好好休息」。", L"New month! Give rest its own box on the to-do list."},
            };
            return lines(copy);
        }
        case Occasion::payday: {
            static constexpr Line copy[]{
                {L"发薪日啦，今天给自己加个鸡腿吧！", L"It's payday! Treat yourself to a nice lunch."},
                {L"发薪日快乐，今天值得一点小奖励。", L"Happy payday! A little treat sounds right."},
                {L"今天是发薪日，给你的努力鼓个掌！", L"It's payday. A round of applause for your work!"},
                {L"发薪日到，愿你的小愿望攒得更快。", L"Payday! Here's to getting closer to what you want."},
                {L"发薪日的快乐，先分你一份！", L"A little payday cheer just for you!"},
                {L"发薪日啦，{pet}给你的努力举双爪！", L"It's payday! Two paws up for all your work."},
                {L"今天是发薪日，给喜欢的那口甜留个位置！", L"It's payday! Make room for your favorite sweet treat."},
                {L"发薪日到了，{pet}把小庆祝摆上桌！", L"Payday is here! {pet} brought a little celebration."},
            };
            return lines(copy);
        }
        case Occasion::monthEnd: {
            static constexpr Line copy[]{
                {L"二十五号啦，这个月辛苦你了！", L"It's the 25th. Thanks for all your work this month!"},
                {L"月度收尾，先给认真忙碌的你鼓个掌！", L"A round of applause as the work month wraps up!"},
                {L"这个月的努力，{pet}给你点个赞。", L"A little paw of approval for this month's work."},
                {L"忙了一个月啦，今天记得喘口气。", L"You've been busy all month. Take a breather today."},
                {L"又到月度收尾，你做的小事都算数。", L"As the month wraps up, the little things count, too."},
                {L"这个月辛苦啦，{pet}给你盖个爪印章！", L"Nice work this month! Here's a little paw-print stamp."},
                {L"月度收尾啦，{pet}给你的清单夹朵小花。", L"A little flower for your checklist at month's end."},
                {L"二十五号到，合上这页也给自己鼓个掌！", L"It's the 25th! Close this page with a round of applause."},
            };
            return lines(copy);
        }
        case Occasion::dayOfWeek: return weeklyLines(weekday(date), period);
        case Occasion::holidayBreak: {
            static constexpr Line copy[]{
                {L"假期还忙着呀，记得给自己留点休息。", L"Working on a holiday? Save some time to rest."},
                {L"假日也辛苦了，有空就站起来走两步。", L"Thanks for your holiday work. Take a short walk."},
                {L"放假啦，今天可以把步子放慢一点。", L"It's a holiday. Take things a little slower today."},
                {L"如果今天要值班，记得好好吃饭哦。", L"On duty today? Make time for a proper meal."},
                {L"假日给自己留个小空档，喝口水吧。", L"Take a little holiday pause and sip some water."},
                {L"愿今天有好吃的，也有一小会儿清闲。", L"Hope today brings good food and a quiet moment."},
                {L"假日见到你啦，忙完记得早点休息。", L"Good to see you! Rest early after your shift."},
                {L"假期好呀，愿你偷到一小段悠闲。", L"Happy holidays! Hope you get a little downtime."},
                {L"今天给自己松松肩，{pet}陪你歇会儿。", L"Relax your shoulders. {pet} can wait with you."},
                {L"节日里的小提示，休息也值得排进日程。", L"A little holiday reminder to make time for rest."},
                {L"假期还在忙呀，{pet}给你留个软垫歇歇。", L"Busy on a holiday? {pet} saved you a soft cushion."},
                {L"{pet}发来假期小纸条，记得吃好睡好！", L"A holiday note from {pet}. Eat well and sleep well!"},
                {L"忙完这阵就歇会儿，{pet}替你守着桌子。", L"Take a break when you can. {pet}'s guarding the desk."},
            };
            return lines(copy);
        }
        case Occasion::makeupWorkday: {
            static constexpr Line copy[]{
                {L"补班辛苦啦，忙完给自己留点休息。", L"Makeup workday. Save a little rest for afterward."},
                {L"补班的今天，午饭也要好好吃呀。", L"A makeup workday still deserves a proper lunch."},
                {L"补班也见到你啦，{pet}陪你慢慢来。", L"Hello from {pet} on this makeup workday."},
            };
            return lines(copy);
        }
        case Occasion::backToWork: {
            static constexpr Line copy[]{
                {L"假期回来啦，给自己一点时间找节奏。", L"Back from break. Take a moment to find your rhythm."},
                {L"收假第一天，先从顺手的小事开始。", L"First day back. Start with something small."},
                {L"回来啦，{pet}先陪你把今天过顺。", L"Welcome back! {pet} is here for the day."},
            };
            return lines(copy);
        }
        case Occasion::holiday: return festivalLines(*plan.festival);
        case Occasion::holidayEve: return eveLines(*plan.festival);
    }
    return {};
}

} // namespace detail

inline CivilDay todayInChina() {
    constexpr std::time_t utcOffset = 8 * 60 * 60;
    const std::time_t china = std::time(nullptr) + utcOffset;
    std::tm date{};
#ifdef _WIN32
    ::gmtime_s(&date, &china);
#else
    ::gmtime_r(&china, &date);
#endif
    return {date.tm_year + 1900, date.tm_mon + 1, date.tm_mday};
}

inline int daysUntilPayday(CivilDay today) {
    int year = today.year;
    int month = today.month;
    const auto todayOrdinal = detail::ordinal(today);
    for (;;) {
        const auto difference = detail::ordinal(detail::adjustedPayday(year, month)) - todayOrdinal;
        if (difference >= 0) return static_cast<int>(difference);
        if (++month > 12) {
            ++year;
            month = 1;
        }
    }
}

constexpr int daysUntilBonus(CivilDay today) {
    constexpr int bonusMonth = 3;
    const auto todayOrdinal = detail::ordinal(today);
    auto payoutOrdinal = detail::ordinal(detail::adjustedPayday(today.year, bonusMonth));
    if (payoutOrdinal < todayOrdinal) {
        payoutOrdinal = detail::ordinal(detail::adjustedPayday(today.year + 1, bonusMonth));
    }
    return static_cast<int>(payoutOrdinal - todayOrdinal);
}

inline std::wstring bonusCaption(CivilDay today, bool english) {
    const int days = daysUntilBonus(today);
    if (days == 0) return english ? L"It's year-end bonus day!" : L"今天发年终奖啦！";
    const auto count = std::to_wstring(days);
    if (english) return count + (days == 1 ? L" day until the year-end bonus" : L" days until the year-end bonus");
    return L"距离年终奖还有" + count + L"天";
}

inline std::wstring paydayCaption(CivilDay today, bool english) {
    const int days = daysUntilPayday(today);
    if (days == 0) {
        return english ? L"It's payday! I'll share mine with you. Here you go!"
                       : L"今天发薪日哦，我的也分你一份！呐，给你～";
    }
    const auto count = std::to_wstring(days);
    if (english) return count + (days == 1 ? L" day until payday" : L" days until payday");
    return L"距离发薪日还有" + count + L"天";
}

inline std::wstring paydayCaption(bool english) {
    return paydayCaption(todayInChina(), english);
}

namespace detail {

inline GreetingPlan planFor(CivilDay date) {
    std::array<Occasion, 3> monthly{};
    std::size_t count = 0;
    if (daysUntilPayday(date) == 0) monthly[count++] = Occasion::payday;
    if (date.day == 1) monthly[count++] = Occasion::monthStart;
    if (date.day == 25) monthly[count++] = Occasion::monthEnd;

    if (auto plan = holidayPlan(date)) {
        if (count > 0) plan->secondary = monthly[0];
        return *plan;
    }
    if (count > 0) {
        return {monthly[0], std::nullopt, count > 1 ? std::optional<Occasion>(monthly[1]) : std::nullopt};
    }

    if (isMakeupWorkday(date)) return {Occasion::makeupWorkday, std::nullopt, std::nullopt};
    if (weekday(date) < 5 && followsLongVacation(date)) return {Occasion::backToWork, std::nullopt, std::nullopt};
    return {Occasion::dayOfWeek, std::nullopt, std::nullopt};
}

inline std::wstring secondaryCue(Occasion occasion, bool english) {
    switch (occasion) {
        case Occasion::monthStart: return english ? L" Happy new month, too!" : L"新一月也加油呀！";
        case Occasion::payday: return english ? L" It's payday, too!" : L"也是发薪日呀！";
        case Occasion::monthEnd: return english ? L" Thanks for this month's work!" : L"这个月也辛苦了！";
        default: return {};
    }
}

inline std::wstring chooseGreeting(Lines pool, bool english, std::wstring_view previous,
                                   std::wstring_view petName, std::wstring_view suffix = {}) {
    if (!pool.size) return {};
    const auto greetingAt = [&](std::size_t index) {
        std::wstring greeting(pool.data[index].localized(english));
        constexpr std::wstring_view token = L"{pet}";
        size_t at = 0;
        while ((at = greeting.find(token, at)) != greeting.npos) {
            greeting.replace(at, token.size(), petName);
            at += petName.size();
        }
        return greeting.append(suffix);
    };
    static thread_local std::mt19937 random(std::random_device{}());
    const std::size_t index = std::uniform_int_distribution<std::size_t>(0, pool.size - 1)(random);
    auto greeting = greetingAt(index);
    if (greeting == previous && pool.size > 1) {
        const std::size_t alternate = std::uniform_int_distribution<std::size_t>(0, pool.size - 2)(random);
        return greetingAt(alternate + (alternate >= index));
    }
    return greeting;
}

} // namespace detail

constexpr std::optional<GreetingPeriod> scheduledPeriod(int hour, int minute) {
    if (hour == 13 && minute == 5) return GreetingPeriod::lunch;
    if (hour == 17 && minute == 30) return GreetingPeriod::evening;
    if (hour == 19 && minute == 30) return GreetingPeriod::overtime;
    if (hour == 0 && minute == 0) return GreetingPeriod::midnight;
    return std::nullopt;
}

class HourlyAnnouncement {
public:
    void observe(CivilDay date, int hour, int minute, int second) {
        const auto stamp = hourStamp(date, hour);
        if (minute != 0 || second >= 5 || stamp == last_) return;
        last_ = stamp;
        pending_ = stamp;
    }

    bool take(CivilDay date, int hour, int minute) {
        const bool current = minute == 0 && pending_ == hourStamp(date, hour);
        dismiss();
        return current;
    }

    void dismiss() { pending_ = 0; }

    void skipOnRestore(CivilDay date, int hour, int minute) {
        dismiss();
        if (minute == 0) last_ = hourStamp(date, hour);
    }

private:
    static constexpr std::int64_t hourStamp(CivilDay date, int hour) {
        return (detail::ordinal(date) + 1) * 24 + hour;
    }

    std::int64_t last_ = 0;
    std::int64_t pending_ = 0;
};

inline bool usesWeeklyOpeningGreeting(CivilDay date) {
    return detail::planFor(date).primary == detail::Occasion::dayOfWeek;
}

inline std::wstring scheduledGreeting(CivilDay date, GreetingPeriod period, bool english,
                                      std::wstring_view previous, std::wstring_view petName) {
    return detail::chooseGreeting(detail::weeklyLines(detail::weekday(date), period), english, previous, petName);
}

inline std::wstring openingGreeting(CivilDay date, bool english, std::wstring_view previous = {},
                                    std::wstring_view petName = L"二狗", std::optional<CivilDay> localDay = std::nullopt) {
    const auto plan = detail::planFor(date);
    const auto lineDate = plan.primary == detail::Occasion::dayOfWeek ? localDay.value_or(date) : date;
    const auto pool = detail::linesFor(plan, lineDate, GreetingPeriod::opening);
    const auto suffix = plan.secondary ? detail::secondaryCue(*plan.secondary, english) : L"";
    return detail::chooseGreeting(pool, english, previous, petName, suffix);
}

enum class DailyDeskOrnament {
    None = 0,
    YearEndBonus,
    Payday,
    SpringFestival,
    LanternFestival,
    Qingming,
    LaborDay,
    DragonBoat,
    Qixi,
    MidAutumn,
    NationalDay,
    WinterSolstice,
    Christmas,
    NewYear
};

namespace detail {
constexpr DailyDeskOrnament ornamentForFestival(Festival f) {
    switch (f) {
        case Festival::newYear: return DailyDeskOrnament::NewYear;
        case Festival::springFestival:
        case Festival::lunarNewYearsEve: return DailyDeskOrnament::SpringFestival;
        case Festival::lanternFestival: return DailyDeskOrnament::LanternFestival;
        case Festival::qingming: return DailyDeskOrnament::Qingming;
        case Festival::laborDay: return DailyDeskOrnament::LaborDay;
        case Festival::dragonBoat: return DailyDeskOrnament::DragonBoat;
        case Festival::qixi: return DailyDeskOrnament::Qixi;
        case Festival::midAutumn: return DailyDeskOrnament::MidAutumn;
        case Festival::nationalDay: return DailyDeskOrnament::NationalDay;
        case Festival::winterSolstice: return DailyDeskOrnament::WinterSolstice;
    }
    return DailyDeskOrnament::None;
}
} // namespace detail

inline DailyDeskOrnament dailyDeskOrnament(CivilDay date) {
    if (daysUntilBonus(date) == 0) return DailyDeskOrnament::YearEndBonus;
    if (daysUntilPayday(date) == 0) return DailyDeskOrnament::Payday;
    const int md = detail::monthDay(date);
    if (md == 1224 || md == 1225) return DailyDeskOrnament::Christmas;
    if (const auto festival = detail::namedFestival(date)) {
        return detail::ornamentForFestival(*festival);
    }
    if (const auto* vac = detail::vacationOn(date)) {
        return detail::ornamentForFestival(vac->festival);
    }
    if (!detail::hasPublishedSchedule(date.year)) {
        if (const auto rest = detail::statutoryRestFestival(date)) {
            return detail::ornamentForFestival(*rest);
        }
    }
    return DailyDeskOrnament::None;
}

inline DailyDeskOrnament currentDailyDeskOrnament() {
    static std::time_t cachedAt = 0;
    static DailyDeskOrnament cached = DailyDeskOrnament::None;
    const std::time_t now = std::time(nullptr);
    if (cachedAt != 0 && now >= cachedAt && (now - cachedAt) < 60) {
        return cached;
    }
    cached = dailyDeskOrnament(todayInChina());
    cachedAt = now;
    return cached;
}

inline std::wstring openingGreeting(bool english, std::wstring_view previous = {},
                                    std::wstring_view petName = L"二狗") {
    return openingGreeting(todayInChina(), english, previous, petName);
}

} // namespace sangou::greetings
