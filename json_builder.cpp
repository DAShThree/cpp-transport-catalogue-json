#include "json_builder.h"

#include <utility>

namespace json {

using namespace std::literals;

Builder::Builder()
    : nodes_stack_{&root_} {
}

Builder::KeyItemContext Builder::Key(std::string key) {
    if (nodes_stack_.empty() || !nodes_stack_.back()->IsMap() || key_.has_value()) {
        throw std::logic_error("Invalid context for Key()"s);
    }
    key_ = std::move(key);
    return *this;
}

Builder::BaseContext Builder::Value(Node::Value value) {
    Node node = std::visit([](auto&& val) {
        return Node(std::forward<decltype(val)>(val));
    }, std::move(value));

    AddNode(std::move(node));
    return *this;
}

Builder::DictItemContext Builder::StartDict() {
    Node* inserted = AddNode(Dict{});
    nodes_stack_.push_back(inserted);
    return *this;
}

Builder::ArrayItemContext Builder::StartArray() {
    Node* inserted = AddNode(Array{});
    nodes_stack_.push_back(inserted);
    return *this;
}

Builder::BaseContext Builder::EndDict() {
    if (nodes_stack_.empty() || !nodes_stack_.back()->IsMap() || key_.has_value()) {
        throw std::logic_error("Invalid context for EndDict()"s);
    }
    nodes_stack_.pop_back();
    return *this;
}

Builder::BaseContext Builder::EndArray() {
    if (nodes_stack_.empty() || !nodes_stack_.back()->IsArray()) {
        throw std::logic_error("Invalid context for EndArray()"s);
    }
    nodes_stack_.pop_back();
    return *this;
}

Node Builder::Build() {
    if (!nodes_stack_.empty()) {
        throw std::logic_error("JSON object is not finished"s);
    }
    return std::move(root_);
}

Node* Builder::AddNode(Node value) {
    if (nodes_stack_.empty()) {
        throw std::logic_error("JSON object is already built"s);
    }

    Node* top = nodes_stack_.back();

    if (top == &root_ && root_.IsNull()) {
        nodes_stack_.pop_back();
        root_ = std::move(value);
        return &root_;
    }

    if (top->IsArray()) {
        Array& arr = const_cast<Array&>(top->AsArray());
        arr.emplace_back(std::move(value));
        return &arr.back();
    }

    if (top->IsMap() && key_.has_value()) {
        Dict& dict = const_cast<Dict&>(top->AsMap());
        auto [it, _] = dict.emplace(std::move(*key_), std::move(value));
        key_.reset();
        return &it->second;
    }

    throw std::logic_error("Invalid context for adding a value"s);
}

} // namespace json