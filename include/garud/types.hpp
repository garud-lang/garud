#pragma once

#include <memory>
#include <string>

namespace garud {

enum class TypeKind { Int, Float, Bool, String, Array, Struct, Void };

struct Type;
using TypePtr = std::shared_ptr<const Type>;

// Types are immutable and compared structurally with sameType().
struct Type {
    TypeKind kind;
    TypePtr elem;      // Array: element type
    std::string name;  // Struct: declared name

    static TypePtr intT();
    static TypePtr floatT();
    static TypePtr boolT();
    static TypePtr stringT();
    static TypePtr voidT();  // "nothing": the type of a call to a function without a return type
    static TypePtr array(TypePtr elem);
    static TypePtr structT(std::string name);

    bool isNumeric() const { return kind == TypeKind::Int || kind == TypeKind::Float; }
    std::string toString() const;  // "int", "[string]", "Point", "nothing"
};

bool sameType(const TypePtr& a, const TypePtr& b);

}  // namespace garud
