export module AXP:Parsing;

import :Tag;
import :Defines;

namespace AXP {
    export enum class ParsingError : ACTL::u8 {
        NONE,
        INVALID_HEADER,
        INVALID_XML,
        INVALID_TAG_NAME,
        INVALID_TAG_ATTRIBUTE_NAME,
        INVALID_TAG_ATTRIBUTE_VALUE,
        INVALID_ENTITY_REFERENCE,
        INVALID_TAG_END,
        INVALID_COMMENT,
        INVALID_CDATA,
        AXP_FAIL
    };

    export struct ParsingResult {
        Tag root;

        ParsingError error;

        constexpr bool isSuccess() const noexcept {
            return error == ParsingError::NONE;
        }

        constexpr operator bool() const noexcept {
            return isSuccess();
        }
    };

    export constexpr ParsingResult Parse(const ACTL::String& data) noexcept;

    using Iterator = const char*;

    constexpr ParsingError ReadHeader(Iterator& begin, Iterator end) noexcept {
        enum {
            SEARCH,
            CHECK_START,
            READ,
            CHECK_END
        } state = SEARCH;

        while (true) {
            if (begin >= end)
                return ParsingError::INVALID_XML;

            auto symbol = *begin;

            switch (state) {
            case SEARCH:
                switch (symbol) {
                case '<':
                    state = CHECK_START;
                case ' ':
                case '\n':
                    break;
                default:
                    return ParsingError::INVALID_XML;
                }
                break;
            case CHECK_START:
                switch (symbol) {
                case '?':
                    state = READ;
                    break;
                default:
                    return ParsingError::INVALID_HEADER;
                }
                break;
            case READ:
                switch (symbol) {
                case '?':
                    state = CHECK_END;
                default:
                    break;
                }
                break;
            case CHECK_END:
                switch (symbol) {
                case '>':
                    begin += 1;
                    return ParsingError::NONE;
                default:
                    return ParsingError::INVALID_HEADER;
                }
                break;
            }

            begin += 1;
        }
    }

    constexpr bool ReadHeaderTest() noexcept {
        auto header = "  <?   dcsd     ?>"_str;

        Iterator begin = header.begin();

        Iterator end = header.end();

        auto result = ReadHeader(begin, end);

        if ((end != begin) || (result != ParsingError::NONE))
            return false;

        header = "<?  ?l"_str;

        begin = header.begin();

        end = header.end();

        result = ReadHeader(begin, end);

        if (result != ParsingError::INVALID_HEADER)
            return false;

        return true;
    }

    static_assert(ReadHeaderTest(), "ReadHeader test is FAILED!");

    constexpr ParsingError ReadTagAttributes(Iterator& begin, Iterator end, ACTL::Array<Attribute>& attributes) noexcept {
        enum {
            SEARCH_NAME,
            READ_NAME,
            SEARCH_VALUE,
            READ_VALUE
        } state = SEARCH_NAME;

        while (true) {
            if (begin >= end)
                return ParsingError::INVALID_XML;

            auto symbol = *begin;

            switch (state) {
            case SEARCH_NAME:
                switch (symbol) {
                case ' ':
                    break;
                case '>':
                case '/':
                    return ParsingError::NONE;
                default:
                    auto s = ACTL::Symbol::FromChar(symbol);
                    if (!s)
                        return ParsingError::INVALID_TAG_ATTRIBUTE_NAME;
                    attributes.EmplaceBack().name.EmplaceBack(s);
                    state = READ_NAME;
                    break;
                }
                break;
            case READ_NAME:
                switch (symbol) {
                case ' ':
                case '\n':
                case '\r':
                    break;
                case '/':
                case '>':
                    return ParsingError::INVALID_TAG_ATTRIBUTE_NAME;
                case '=':
                    if (!attributes.last()->name)
                        return ParsingError::INVALID_TAG_ATTRIBUTE_NAME;
                    state = SEARCH_VALUE;
                    break;
                default:
                    auto s = ACTL::Symbol::FromChar(symbol);
                    if (!s)
                        return ParsingError::INVALID_TAG_ATTRIBUTE_NAME;
                    attributes.last()->name.EmplaceBack(s);
                    break;
                }
                break;
            case SEARCH_VALUE:
                switch (symbol) {
                case ' ':
                case '\n':
                case '\r':
                    break;
                case '\"':
                    state = READ_VALUE;
                    break;
                default:
                    return ParsingError::INVALID_TAG_ATTRIBUTE_VALUE;
                }
                break;
            case READ_VALUE:
                if (symbol == '\"') {
                    state = SEARCH_NAME;
                    break;
                }
                auto s = ACTL::Symbol::FromSequence(begin);
                if (!s)
                    return ParsingError::INVALID_TAG_ATTRIBUTE_VALUE;
                begin += s->GetUtf8Length() - 1;
                attributes.last()->value.EmplaceBack(*s);
                break;
            }

            begin += 1;
        }
    }

