module;

#include "../lib/miniz/miniz.h"
#include <iostream>

export module Papers:Table;

import AXP;
import :Date;

namespace Papers {
    export enum class LoadError {
        NONE,
        INVALID_FILE,
        INVALID_PATH,
        PAPERS_FAIL
    };

    export struct Table {
        class Cell;

        using Row = ACTL::Array<Cell>;

        ACTL::Array<Row> rows;

        constexpr bool isEmpty() const noexcept {
            return rows.isEmpty();
        }

        constexpr bool notEmpty() const noexcept {
            return rows.notEmpty();
        }

        constexpr operator bool() const noexcept {
            return notEmpty();
        }

        constexpr ACTL::Option<Cell&> operator ()(unsigned row, unsigned column) noexcept;

        constexpr ACTL::Option<const Cell&> operator ()(unsigned row, unsigned column) const noexcept;

        LoadError LoadXlsx(const ACTL::String& file) noexcept;
    };

    class Table::Cell {
        ACTL::Option<ACTL::String, Time> option = ACTL::String();

    public:
        constexpr Cell() noexcept {};

        constexpr Cell(const Cell& other) noexcept : option(other.option) {};

        constexpr Cell(Cell&& other) noexcept : option(ACTL::Move(other.option)) {};

        constexpr ~Cell() noexcept {};

        constexpr Cell& operator =(const Cell& other) noexcept {
            option = other.option;

            return *this;
        }

        constexpr Cell& operator =(Cell&& other) noexcept {
            option = ACTL::Move(other.option);

            return *this;
        }

        template <typename... Args>
        constexpr ACTL::String& SetString(Args&&... args) noexcept {
            return option.Set<ACTL::String>(ACTL::Forward<Args>(args)...);
        }

        template <typename... Args>
        constexpr Time& SetTime(Args&&... args) noexcept {
            return option.Set<Time>(ACTL::Forward<Args>(args)...);
        }

        constexpr ACTL::String& GetString() {
            return option.Get<ACTL::String>();
        }

        constexpr const ACTL::String& GetString() const {
            return option.Get<ACTL::String>();
        }

        constexpr Time& GetTime() {
            return option.Get<Time>();
        }

        constexpr const Time& GetTime() const {
            return option.Get<Time>();
        }

        template <typename Return = void>
        constexpr Return Visit(auto&& ifString, auto&& ifTime) noexcept {
            return option.Visit<Return>(
                ACTL::Forward(ifString),
                ACTL::Forward(ifTime)
            );
        }

        template <typename Return = void>
        constexpr Return Visit(auto&& ifString, auto&& ifTime) const noexcept {
            return option.Visit<Return>(
                ACTL::Forward(ifString),
                ACTL::Forward(ifTime)
            );
        }

        constexpr Cell& IfString(auto&& func) noexcept {
            option.IfIs<ACTL::String>(ACTL::Forward(func));

            return *this;
        }

        constexpr const Cell& IfString(auto&& func) const noexcept {
            option.IfIs<ACTL::String>(ACTL::Forward(func));

            return *this;
        }

        constexpr Cell& IfTime(auto&& func) noexcept {
            option.IfIs<Time>(ACTL::Forward(func));

            return *this;
        }

        constexpr const Cell& IfTime(auto&& func) const noexcept {
            option.IfIs<Time>(ACTL::Forward(func));

            return *this;
        }

        constexpr bool hasString() const noexcept {
            return option.is<ACTL::String>();
        }

        constexpr bool hasTime() const noexcept {
            return option.is<Time>();
        }

        constexpr bool isEmpty() const noexcept {
            return hasString() && !GetString();
        }

        constexpr bool notEmpty() const noexcept {
            return !isEmpty();
        }

        constexpr operator bool() const noexcept {
            return notEmpty();
        }
    };

    constexpr ACTL::Option<Table::Cell&> Table::operator ()(unsigned rowIndex, unsigned columnIndex) noexcept {
        auto row = rows[rowIndex];

        if (!row)
            return ACTL::Void();

        return (*row)[columnIndex];
    }

    constexpr ACTL::Option<const Table::Cell&> Table::operator ()(unsigned rowIndex, unsigned columnIndex) const noexcept {
        auto row = rows[rowIndex];

        if (!row)
            return ACTL::Void();

        return (*row)[columnIndex];
    }

