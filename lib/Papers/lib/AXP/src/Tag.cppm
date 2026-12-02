export module AXP:Tag;

import :Defines;

namespace AXP {
    export class Value;

    export struct Attribute {
        ACTL::String name;

        ACTL::String value;

        constexpr bool isValid() const noexcept {
            return name && value;
        }

        constexpr operator bool() const noexcept {
            return isValid();
        }
    };

    export struct Tag {
        ACTL::String name;

        ACTL::Array<Attribute> attributes;

        ACTL::Array<Value> values;

        constexpr bool isValid() const noexcept {
            return name;
        }

        constexpr operator bool() const noexcept {
            return isValid();
        }

        constexpr ACTL::Option<Tag&> FindTag(const ACTL::String& name) noexcept;

        constexpr ACTL::Option<const Tag&> FindTag(const ACTL::String& name) const noexcept;

        constexpr ACTL::Array<Tag*> TraceTag(const ACTL::String& name) noexcept;

        constexpr ACTL::Array<const Tag*> TraceTag(const ACTL::String& name) const noexcept;
    };

    export class Value {
        ACTL::Option<ACTL::String, Tag> option = ACTL::String();

    public:
        constexpr Value() noexcept {};

        constexpr Value(const Value& other) noexcept : option(other.option) {};

        constexpr Value(Value&& other) noexcept : option(ACTL::Move(other.option)) {};

        constexpr ~Value() noexcept {};

        constexpr Value& operator =(const Value& other) noexcept {
            option = other.option;

            return *this;
        }

        constexpr Value& operator =(Value&& other) noexcept {
            option = ACTL::Move(other.option);

            return *this;
        }

        template <typename... Args>
        constexpr ACTL::String& SetString(Args&&... args) noexcept {
            return option.Set<ACTL::String>(ACTL::Forward<Args>(args)...);
        }

        template <typename... Args>
        constexpr Tag& SetTag(Args&&... args) noexcept {
            return option.Set<Tag>(ACTL::Forward<Args>(args)...);
        }

        constexpr ACTL::Option<ACTL::String&> GetString() noexcept {
            if (option.is<ACTL::String>())
                return option.Get<ACTL::String>();

            return ACTL::Void();
        }

        constexpr ACTL::Option<const ACTL::String&> GetString() const noexcept {
            if (option.is<ACTL::String>())
                return option.Get<ACTL::String>();

            return ACTL::Void();
        }

        constexpr ACTL::Option<Tag&> GetTag() noexcept {
            if (option.is<Tag>())
                return option.Get<Tag>();

            return ACTL::Void();
        }

        constexpr ACTL::Option<const Tag&> GetTag() const noexcept {
            if (option.is<Tag>())
                return option.Get<Tag>();

            return ACTL::Void();
        }

        template <typename Return = void>
        constexpr Return Visit(auto&& ifString, auto&& ifTag) noexcept {
            return option.Visit<Return>(
                ACTL::Forward(ifString),
                ACTL::Forward(ifTag)
            );
        }

        template <typename Return = void>
        constexpr Return Visit(auto&& ifString, auto&& ifTag) const noexcept {
            return option.Visit<Return>(
                ACTL::Forward(ifString),
                ACTL::Forward(ifTag)
            );
        }

        constexpr Value& IfString(auto&& func) noexcept {
            option.IfIs<ACTL::String>(ACTL::Forward(func));

            return *this;
        }

        constexpr const Value& IfString(auto&& func) const noexcept {
            option.IfIs<ACTL::String>(ACTL::Forward(func));

            return *this;
        }

        constexpr Value& IfTag(auto&& func) noexcept {
            option.IfIs<Tag>(ACTL::Forward(func));

            return *this;
        }

        constexpr const Value& IfTag(auto&& func) const noexcept {
            option.IfIs<Tag>(ACTL::Forward(func));

            return *this;
        }

        constexpr bool isString() const noexcept {
            return option.is<ACTL::String>();
        }

        constexpr bool isTag() const noexcept {
            return option.is<Tag>();
        }

        constexpr bool isValid() const noexcept {
            return isString() || GetTag()->isValid();
        }

        constexpr operator bool() const noexcept {
            return isValid();
        }
    };

    constexpr ACTL::Option<Tag&> Tag::FindTag(const ACTL::String& name) noexcept {
        if (this->name == name)
            return *this;

        for (auto& value : values) {
            if (value.isString())
                continue;

            auto tag = value.GetTag()->FindTag(name);

            if (tag)
                return tag;
        }

        return ACTL::Void();
    }

    constexpr ACTL::Option<const Tag&> Tag::FindTag(const ACTL::String& name) const noexcept{
        if (this->name == name)
            return *this;

        for (auto& value : values) {
            if (value.isString())
                continue;

            auto tag = value.GetTag()->FindTag(name);

            if (tag)
                return tag;
        }

        return ACTL::Void();
    }

    constexpr bool TraceTagSt(const ACTL::String& name, Tag& tag, ACTL::Array<Tag*>& trace) noexcept {
        trace.EmplaceBack(&tag);

        if (tag.name == name)
            return true;

        for (auto& value : tag.values) {
            if (value.isString())
                continue;

            if (TraceTagSt(name, value.GetTag(), trace))
                return true;
        }

        trace.EraseBack();

        return false;
    }

    constexpr bool TraceTagSt(const ACTL::String& name, const Tag& tag, ACTL::Array<const Tag*>& trace) noexcept {
        trace.EmplaceBack(&tag);

        if (tag.name == name)
            return true;

        for (auto& value : tag.values) {
            if (value.isString())
                continue;

            if (TraceTagSt(name, value.GetTag(), trace))
                return true;
        }

        trace.EraseBack();

        return false;
    }

    constexpr ACTL::Array<Tag*> Tag::TraceTag(const ACTL::String& name) noexcept {
        ACTL::Array<Tag*> trace = {};

        TraceTagSt(name, *this, trace);

        return trace;
    }

    constexpr ACTL::Array<const Tag*> Tag::TraceTag(const ACTL::String& name) const noexcept {
        ACTL::Array<const Tag*> trace = {};

        TraceTagSt(name, *this, trace);

        return trace;
    }
}