    constexpr bool ReadTagAttributesTest() noexcept {
        ACTL::Array<Attribute> attributes = {};

        auto text = "type=\"0>\" w=\"none\">"_str;

        Iterator begin = text.begin();

        Iterator end = text.end();

        auto result = ReadTagAttributes(begin, end, attributes);

        if (result != ParsingError::NONE)
            return false;

        if (attributes[0]->name != "type"_str || attributes[0]->value != "0>"_str)
            return false;

        if (attributes[1]->name != "w"_str || attributes[1]->value != "none"_str)
            return false;

        return true;
    }

    static_assert(ReadTagAttributesTest(), "ReadTagAttributes test is FAILED!");

    constexpr ParsingError ReadString(Iterator& begin, Iterator end, ACTL::String& string) noexcept {
        enum {
            READ_NORMAL,
            READ_ENTITY,
            FINISH_ENTITY
        } state = READ_NORMAL;

        ACTL::String entity = {};

        while (true) {
            if (begin >= end)
                return ParsingError::INVALID_XML;

            auto symbol = *ACTL::Symbol::FromSequence(begin);

            switch (state) {
            case READ_NORMAL:
                switch (symbol) {
                case '<':
                    return ParsingError::NONE;
                case '&':
                    state = READ_ENTITY;
                    entity.Clear();
                    break;
                case '\r':
                    break;
                default:
                    string.EmplaceBack(symbol);
                    break;
                }
                break;
            case READ_ENTITY:
                if (symbol != ';'_sym) {
                    entity.EmplaceBack(symbol);
                    break;
                }
            case FINISH_ENTITY:
                if (entity == "lt"_str)
                    string.EmplaceBack('<'_sym);
                else if (entity == "gt"_str)
                    string.EmplaceBack('>'_sym);
                else if (entity == "amp"_str)
                    string.EmplaceBack('&'_sym);
                else if (entity == "apos"_str)
                    string.EmplaceBack('\''_sym);
                else if (entity == "quot"_str)
                    string.EmplaceBack('\"'_sym);
                else {
                    string.EmplaceBack('&'_sym);
                    string += entity;
                    string.EmplaceBack(';'_sym);
                }
                state = READ_NORMAL;
                break;
            }

            begin += symbol.GetUtf8Length();
        }
    }

    constexpr bool ReadStringTest() noexcept {
        ACTL::String string = {};

        auto text = "&gt;Любитель яблок &amp;&amp; beer.<"_str;

        Iterator begin = text.begin();

        Iterator end = text.end();

        auto result = ReadString(begin, end, string);

        if (result != ParsingError::NONE)
            return false;

        if (string != ">Любитель яблок && beer."_str)
            return false;

        return true;
    }

    static_assert(ReadStringTest(), "ReadString test is FAILED!");

    constexpr ParsingError ReadCdata(Iterator& begin, Iterator end, ACTL::String& string) noexcept {
        enum {
            CHECK_START,
            READ,
            CHECK_END
        } state = CHECK_START;

        constexpr auto cdataStr = "CDATA["_str;

        ACTL::u8 symIndex = 0;

        ACTL::u8 step = 1;

        while (true) {
            if (begin >= end)
                return ParsingError::INVALID_XML;

            switch (state) {
            case CHECK_START:
                if (symIndex == cdataStr.getByteLength()) {
                    state = READ;
                    symIndex = 0;
                    begin -= 1;
                    break;
                }
                if (cdataStr.begin()[symIndex] != *begin)
                    return ParsingError::INVALID_CDATA;
                symIndex += 1;
                break;
            case CHECK_END:
                if (symIndex) {
                    if (*begin == '>')
                        return ParsingError::NONE;
                    string.EmplaceBack(']'_sym);
                }
                else if (*begin == ']') {
                    symIndex = 1;
                    break;
                }
                state = READ;
                string.EmplaceBack(']'_sym);
            case READ:
                if (*begin == ']') {
                    symIndex = 0;
                    step = 1;
                    state = CHECK_END;
                    break;
                }
                else if (*begin == '\r') {
                    step = 1;
                    break;
                }
                auto s = *ACTL::Symbol::FromSequence(begin);
                step = s.GetUtf8Length();
                string.EmplaceBack(s);
                break;
            }

            begin += step;
        }
    }

    constexpr bool ReadCdataTest() noexcept {
        auto test = "CDATA[Something.]]]]>"_str;

        ACTL::String string = {};

        Iterator begin = test.begin();

        Iterator end = test.end();

        if (ReadCdata(begin, end, string) != ParsingError::NONE)
            return false;

        if (string != "Something.]]"_str)
            return false;

        test = "CDATA[<content></content>]]>"_str;

        string = {};

        begin = test.begin();

        end = test.end();

        if (ReadCdata(begin, end, string) != ParsingError::NONE)
            return false;

        if (string != "<content></content>"_str)
            return false;

        return true;
    }

