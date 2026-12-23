#pragma once

#include "json.h"

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace json {

class Builder {
private:
    class BaseContext;
    class DictItemContext;
    class KeyItemContext;
    class ArrayItemContext;

public:
    Builder();

    KeyItemContext Key(std::string key);
    BaseContext Value(Node::Value value);
    DictItemContext StartDict();
    ArrayItemContext StartArray();
    BaseContext EndDict();
    BaseContext EndArray();
    Node Build();

private:
    class BaseContext {
    public:
        BaseContext(Builder& builder)
            : builder_(builder) {
        }

        Node Build() {
            return builder_.Build();
        }
        KeyItemContext Key(std::string key) {
            return builder_.Key(std::move(key));
        }
        BaseContext Value(Node::Value value) {
            return builder_.Value(std::move(value));
        }
        DictItemContext StartDict() {
            return builder_.StartDict();
        }
        ArrayItemContext StartArray() {
            return builder_.StartArray();
        }
        BaseContext EndDict() {
            return builder_.EndDict();
        }
        BaseContext EndArray() {
            return builder_.EndArray();
        }

    protected:
        Builder& builder_;
    };

    class DictItemContext : public BaseContext {
    public:
        using BaseContext::BaseContext;
        using BaseContext::Key;
        using BaseContext::EndDict;

        Node Build() = delete;
        BaseContext Value(Node::Value value) = delete;
        DictItemContext StartDict() = delete;
        ArrayItemContext StartArray() = delete;
        BaseContext EndArray() = delete;
    };

    class ArrayItemContext : public BaseContext {
    public:
        using BaseContext::BaseContext;
        using BaseContext::StartDict;
        using BaseContext::StartArray;
        using BaseContext::EndArray;

        ArrayItemContext Value(Node::Value value) {
            BaseContext::Value(std::move(value));
            return ArrayItemContext(builder_);
        }

        Node Build() = delete;
        KeyItemContext Key(std::string key) = delete;
        BaseContext EndDict() = delete;
    };

    class KeyItemContext : public BaseContext {
    public:
        using BaseContext::BaseContext;
        using BaseContext::StartDict;
        using BaseContext::StartArray;

        DictItemContext Value(Node::Value value) {
            BaseContext::Value(std::move(value));
            return DictItemContext(builder_);
        }

        Node Build() = delete;
        KeyItemContext Key(std::string key) = delete;
        BaseContext EndDict() = delete;
        BaseContext EndArray() = delete;
    };

    Node* AddNode(Node value);

    Node root_;
    std::vector<Node*> nodes_stack_;
    std::optional<std::string> key_;
};

} // namespace json