    export constexpr ACTL::String& operator <<(ACTL::String& string, const Table::Cell& cell) noexcept {
        cell.Visit(
            [&](const ACTL::String& str) {
                string << str;
            },
            [&](const Time& time) {
                string << time;
            }
        );

        return string;
    }

    export template <typename Char>
    std::basic_ostream<Char>& operator <<(std::basic_ostream<Char>& ostream, const Table::Cell& cell) noexcept {
        cell.Visit(
            [&](const ACTL::String& str) {
                ostream << str.begin();
            },
            [&](const Time& time) {
                ostream << time;
            }
        );

        return ostream;
    }

    namespace Xlsx {
        LoadError LoadFile(const ACTL::String& archive, const ACTL::String::View& file, AXP::Tag& tag) {
            ACTL::u64 contentSize;

            void* content = mz_zip_extract_archive_file_to_heap(
                archive.begin(),
                file.begin(), 
                &contentSize, 
                0
            );

            if (!content)
                return LoadError::INVALID_PATH;

            auto data = ACTL::String(
                static_cast<const char*>(content), 
                contentSize
            );

            mz_free(content);

            auto result = AXP::Parse(data);

            switch (result.error) {
            case AXP::ParsingError::NONE:
                tag = ACTL::Move(result.root);
                return LoadError::NONE;
            case AXP::ParsingError::AXP_FAIL:
                return LoadError::PAPERS_FAIL;
            default:
                return LoadError::INVALID_FILE;
            }
        }

        LoadError LoadStrings(const ACTL::String& archive, ACTL::Array<ACTL::String>& strings) {
            AXP::Tag tag = {};

            auto error = LoadFile(archive, "xl/sharedStrings.xml"_str, tag);

            if (error != LoadError::NONE)
                return error;

            for (auto& value : tag.values) {
                if (value.isString())
                    continue;

                auto& si = *value.GetTag();

                auto t = si.FindTag("t");

                if (!t || !t->values || t->values[0]->isTag())
                    return LoadError::INVALID_FILE;

                strings.EmplaceBack(ACTL::Move(*t->values[0]->GetString()));
            }

            return LoadError::NONE;
        }

        enum class Format {
            STRING,
            TIME
        };

        Format GetFormat(unsigned id) noexcept {
            if (id >= 14 && id <= 22)
                return Format::TIME;

            return Format::STRING;
        }

        LoadError LoadStyles(const ACTL::String& archive, ACTL::Array<Format>& formats) {
            AXP::Tag root = {};

            auto error = LoadFile(archive, "xl/styles.xml"_str, root);

            if (error != LoadError::NONE)
                return error;

            auto cellXfs = root.FindTag("cellXfs");

            if (!cellXfs)
                return LoadError::NONE;

            for (auto& value : cellXfs->values) {
                if (value.isString())
                    continue;

                auto& xf = *value.GetTag();

                if (xf.name != "xf"_str)
                    return LoadError::INVALID_FILE;

                ACTL::Option<AXP::Attribute&> numFmtId = ACTL::Void();

                for (auto& attr : xf.attributes)
                    if (attr.name == "numFmtId"_str) {
                        numFmtId = ACTL::Option<AXP::Attribute&>(attr);

                        break;
                    }

                if (!numFmtId)
                    return LoadError::INVALID_FILE;

                unsigned id;

                id << numFmtId->value;

                formats.EmplaceBack(GetFormat(id));
            }

            // TODO: Add locale based formats.
        
            if (6 >= formats.getLength())
                formats.EmplaceStrict(6, Format::STRING);

            //formats[5] = Format::TIME;
            //formats[6] = Format::TIME;

            return LoadError::NONE;
        }

        unsigned GetColumnIndex(const ACTL::String& code) noexcept {
            unsigned result = 0;

            for (auto i = code.begin(); i < code.end(); i++) {
                if (*i < 'A' || *i > 'Z')
                    return result - 1;

                result *= 26;

                result += *i - 'A' + 1;
            }

            return result - 1;
        }

        ACTL::Option<const AXP::Attribute&> FindAttribute(const AXP::Tag& tag, const ACTL::String::View& name) {
            for (auto& attr : tag.attributes)
                if (attr.name == name)
                    return attr;

            return ACTL::Void();
        }