    static_assert(ReadCdataTest(), "ReadCdata test is FAILED!");

    constexpr ParsingError ReadTag(Iterator& begin, Iterator end, Tag& tag) noexcept {
        enum {
            READ_NAME,
            READ_ATTRIBUTES,
            READ_BODY,
            CHECK_TAG,
            CHECK_COMMENT_START,
            PASS_COMMENT,
            CHECK_COMMENT_END,
            READ_CDATA,
            CHECK_END,
            CHECK_SHORT_END
        } state = READ_NAME;

        ParsingError error = ParsingError::NONE;

        constexpr auto cdataStr = "CDATA["_str;

        ACTL::u16 symIndex = 0;

        ACTL::u8 commIndex = 0;

        while (true) {
            if (begin >= end)
                return ParsingError::INVALID_XML;

            switch (state) {
            case READ_NAME:
                switch (*begin) {
                case '/':
                    if (!tag.name)
                        return ParsingError::INVALID_TAG_NAME;
                    state = CHECK_SHORT_END;
                    break;
                case '>':
                    if (!tag.name)
                        return ParsingError::INVALID_TAG_NAME;
                    state = READ_BODY;
                    break;
                case ' ':
                    if (!tag.name)
                        return ParsingError::INVALID_TAG_NAME;
                    state = READ_ATTRIBUTES;
                    break;
                default:
                    auto s = ACTL::Symbol::FromChar(*begin);
                    if (!s)
                        return ParsingError::INVALID_TAG_NAME;
                    tag.name.EmplaceBack(*s);
                    break;
                }
                break;
            case READ_ATTRIBUTES:
                error = ReadTagAttributes(begin, end, tag.attributes);
                if (error != ParsingError::NONE)
                    return error;
                begin += 1;
                if (*begin == '>')
                    return ParsingError::NONE;
                state = READ_BODY;
            case READ_BODY:
                if (*begin == '<') {
                    state = CHECK_TAG;
                    break;
                }
                if (!tag.values || tag.values.last()->isTag())
                    tag.values.EmplaceBack().SetString();
                error = ReadString(begin, end, tag.values.last()->GetString());
                if (error != ParsingError::NONE)
                    return error;
                state = CHECK_TAG;
                break;
            case CHECK_TAG:
                if (*begin == '/') {
                    state = CHECK_END;
                    break;
                }
                if (*begin == '!') {
                    state = CHECK_COMMENT_START;
                    break;
                }
                error = ReadTag(begin, end, tag.values.EmplaceBack().SetTag());
                if (error != ParsingError::NONE)
                    return error;
                state = READ_BODY;
                break;
            case CHECK_COMMENT_START:
                if (*begin == '[') {
                    state = READ_CDATA;
                    commIndex = 0;
                    break;
                }
                else if (*begin != '-')
                    return ParsingError::INVALID_COMMENT;
                if (!commIndex) {
                    commIndex = 1;
                    break;
                }
                commIndex = 0;
                state = PASS_COMMENT;
                break;
            case PASS_COMMENT:
                if (*begin == '-')
                    state = CHECK_COMMENT_END;
                break;
            case CHECK_COMMENT_END:
                if (commIndex) {
                    if (*begin != '>')
                        return ParsingError::INVALID_COMMENT;
                    state = READ_BODY;
                }
                else {
                    if (*begin == '-')
                        commIndex = 1;
                    else
                        state = PASS_COMMENT;
                }
                break;
            case READ_CDATA:
                if (!tag.values || tag.values.last()->isTag())
                    tag.values.EmplaceBack().SetString();
                error = ReadCdata(begin, end, tag.values.last()->GetString());
                if (error != ParsingError::NONE)
                    return error;
                state = READ_BODY;
                break;
            case CHECK_SHORT_END:
                if (*begin == '>')
                    return ParsingError::NONE;
                return ParsingError::INVALID_TAG_END;
            case CHECK_END:
                if (symIndex == tag.name.getByteLength()) {
                    if (*begin == '>')
                        return ParsingError::NONE;
                    else
                        return ParsingError::INVALID_TAG_END;
                }
                if (*begin != tag.name.begin()[symIndex])
                    return ParsingError::INVALID_TAG_END;
                symIndex += 1;
                break;
            }

            begin += 1;
        }
    }

