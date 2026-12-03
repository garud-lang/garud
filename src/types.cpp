#include "garud/types.hpp"

namespace garud {

namespace {
TypePtr make(TypeKind k) {
    auto t = std::make_shared<Type>();
    t->kind = k;
    return t;
}
}  // namespace

TypePtr Type::intT() { static const TypePtr t = make(TypeKind::Int); return t; }
TypePtr Type::floatT() { static const TypePtr t = make(TypeKind::Float); return t; }
TypePtr Type::boolT() { static const TypePtr t = make(TypeKind::Bool); return t; }
TypePtr Type::stringT() { static const TypePtr t = make(TypeKind::String); return t; }
TypePtr Type::voidT() { static const TypePtr t = make(TypeKind::Void); return t; }

TypePtr Type::array(TypePtr elem) {
    auto t = std::make_shared<Type>();
    t->kind = TypeKind::Array;
    t->elem = std::move(elem);
    return t;
}

TypePtr Type::structT(std::string name) {
    auto t = std::make_shared<Type>();
    t->kind = TypeKind::Struct;
    t->name = std::move(name);
    return t;
}

std::string Type::toString() const {
    switch (kind) {
        case TypeKind::Int: return "int";
        case TypeKind::Float: return "float";
        case TypeKind::Bool: return "bool";
        case TypeKind::String: return "string";
        case TypeKind::Array: return "[" + (elem ? elem->toString() : std::string("?")) + "]";
        case TypeKind::Struct: return name;
        case TypeKind::Void: return "nothing";
    }
    return "?";
}

bool sameType(const TypePtr& a, const TypePtr& b) {
    if (!a || !b) return a == b;
    if (a->kind != b->kind) return false;
    switch (a->kind) {
        case TypeKind::Array: return sameType(a->elem, b->elem);
        case TypeKind::Struct: return a->name == b->name;
        default: return true;
    }
}

}  // namespace garud