        LoadError EmplaceCell(const ACTL::Array<ACTL::String>& strings, const ACTL::Array<Format>& formats, const AXP::Tag& tag, Table::Row& row) {
            auto attr = FindAttribute(tag, "r"_str);

            if (!attr)
                return LoadError::INVALID_FILE;

            unsigned colIndex = GetColumnIndex(attr->value);

            if (colIndex == ~0U)
                return LoadError::INVALID_FILE;

            if (colIndex >= row.getLength())
                row.EmplaceStrict(colIndex);

            auto& cell = *row[colIndex];

            attr = FindAttribute(tag, "t"_str);

            auto vTag = tag.FindTag("v"_str);

            if (vTag && vTag->values) {
                auto v = *vTag->values[0];

                if (v.isTag())
                    return LoadError::INVALID_FILE;

                if (attr && attr->value == "s"_str) {
                    unsigned strIndex;

                    strIndex << v.GetString().Get();

                    if (strIndex >= strings.getLength())
                        return LoadError::INVALID_FILE;

                    cell.SetString(*strings[strIndex]);
                }
                else {
                    cell.SetString(*v.GetString());
                }
            }

            attr = FindAttribute(tag, "s"_str);

            if (attr) {
                unsigned formatIndex;

                formatIndex << attr->value;

                if (formatIndex >= formats.getLength())
                    return LoadError::INVALID_FILE;

                if (formats[formatIndex] == Format::TIME) {
                    ACTL::i64 time;

                    time << cell.GetString();

                    //time -= 1;

                    time -= 25569;

                    cell.SetTime(Time::FromUnixTime(time * 86400));
                }
            }

            return LoadError::NONE;
        }

        LoadError EmplaceRow(const ACTL::Array<ACTL::String>& strings, const ACTL::Array<Format>& formats, const AXP::Tag& tag, ACTL::Array<Table::Row>& rows) {
            auto rAttr = FindAttribute(tag, "r"_str);

            if (!rAttr)
                return LoadError::INVALID_FILE;

            unsigned rowIndex;

            rowIndex << rAttr->value;

            if (rowIndex >= rows.getLength())
                rows.EmplaceStrict(rowIndex);

            for (auto& value : tag.values) {
                if (value.isString())
                    continue;

                auto& c = *value.GetTag();

                if (c.name != "c"_str)
                    return LoadError::INVALID_FILE;

                auto error = EmplaceCell(strings, formats, c, *rows[rowIndex]);

                if (error != LoadError::NONE)
                    return error;
            }

            return LoadError::NONE;
        }

        LoadError LoadSheet(const ACTL::Array<ACTL::String>& strings, const ACTL::Array<Format>& formats, const ACTL::String& archive, ACTL::Array<Table::Row>& rows) {
            AXP::Tag root = {};

            auto error = LoadFile(archive, "xl/worksheets/sheet1.xml"_str, root);

            if (error != LoadError::NONE)
                return error;

            auto sheetData = root.FindTag("sheetData"_str);

            if (!sheetData)
                return LoadError::INVALID_FILE;

            for (auto& value : sheetData->values) {
                if (value.isString())
                    continue;

                auto& rowTag = *value.GetTag();

                if (rowTag.name != "row"_str)
                    return LoadError::INVALID_FILE;

                error = EmplaceRow(strings, formats, rowTag, rows);

                if (error != LoadError::NONE)
                    return error;
            }

            return LoadError::NONE;
        }
    }

    LoadError Table::LoadXlsx(const ACTL::String& file) noexcept {
        ACTL::Array<ACTL::String> strings = {};

        auto error = LoadError::NONE;

        try {
            error = Xlsx::LoadStrings(file, strings);

            if (error != LoadError::NONE)
                return error;

            ACTL::Array<Xlsx::Format> formats = {};

            error = Xlsx::LoadStyles(file, formats);

            if (error != LoadError::NONE)
                return error;

            error = Xlsx::LoadSheet(strings, formats, file, rows);

            if (rows)
                rows.EraseStrict(0);
        }
        catch (const ACTL::AccessError&) {
            error = LoadError::PAPERS_FAIL;
        }

        return error;
    }
}