    constexpr bool ReadTagTest() noexcept {
        auto text = "tag attr=\"value\">A string.</tag>"_str;

        Tag tag = {};

        Iterator begin = text.begin();

        Iterator end = text.end();

        if (ReadTag(begin, end, tag) != ParsingError::NONE)
            return false;

        if (tag.name != "tag"_str || *tag.values[0]->GetString() != "A string."_str)
            return false;

        if (tag.attributes[0]->name != "attr"_str || tag.attributes[0]->value != "value"_str)
            return false;

        text = "tag attr=\"value\"/>"_str;

        tag = {};

        begin = text.begin();

        end = text.end();

        if (ReadTag(begin, end, tag) != ParsingError::NONE)
            return false;

        if (tag.name != "tag"_str || tag.values)
            return false;

        if (tag.attributes[0]->name != "attr"_str || tag.attributes[0]->value != "value"_str)
            return false;

        text = "tag>A string.<!-- Comment --></tag>"_str;

        tag = {};

        begin = text.begin();

        end = text.end();

        if (ReadTag(begin, end, tag) != ParsingError::NONE)
            return false;

        if (tag.name != "tag"_str || *tag.values[0]->GetString() != "A string."_str)
            return false;

        if (tag.values.getLength() != 1)
            return false;

        text = "tag><![CDATA[<content></content>]]></tag>"_str;

        tag = {};

        begin = text.begin();

        end = text.end();

        if (ReadTag(begin, end, tag) != ParsingError::NONE)
            return false;

        if (tag.name != "tag"_str || *tag.values[0]->GetString() != "<content></content>"_str)
            return false;

        return true;
    }

    static_assert(ReadTagTest(), "ReadTag test is FAILED!");

    export constexpr ParsingResult Parse(const ACTL::String& data) noexcept {
        ParsingResult result = {};

        Iterator begin = data.begin();

        Iterator end = data.end();

        bool headerIsRead = false;

        ACTL::u8 commIndex = 0;

        enum {
            SEARCH_TAG,
            CHECK_TAG,
            READ_HEADER,
            CHECK_HEADER_END,
            CHECK_COMMENT_START,
            PASS_COMMENT,
            CHECK_COMMENT_END
        } state = SEARCH_TAG;

        while (begin < end) {
            switch (state) {
            case SEARCH_TAG:
                switch (*begin) {
                case '<':
                    state = CHECK_TAG;
                case ' ':
                case '\n':
                case '\r':
                    break;
                default:
                    result.error = ParsingError::INVALID_XML;
                    return result;
                }
                break;
            case CHECK_TAG:
                switch (*begin) {
                case '?':
                    if (headerIsRead) {
                        result.error = ParsingError::INVALID_XML;
                        return result;
                    }
                    state = READ_HEADER;
                    break;
                case '!':
                    state = CHECK_COMMENT_START;
                    break;
                default:
                    try {
                        result.error = ReadTag(begin, end, result.root);
                    }
                    catch (const ACTL::AccessError&) {
                        result.error = ParsingError::AXP_FAIL;
                    }
                    return result;
                }
                break;
            case READ_HEADER:
                switch (*begin) {
                case '?':
                    state = CHECK_HEADER_END;
                default:
                    break;
                }
                break;
            case CHECK_HEADER_END:
                if (*begin == '>') {
                    state = SEARCH_TAG;
                    headerIsRead = true;
                    break;
                }
                result.error = ParsingError::INVALID_HEADER;
                return result;
            case CHECK_COMMENT_START:
                if (*begin != '-') {
                    result.error = ParsingError::INVALID_COMMENT;
                    return result;
                }
                if (commIndex) {
                    state = PASS_COMMENT;
                    commIndex = 0;
                }
                else
                    commIndex = 1;
                break;
            case PASS_COMMENT:
                if (*begin == '-')
                    state = CHECK_COMMENT_END;
                break;
            case CHECK_COMMENT_END:
                if (commIndex) {
                    if (*begin == '>') {
                        state = SEARCH_TAG;
                        commIndex = 0;
                        break;
                    }
                    result.error = ParsingError::INVALID_COMMENT;
                    return result;
                }
                if (*begin == '-')
                    commIndex = 1;
                else
                    state = PASS_COMMENT;
                break;
            }

            begin += 1;
        }

        return result;
    }

    constexpr bool ParseTest() noexcept {
        ACTL::String data = "<?xml ?><root>A string.<der attr=\"0\"/></root>"_str;

        auto result = Parse(data);

        if (!result || result.root.name != "root"_str || !result.root.values)
            return false;

        if (*result.root.values[0]->GetString() != "A string."_str)
            return false;

        auto& der = *result.root.values[1]->GetTag();

        if (der.name != "der"_str || der.attributes[0]->name != "attr"_str)
            return false;

        if (der.attributes[0]->value != "0"_str || der.values)
            return false;

        data = "<?xml ?><!-- Comment --><root/>"_str;

        result = Parse(data);

        if (!result || result.root.name != "root"_str)
            return false;

        return true;
    }

    static_assert(ParseTest(), "Parse test is FAILED!");
}