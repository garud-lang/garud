---
title: Error codes
description: Every Garud diagnostic, from E0101 to E0509, with what it means and how to fix it.
sidebar:
  label: Error codes
---

Every diagnostic Garud prints carries a stable code. Codes are grouped by phase: the first two digits after the `E`
tell you where the problem was found. You can read any entry below, or ask the compiler directly:

```sh
garud --codes            # list every code
garud --explain E0401    # long explanation of one code
```

## Overview

| Code | Meaning |
| --- | --- |
| [E0101](#e0101) | unexpected character |
| [E0102](#e0102) | unterminated string literal |
| [E0103](#e0103) | unknown escape sequence |
| [E0104](#e0104) | invalid number literal |
| [E0105](#e0105) | number literal too large |
| [E0106](#e0106) | unterminated block comment |
| [E0111](#e0111) | unexpected token |
| [E0112](#e0112) | statements on one line need a separator |
| [E0113](#e0113) | unclosed block |
| [E0114](#e0114) | statement outside a function |
| [E0115](#e0115) | nested declaration |
| [E0116](#e0116) | chained comparison |
| [E0117](#e0117) | invalid assignment target |
| [E0118](#e0118) | expression statement has no effect |
| [E0119](#e0119) | call of a non-function |
| [E0120](#e0120) | nesting too deep |
| [E0201](#e0201) | unknown variable |
| [E0202](#e0202) | unknown function |
| [E0203](#e0203) | unknown type |
| [E0204](#e0204) | duplicate definition |
| [E0205](#e0205) | variable declared twice |
| [E0206](#e0206) | duplicate field or parameter |
| [E0207](#e0207) | reserved name |
| [E0208](#e0208) | problem with `main` |
| [E0209](#e0209) | unknown field |
| [E0210](#e0210) | recursive struct |
| [E0301](#e0301) | mismatched types |
| [E0302](#e0302) | operator cannot be applied |
| [E0303](#e0303) | wrong number of arguments |
| [E0304](#e0304) | invalid conversion |
| [E0305](#e0305) | type annotations needed |
| [E0306](#e0306) | value of a call that returns nothing |
| [E0307](#e0307) | cannot index or access a field |
| [E0308](#e0308) | condition is not a bool |
| [E0309](#e0309) | problem in a struct initializer |
| [E0310](#e0310) | bad yield |
| [E0401](#e0401) | assignment to an immutable variable |
| [E0402](#e0402) | `stop` or `skip` outside a loop |
| [E0403](#e0403) | function may not return |
| [E0404](#e0404) | cannot modify this value |
| [E0501](#e0501) | division by zero |
| [E0502](#e0502) | integer overflow |
| [E0503](#e0503) | index out of bounds |
| [E0504](#e0504) | take from an empty array |
| [E0505](#e0505) | invalid text conversion |
| [E0506](#e0506) | square root of a negative number |
| [E0507](#e0507) | recursion limit reached |
| [E0508](#e0508) | end of input |
| [E0509](#e0509) | float out of range for int |

## Lexical and syntax errors (E01xx)

Reported while reading the source, before the program is checked.

### E0101

**Unexpected character**

The lexer found a character that is not part of Garud. Outside string literals only ASCII letters, digits, `_`, whitespace and the operators and delimiters from the language reference are allowed.

```garud
keep x = 5 @ 3      // error: `@` is not an operator
```

Remove the character, or put it inside a string literal: "a@b".

### E0102

**Unterminated string literal**

A string literal was opened with `"` but never closed on the same line. String literals cannot span several lines; use `\n` for a line break.

```garud
write("hello)    // error

write("hello")   // ok
```

### E0103

**Unknown escape sequence**

A backslash in a string literal was followed by a character that is not a valid escape. The valid escapes are `\n`, `\t`, `\r`, `\0`, `\\` and `\"`.

```garud
write("C:\temp\file")   // error: `\f` is not an escape

write("C:\\temp\\file")  // ok
```

### E0104

**Invalid number literal**

A number was directly followed by letters or an underscore.

```garud
keep x = 12abc      // error
```

Put an operator or a space between the number and what follows. Digits may be grouped with underscores *between* digits: `1_000_000`.

### E0105

**Number literal too large**

An integer literal does not fit into `int` (64-bit signed), or a float literal is too large to represent.

```garud
keep big = 9223372036854775808   // error: one more than the maximum
```

The largest `int` is 9223372036854775807. The smallest one cannot be written as a literal; write `-9223372036854775807 - 1`.

### E0106

**Unterminated block comment**

A `/*` comment was never closed with `*/`. Block comments do not nest.

```garud
/* this comment never ends
task main() { }
```

Close the comment: `/* ... */`.

### E0111

**Unexpected token**

The parser expected one kind of token but found another.

```garud
task main( { }        // error: expected `)`
```

Check for a missing or extra bracket, comma, colon or keyword near the location marked in the error.

### E0112

**Statements on one line need a separator**

Each statement goes on its own line. A newline (or the end of the block) ends a statement, so `;` is optional, but two statements on one line must be separated with `;`. Blocks (`when`, `during`, `repeat`, `each`, tasks) do not need one after their closing brace.

```garud
keep x = 1 keep y = 2      // error: two statements on one line

keep x = 1; keep y = 2     // ok
keep x = 1                 // ok: one statement per line
```

### E0113

**Unclosed block**

A `{` was opened but the file ended before the matching `}`.

```garud
task main() {
    write("hi")
```

Add the missing `}`. The error points at the brace that was left open.

### E0114

**Statement outside a function**

Only `task` and `shape` declarations are allowed at the top level of a file. Statements (including `keep`, `var` and calls) must be inside a function body.

```garud
write("hi")      // error

task main() {
    write("hi")  // ok
}
```

### E0115

**Nested declaration**

Functions and structs can only be declared at the top level, not inside another function or block. Move the declaration out of the block.

### E0116

**Chained comparison**

Comparison operators do not chain. `a < b < c` is rejected instead of silently meaning `(a < b) < c`.

```garud
when 1 < x < 10 { }          // error

when 1 < x and x < 10 { }     // ok
```

### E0117

**Invalid assignment target**

The left side of `=` (or `+=`, `-=`, ...) must be a variable, an array item such as `a[i]`, or a struct field such as `p.x`.

```garud
f(x) = 3          // error
a + b = 3         // error
```

### E0118

**Expression statement has no effect**

Only function calls can be used as a statement on their own. Other expressions compute a value that would be discarded.

```garud
x + 1             // error: has no effect
x == 1            // error: did you mean `x = 1`?
```

Store the value with `keep`, assign it, or remove the statement.

### E0119

**Call of a non-function**

Only a function name can be followed by `(...)`.

```garud
keep f = 3
f(1)              // error: `f` is a variable, and there are no function values

(a + b)(1)        // error
```

### E0120

**Nesting too deep**

Expressions or blocks are nested more than 200 levels deep. Split the code into smaller functions or simplify the expression.

## Names and declarations (E02xx)

Reported by the checker when names, types or declarations are wrong.

### E0201

**Unknown variable**

A name was used that is not declared in the current function. Variables are only visible after their `keep` or `var`, inside the block where they were declared, and functions cannot see variables of other functions.

```garud
task main() {
    write(total)    // error: `total` is not declared
}
```

Declare it first (`keep total = 0`) or fix the spelling.

### E0202

**Unknown function**

A function was called that does not exist. Check the spelling, and note that built-in functions are: show, write, size, append, take, read, root, magnitude.

```garud
prnitln("hi")         // error: did you mean `write`?
```

### E0203

**Unknown type**

A type name was used that is neither built in (`int`, `float`, `bool`, `string`) nor declared with `shape`.

```garud
keep p: Point = Point { x: 1, y: 2 }   // error if `shape Point` is missing
```

### E0204

**Duplicate definition**

Two functions, or two structs, have the same name. Names of functions and structs must be unique in a program, and a function cannot share a name with a struct.

### E0205

**Variable declared twice**

Garud does not allow shadowing: a name that is already declared in the function (including parameters and loop variables) cannot be declared again.

```garud
keep x = 1
keep x = 2         // error
```

Pick a new name, or declare the first one with `var` and assign to it:

```garud
var x = 1
x = 2
```

### E0206

**Duplicate field or parameter**

A shape declares two fields with the same name, or a function declares two parameters with the same name.

### E0207

**Reserved name**

The name is already taken by something built in: a type (`int`, `float`, `bool`, `string`) or a built-in function (show, write, size, append, take, read, root, magnitude). Choose another name.

### E0208

**Problem with `main`**

Every program starts at `task main()`. It must exist, take no parameters and return nothing.

```garud
task main() {
    write("hello")
}
```

### E0209

**Unknown field**

A struct has no field with this name.

```garud
shape Point { x: int, y: int }
keep p = Point { x: 1, y: 2 }
write(p.z)      // error: `Point` has no field `z`
```

### E0210

**Recursive struct**

A struct contains itself, directly or through other structs, so it would need infinite memory.

```garud
shape Node { next: Node }       // error
```

Use an array to break the cycle:

```garud
shape Node { children: [Node] }
```

## Types (E03xx)

Reported by the checker. Garud never converts types implicitly.

### E0301

**Mismatched types**

A value has a different type than the place it is used in expects. Garud never converts types implicitly.

```garud
keep x: int = "five"        // error: expected `int`, found `string`
keep y: float = 1           // error: expected `float`, found `int`
```

Convert explicitly with `as`:  `keep y: float = 1 as float`

### E0302

**Operator cannot be applied**

An operator was used with operand types it does not support. Arithmetic needs two operands of the same numeric type; `+` also joins two strings; `and`, `or` and `not` need `bool`; `%` needs `int`.

```garud
keep a = 1 + 2.0            // error: `int` + `float`
keep b = "n = " + 5         // error: `string` + `int`

keep a = 1 as float + 2.0   // ok
keep b = "n = " + 5 as string
```

### E0303

**Wrong number of arguments**

A function was called with more or fewer arguments than it declares.

```garud
task add(a: int, b: int) gives int { yield a + b; }
add(1)                     // error: takes 2 arguments
```

### E0304

**Invalid conversion**

The `as` operator supports: int -> float, float -> int, bool -> int, int/float/bool -> string, and string -> int/float.

```garud
keep b = 1 as bool          // error: compare instead: `1 != 0`
keep n = 3 as int           // error: the value already has that type
```

### E0305

**Type annotations needed**

The type of a variable cannot be worked out from its value. This happens with the empty array `[]`, which could hold anything.

```garud
keep xs = []                // error

keep xs: [int] = []         // ok
```

### E0306

**Value of a call that returns nothing**

A function without a return type returns nothing, so its result cannot be stored, printed, compared or passed on.

```garud
task greet() { write("hi"); }
keep x = greet()            // error
```

### E0307

**Cannot index or access a field**

Only arrays and strings can be indexed with `[...]`, and only structs have fields that can be read with `.name`.

```garud
keep n = 5
write(n[0])              // error
write(n.value)           // error
```

### E0308

**Condition is not a bool**

`when` and `during` conditions must have type `bool`. Garud has no "truthy" values.

```garud
when count { }                // error: `int` is not `bool`

when count != 0 { }           // ok
```

### E0309

**Problem in a struct initializer**

A struct literal must give every field exactly once.

```garud
shape Point { x: int, y: int }
keep a = Point { x: 1 }               // error: missing `y`
keep b = Point { x: 1, x: 2, y: 3 }   // error: `x` given twice
```

### E0310

**Bad yield**

A `yield` does not match the function's declared return type.

```garud
task f() gives int { yield "a" }    // error: expected `int`
task g() { yield 1 }             // error: `g` returns nothing
task h() gives int { yield }        // error: a value is required
```

## Mutability and control flow (E04xx)

Reported by the checker before the program runs.

### E0401

**Assignment to an immutable variable**

Variables are immutable unless declared with `var`. Function parameters and `each` loop variables are immutable too (parameters can be declared `var`). `append` and `take` change their array, so they need a mutable one as well.

```garud
keep x = 1
x = 2                      // error

var x = 1
x = 2                      // ok
```

### E0402

**`stop` or `skip` outside a loop**

`stop` and `skip` only make sense inside `during`, `repeat` or `each`.

### E0403

**Function may not return**

A function with a return type must return a value on every path.

```garud
task sign(n: int) gives int {
    when n > 0 { yield 1 }
    when n < 0 { yield -1 }
}                           // error: what if n == 0?
```

Add a final `yield`, or an `otherwise` branch that yields.

### E0404

**Cannot modify this value**

The thing being changed is not a variable that can be modified: a temporary value (such as the result of a call), or a character of a string. Strings are immutable; build a new string instead.

```garud
make().x = 1               // error
s[0] = "a"                 // error
```

## Runtime errors (E05xx)

Reported while the program runs. These exit with status 2.

### E0501

**Division by zero**

The right side of `/` or `%` was zero when the program ran.

```garud
keep d = 0
write(10 / d)            // runtime error
```

Check the divisor first: `when d != 0 { ... }`.

### E0502

**Integer overflow**

An `int` operation produced a result outside the 64-bit range -9223372036854775808 through 9223372036854775807. Garud stops instead of silently wrapping around. Use `float` when you need bigger magnitudes.

### E0503

**Index out of bounds**

An array or string index was negative or not smaller than the length. Indices start at 0, so the last valid index is `size(x) - 1`.

```garud
keep xs = [1, 2, 3]
write(xs[3])             // runtime error: the length is 3
```

### E0504

**Take from an empty array**

`take` was called on an array with no items. Check `size(a) > 0` first.

### E0505

**Invalid text conversion**

`text as int` or `text as float` was applied to text that is not a valid number. Only an optional sign followed by digits (and for floats a decimal point or exponent) is accepted; spaces are not.

```garud
keep n = "12a" as int       // runtime error
```

### E0506

**Square root of a negative number**

`root` was given a negative number. Check the value first.

### E0507

**Recursion limit reached**

Functions called each other more than 1000 levels deep. This almost always means a recursive function is missing its base case.

```garud
task f(n: int) gives int { yield f(n + 1); }   // never stops
```

### E0508

**End of input**

`read()` was called but there was no more input to read from standard input. Provide input (or pipe a file) when running the program.

### E0509

**Float out of range for int**

A float that is NaN, infinite or too large was converted with `as int`.
