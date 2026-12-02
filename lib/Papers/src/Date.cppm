module;

#include <iostream>
#include <ostream>

export module Papers:Date;

export import ACTL;

namespace Papers {
    export class Date {
        ACTL::u16 year;

        ACTL::u8 month;

        ACTL::u8 day;

    public:
        constexpr Date(const Date&) noexcept = default;

        constexpr Date(Date&&) noexcept = default;

        constexpr Date& operator =(const Date&) noexcept = default;

        constexpr Date& operator =(Date&&) noexcept = default;

        constexpr ~Date() noexcept = default;

        constexpr Date() noexcept : year(1970), month(1), day(1) {};

        constexpr Date(ACTL::u16 year, ACTL::u8 month, ACTL::u8 day) noexcept {
            if (year < 1970)
                year = 1970;

            this->year = year;

            if (!month)
                month = 1;
            else if (month > 12)
                month = 12;

            this->month = month;

            ACTL::u8 maxDay = DaysInMonth();

            if (day > maxDay)
                day = maxDay;
            else if (!day)
                day = 1;

            this->day = day;
        }

        static constexpr Date FromUnixTime(ACTL::i64 unixTime) noexcept {
            ACTL::i64 days = unixTime / 86400;

            if (unixTime % 86400 < 0)
                days -= 1;

            Date date = {};

            while (true) {
                int daysInYear = date.HasLeapYear() ? 366 : 365;

                if (days < daysInYear)
                    break;

                days -= daysInYear;

                date.year += 1;
            }

            while (true) {
                auto daysInMonth = date.DaysInMonth();

                if (days < daysInMonth)
                    break;

                days -= daysInMonth;

                date.month += 1;
            }

            date.day = ACTL::u8(days) + 1;

            return date;
        }

        constexpr bool HasLeapYear() const noexcept {
            return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        }

        constexpr ACTL::u8 DaysInMonth() const noexcept {
            switch (month) {
            case 2:
                return HasLeapYear() ? 29 : 28;
            case 4:
            case 6:
            case 9:
            case 11:
                return 30;
            default:
                return 31;
            }
        }

        constexpr ACTL::u16 getYear() const noexcept {
            return year;
        }

        constexpr ACTL::u8 getMonth() const noexcept {
            return month;
        }

        constexpr ACTL::u8 getDay() const noexcept {
            return day;
        }

        constexpr ACTL::i64 ToUnixTime() const noexcept {
            ACTL::i64 days = 0;

            Date date = {};

            for (; date.year < year; date.year++)
                days += date.HasLeapYear() ? 366 : 365;

            for (; date.month < month; date.month++)
                days += date.DaysInMonth();

            days += day - 1;

            return days * 86400LL;
        }
    };

    export constexpr ACTL::String& operator <<(ACTL::String& string, const Date& date) noexcept {
        unsigned day = date.getDay();

        if (day < 10)
            string << "0"_str;

        string << day << "."_str;

        unsigned month = date.getMonth();

        if (month < 10)
            string << "0"_str;

        string << month << "."_str;

        unsigned year = date.getYear();

        if (year < 10)
            string << "0"_str;

        return string << year;
    }

    export template <typename Char>
    std::basic_ostream<Char>& operator <<(std::basic_ostream<Char>& ostream, const Date& date) noexcept {
        unsigned day = date.getDay();

        if (day < 10)
            ostream << "0";

        ostream << day << ".";

        unsigned month = date.getMonth();

        if (month < 10)
            ostream << "0";

        ostream << month << ".";

        unsigned year = date.getYear();

        if (year < 10)
            ostream << "0";

        return ostream << year;
    }

    export class Clock {
        ACTL::u16 value = 0;

    public:
        constexpr Clock() noexcept {};

        constexpr Clock(const Clock&) noexcept = default;

        constexpr Clock(Clock&&) noexcept = default;

        constexpr Clock& operator =(const Clock&) noexcept = default;

        constexpr Clock& operator =(Clock&&) noexcept = default;

        constexpr ~Clock() noexcept = default;

        constexpr Clock(ACTL::u8 hours, ACTL::u8 minutes, ACTL::u8 seconds) noexcept {
            while (seconds >= 60) {
                seconds -= 60;

                minutes += 1;
            }

            while (minutes >= 60) {
                minutes -= 60;

                hours += 1;
            }

            while (hours >= 24)
                hours -= 24;

            value += hours;

            value <<= 4;

            value += minutes;

            value <<= 4;

            value += seconds;
        }

        static constexpr Clock FromUnixTime(ACTL::i64 unixTime) noexcept {
            int remainder = unixTime % 86400;

            if (remainder < 0)
                remainder += 86400;

            Clock result = {
                ACTL::u8(remainder / 3600),
                ACTL::u8((remainder % 3600) / 60),
                ACTL::u8(remainder % 60)
            };

            return result;
        }

        constexpr ACTL::u8 GetHours() const noexcept {
            return (value & 0x0F00) >> 8;
        }

        constexpr ACTL::u8 GetMinutes() const noexcept {
            return (value & 0x00F0) >> 4;
        }

        constexpr ACTL::u8 GetSeconds() const noexcept {
            return (value & 0x000F);
        }

        constexpr ACTL::i64 ToUnixTime(const Date& date) const noexcept {
            ACTL::i64 result = date.ToUnixTime();

            result += ACTL::i64(GetHours()) * 3600;

            result += ACTL::i64(GetMinutes()) * 60;

            result += ACTL::i64(GetSeconds());

            return result;
        }
    };

    export constexpr ACTL::String& operator <<(ACTL::String& string, const Clock& clock) noexcept {
        unsigned hours = clock.GetHours();

        if (hours < 10)
            string << "0"_str;

        string << hours << ":"_str;

        unsigned minutes = clock.GetMinutes();

        if (minutes < 10)
            string << "0"_str;

        string << minutes << ":"_str;

        unsigned seconds = clock.GetSeconds();

        if (seconds < 10)
            string << "0"_str;

        return string << minutes;
    }

    export template <typename Char>
    std::basic_ostream<Char>& operator <<(std::basic_ostream<Char>& ostream, const Clock& clock) noexcept {
        unsigned hours = clock.GetHours();

        if (hours < 10)
            ostream << "0";

        ostream << hours << ":";

        unsigned minutes = clock.GetMinutes();

        if (minutes < 10)
            ostream << "0";

        ostream << minutes << ":";

        unsigned seconds = clock.GetSeconds();

        if (seconds < 10)
            ostream << "0";

        return ostream << minutes;
    }

    export struct Time {
        Date date;

        Clock clock;

        static constexpr Time FromUnixTime(ACTL::i64 unixTime) noexcept {
            return {
                Date::FromUnixTime(unixTime),
                Clock::FromUnixTime(unixTime)
            };
        }

        constexpr ACTL::i64 TounixTime() const noexcept {
            return clock.ToUnixTime(date);
        }
    };

    export constexpr ACTL::String& operator <<(ACTL::String& string, const Time& time) noexcept {
        return string << time.date << " "_str << time.clock;
    }

    export template <typename Char>
    std::basic_ostream<Char>& operator <<(std::basic_ostream<Char>& ostream, const Time& time) noexcept {
        return ostream << time.date << " " << time.clock;
    }
}