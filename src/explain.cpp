#include "garud/explain.hpp"

namespace garud {

namespace {

const std::vector<CodeInfo> kCodes = {
    // ---- lexical and syntax errors -------------------------------------------------
    {"E0101", "unexpected character", R"(The lexer found a character that is not part of Garud.
Outside string literals only ASCII letters, digits, `_`, whitespace and the
operators and delimiters from the language reference are allowed.

    keep x = 5 @ 3      // error: `@` is not an operator

Remove the character, or put it inside a string literal: "a@b".)"},

    {"E0102", "unterminated string literal", R"(A string literal was opened with `"` but never closed on the same line.
String literals cannot span several lines; use `\n` for a line break.

    write("hello)    // error

    write("hello")   // ok)"},

    {"E0103", "unknown escape sequence", R"(A backslash in a string literal was followed by a character that is not a
valid escape. The valid escapes are `\n`, `\t`, `\r`, `\0`, `\\` and `\"`.

    write("C:\temp\file")   // error: `\f` is not an escape

    write("C:\\temp\\file")  // ok)"},

    {"E0104", "invalid number literal", R"(A number was directly followed by letters or an underscore.

    keep x = 12abc      // error

Put an operator or a space between the number and what follows. Digits may
be grouped with underscores *between* digits: `1_000_000`.)"},

    {"E0105", "number literal too large", R"(An integer literal does not fit into `int` (64-bit signed), or a float
literal is too large to represent.

    keep big = 9223372036854775808   // error: one more than the maximum

The largest `int` is 9223372036854775807. The smallest one cannot be written
as a literal; write `-9223372036854775807 - 1`.)"},

    {"E0106", "unterminated block comment", R"(A `/*` comment was never closed with `*/`. Block comments do not nest.

    /* this comment never ends
    task main() { }

Close the comment: `/* ... */`.)"},

    {"E0111", "unexpected token", R"(The parser expected one kind of token but found another.

    task main( { }        // error: expected `)`

Check for a missing or extra bracket, comma, colon or keyword near the
location marked in the error.)"},

    {"E0112", "statements on one line need a separator", R"(Each statement goes on its own line. A newline (or the end of the block) ends
a statement, so `;` is optional, but two statements on one line must be
separated with `;`. Blocks (`when`, `during`, `repeat`, `each`, tasks) do not
need one after their closing brace.

    keep x = 1 keep y = 2      // error: two statements on one line

    keep x = 1; keep y = 2     // ok
    keep x = 1                 // ok: one statement per line)"},

    {"E0113", "unclosed block", R"(A `{` was opened but the file ended before the matching `}`.

    task main() {
        write("hi")

Add the missing `}`. The error points at the brace that was left open.)"},

    {"E0114", "statement outside a function", R"(Only `task` and `shape` declarations are allowed at the top level of a file.
Statements (including `keep`, `var` and calls) must be inside a function body.

    write("hi")      // error

    task main() {
        write("hi")  // ok
    })"},

    {"E0115", "nested declaration", R"(Functions and structs can only be declared at the top level, not inside
another function or block. Move the declaration out of the block.)"},

    {"E0116", "chained comparison", R"(Comparison operators do not chain. `a < b < c` is rejected instead of
silently meaning `(a < b) < c`.

    when 1 < x < 10 { }          // error

    when 1 < x and x < 10 { }     // ok)"},

    {"E0117", "invalid assignment target", R"(The left side of `=` (or `+=`, `-=`, ...) must be a variable, an array
item such as `a[i]`, or a struct field such as `p.x`.

    f(x) = 3          // error
    a + b = 3         // error)"},

    {"E0118", "expression statement has no effect", R"(Only function calls can be used as a statement on their own. Other
expressions compute a value that would just be thrown away.

    x + 1             // error: has no effect
    x == 1            // error: did you mean `x = 1`?

Store the value with `keep`, assign it, or remove the statement.)"},

    {"E0119", "call of a non-function", R"(Only a function name can be followed by `(...)`.

    keep f = 3
    f(1)              // error: `f` is a variable, and there are no function values

    (a + b)(1)        // error)"},

    {"E0120", "nesting too deep", R"(Expressions or blocks are nested more than 200 levels deep. Split the code
into smaller functions or simplify the expression.)"},

    // ---- names and declarations ----------------------------------------------------
    {"E0201", "unknown variable", R"(A name was used that is not declared in the current function. Variables
are only visible after their `keep` or `var`, inside the block where they were declared,
and functions cannot see variables of other functions.

    task main() {
        write(total)    // error: `total` is not declared
    }

Declare it first (`keep total = 0`) or fix the spelling.)"},

    {"E0202", "unknown function", R"(A function was called that does not exist. Check the spelling, and note
that built-in functions are: show, write, size, append, take, read, root, magnitude.

    prnitln("hi")         // error: did you mean `write`?)"},

    {"E0203", "unknown type", R"(A type name was used that is neither built in (`int`, `float`, `bool`,
`string`) nor declared with `shape`.

    keep p: Point = Point { x: 1, y: 2 }   // error if `shape Point` is missing)"},

    {"E0204", "duplicate definition", R"(Two functions, or two structs, have the same name. Names of functions and
structs must be unique in a program, and a function cannot share a name with
a struct.)"},

    {"E0205", "variable declared twice", R"(Garud does not allow shadowing: a name that is already declared in the
function (including parameters and loop variables) cannot be declared again.

    keep x = 1
    keep x = 2         // error

Pick a new name, or declare the first one with `var` and assign to it:

    var x = 1
    x = 2)"},

    {"E0206", "duplicate field or parameter", R"(A shape declares two fields with the same name, or a function declares
two parameters with the same name.)"},

    {"E0207", "reserved name", R"(The name is already taken by something built in: a type (`int`, `float`,
`bool`, `string`) or a built-in function (show, write, size, append, take,
read, root, magnitude). Choose another name.)"},

    {"E0208", "problem with `main`", R"(Every program starts at `task main()`. It must exist, take no parameters and
return nothing.

    task main() {
        write("hello")
    })"},

    {"E0209", "unknown field", R"(A struct has no field with this name.

    shape Point { x: int, y: int }
    keep p = Point { x: 1, y: 2 }
    write(p.z)      // error: `Point` has no field `z`)"},

    {"E0210", "recursive struct", R"(A struct contains itself, directly or through other structs, so it would
need infinite memory.

    shape Node { next: Node }       // error

Use an array to break the cycle:

    shape Node { children: [Node] })"},

    // ---- types ---------------------------------------------------------------------
    {"E0301", "mismatched types", R"(A value has a different type than the place it is used in expects.
Garud never converts types implicitly.

    keep x: int = "five"        // error: expected `int`, found `string`
    keep y: float = 1           // error: expected `float`, found `int`

Convert explicitly with `as`:  `keep y: float = 1 as float`)"},

    {"E0302", "operator cannot be applied", R"(An operator was used with operand types it does not support. Arithmetic
needs two operands of the same numeric type; `+` also joins two strings;
`and`, `or` and `not` need `bool`; `%` needs `int`.

    keep a = 1 + 2.0            // error: `int` + `float`
    keep b = "n = " + 5         // error: `string` + `int`

    keep a = 1 as float + 2.0   // ok
    keep b = "n = " + 5 as string)"},

    {"E0303", "wrong number of arguments", R"(A function was called with more or fewer arguments than it declares.

    task add(a: int, b: int) gives int { yield a + b; }
    add(1)                     // error: takes 2 arguments)"},

    {"E0304", "invalid conversion", R"(The `as` operator supports: int -> float, float -> int, bool -> int,
int/float/bool -> string, and string -> int/float.

    keep b = 1 as bool          // error: compare instead: `1 != 0`
    keep n = 3 as int           // error: the value already has that type)"},

    {"E0305", "type annotations needed", R"(The type of a variable cannot be worked out from its value. This happens
with the empty array `[]`, which could hold anything.

    keep xs = []                // error

    keep xs: [int] = []         // ok)"},

    {"E0306", "value of a call that returns nothing", R"(A function without a return type returns nothing, so its result cannot be
stored, printed, compared or passed on.

    task greet() { write("hi"); }
    keep x = greet()            // error)"},

    {"E0307", "cannot index or access a field", R"(Only arrays and strings can be indexed with `[...]`, and only structs
have fields that can be read with `.name`.

    keep n = 5
    write(n[0])              // error
    write(n.value)           // error)"},

    {"E0308", "condition is not a bool", R"(`when` and `during` conditions must have type `bool`. Garud has no
"truthy" values.

    when count { }                // error: `int` is not `bool`

    when count != 0 { }           // ok)"},

    {"E0309", "problem in a struct initializer", R"(A struct literal must give every field exactly once.

    shape Point { x: int, y: int }
    keep a = Point { x: 1 }               // error: missing `y`
    keep b = Point { x: 1, x: 2, y: 3 }   // error: `x` given twice)"},

    {"E0310", "bad yield", R"(A `yield` does not match the function's declared return type.

    task f() gives int { yield "a" }    // error: expected `int`
    task g() { yield 1 }             // error: `g` returns nothing
    task h() gives int { yield }        // error: a value is required)"},

    // ---- mutability and control flow -----------------------------------------------
    {"E0401", "assignment to an immutable variable", R"(Variables are immutable unless declared with `var`. Function
parameters and `each` loop variables are immutable too (parameters can be
declared `var`). `append` and `take` change their array, so they need a
mutable one as well.

    keep x = 1
    x = 2                      // error

    var x = 1
    x = 2                      // ok)"},

    {"E0402", "`stop` or `skip` outside a loop", R"(`stop` and `skip` only make sense inside `during`, `repeat` or `each`.)"},

    {"E0403", "function may not return", R"(A function with a return type must return a value on every path.

    task sign(n: int) gives int {
        when n > 0 { yield 1 }
        when n < 0 { yield -1 }
    }                           // error: what if n == 0?

Add a final `yield`, or an `otherwise` branch that yields.)"},

    {"E0404", "cannot modify this value", R"(The thing being changed is not a variable that can be modified: a
temporary value (such as the result of a call), or a character of a string.
Strings are immutable; build a new string instead.

    make().x = 1               // error
    s[0] = "a"                 // error)"},

    // ---- runtime errors ------------------------------------------------------------
    {"E0501", "division by zero", R"(The right side of `/` or `%` was zero when the program ran.

    keep d = 0
    write(10 / d)            // runtime error

Check the divisor first: `when d != 0 { ... }`.)"},

    {"E0502", "integer overflow", R"(An `int` operation produced a result outside the 64-bit range
-9223372036854775808 through 9223372036854775807. Garud stops instead of silently
wrapping around. Use `float` when you need bigger magnitudes.)"},

    {"E0503", "index out of bounds", R"(An array or string index was negative or not smaller than the length.
Indices start at 0, so the last valid index is `size(x) - 1`.

    keep xs = [1, 2, 3]
    write(xs[3])             // runtime error: the length is 3)"},

    {"E0504", "take from an empty array", R"(`take` was called on an array with no items. Check `size(a) > 0` first.)"},

    {"E0505", "invalid text conversion", R"(`text as int` or `text as float` was applied to text that is not a valid
number. Only an optional sign followed by digits (and for floats a decimal
point or exponent) is accepted; spaces are not.

    keep n = "12a" as int       // runtime error)"},

    {"E0506", "square root of a negative number", R"(`root` was given a negative number. Check the value first.)"},

    {"E0507", "recursion limit reached", R"(Functions called each other more than 1000 levels deep. This almost always
means a recursive function is missing its base case.

    task f(n: int) gives int { yield f(n + 1); }   // never stops)"},

    {"E0508", "end of input", R"(`read()` was called but there was no more input to read from standard
input. Provide input (or pipe a file) when running the program.)"},

    {"E0509", "float out of range for int", R"(A float that is NaN, infinite or too large was converted with `as int`.)"},
};

}  // namespace

const std::vector<CodeInfo>& allCodeInfos() { return kCodes; }

const CodeInfo* findCodeInfo(std::string_view code) {
    for (const auto& c : kCodes)
        if (code == c.code) return &c;
    return nullptr;
}

}  // namespace garud
