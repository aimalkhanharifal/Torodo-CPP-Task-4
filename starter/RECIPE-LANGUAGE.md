# TRL v2: the TS-64 recipe language

Tandula Machine Works (fictional) · Controls team, Raipur · version 2.0, approved 2 December 2026

> Data notice: all data is synthetic and created for Torodo. Tandula Machine Works, the TS-64 sorter and every mill named in this kit are made up.

Firmware 3 of the TS-64 rice sorter decides which grains to blow out of the stream by running a **recipe**: a short text file that a mill's QC desk writes. The sorter's service PC has a tool, `trl`, that checks a recipe and tries it on grains recorded on the sorter, before anyone loads it on a machine.

Two copies of `trl` must always agree. So this document is exact about **which** problems are reported, **where** (line and column), and **what** a recipe decides for each grain. The wording of messages is free: write messages that help a mill operator.

When the code and this document disagree, this document wins.

---

## 1. A first look

```
# Lines starting with # are comments.
recipe "Demo mill v2" version 2;

accept when lane == 0;                      # no valve fitted on lane 0
reject "foreign" when hint in {stone, paddy, husk};

let yellowness = r - b;
reject "discoloured" when yellowness > 40;

reject "broken" when length < 4.6mm;
reject "chalky" when chalk >= 15%;
accept otherwise;
```

For each grain, the sorter goes down the rules in order. The first rule that fires decides: reject (with its reason) or accept.

---

## 2. Characters and tokens (rules L1 to L8)

`src/lexer.cpp` already does all of this. It is described here so you know what the tokens look like.

- **L1 Positions.** A recipe is a sequence of bytes. Lines and columns start at 1. Every byte is one column, a tab too. A line feed (byte 10) starts a new line. A carriage return (byte 13) is just whitespace.
- **L2 Whitespace and comments.** Spaces, tabs, carriage returns and line feeds separate tokens. `#` starts a comment that runs to the end of the line.
- **L3 Names.** A letter or `_`, then letters, digits or `_`. These 14 names are **keywords** (case matters, so `Let` is an ordinary name): `recipe version let reject accept when otherwise and or not between in true false`.
- **L4 Numbers and units.** Digits, optionally followed by `.` and more digits (`4`, `4.5`, `0.75`). A unit may follow **straight after the number, with no space**: `mm`, `mm2` or `%`. Any other letters, digits or `_` straight after a number are an unknown unit: **E09** at the number; the token is kept with an unknown unit. `4.` is the number 4 followed by a stray `.`. A very long number simply becomes a very big value.
- **L5 Strings.** `"` to the next `"` on the same line. There are no escapes. A string that is not closed on its line is **E02** at its opening `"`; the rest of that line is dropped.
- **L6 Symbols.** `( ) { } , ; = + - * / < > <= >= == !=`
- **L7 Anything else** (for example `&`, `!` on its own, `.`, or any byte above 127) is **E01** at that byte. The lexer drops the byte and carries on.
- **L8 End.** The token list always ends with one end-of-file token, placed just after the last byte.

---

## 3. Grammar (rules P1 to P6)

```
recipe     = header { statement } ;
header     = "recipe" STRING "version" NUMBER ";" ;
statement  = "let" NAME "=" expr ";"
           | "reject" STRING ( "when" expr | "otherwise" ) ";"
           | "accept" ( "when" expr | "otherwise" ) ";" ;
expr       = and_expr { "or" and_expr } ;
and_expr   = not_expr { "and" not_expr } ;
not_expr   = "not" not_expr | compare ;
compare    = sum [ cmp_op sum
                 | "between" sum "and" sum
                 | "in" "{" NAME { "," NAME } "}" ] ;
cmp_op     = "<" | "<=" | ">" | ">=" | "==" | "!=" ;
sum        = product { ( "+" | "-" ) product } ;
product    = unary { ( "*" | "/" ) unary } ;
unary      = "-" unary | primary ;
primary    = NUMBER | "true" | "false"
           | NAME [ "(" [ expr { "," expr } ] ")" ]
           | "(" expr ")" ;
```

`{ x }` means "x, zero or more times" and `[ x ]` means "x, or nothing". Every rule needs to look at only the next token to decide what to do.

**P1 The header.** A recipe starts with `recipe "<name>" version 2;`.
- If the first token is not the keyword `recipe`: **E08** at the first token (for an empty file, that is the end-of-file token at 1:1). There is no header; parse statements from that token on.
- If the header has a syntax error: E03 as in P4, and skip as in P4. The recipe has no name.
- If the version is not the plain number 2 (`3`, `2mm`): **E08** at the version number. The recipe has no name. Parsing goes on.
- The recipe's name is the string, only when the header is complete and correct.

**P2 Levels.** From loosest to tightest: `or`, then `and`, then `not`, then one comparison (`<` ... `!=`, `between ... and ...`, `in {...}`), then `+ -`, then `* /`, then unary `-`. Within one level, `+ - * / and or` group from the left: `a - b - c` is `(a - b) - c`. Comparisons do not chain: in `1 < 2 < 3` the second `<` is a syntax error. Inside `between`, the first `and` after the low value belongs to `between`.

**P3 Calls and sets.** `name(...)` with zero or more arguments is a call. Whether the function exists is the checker's job (C3), not the parser's. `in` needs at least one name inside `{ }`.

**P4 Syntax errors and recovery.**
- A syntax error is **E03**, reported at the **first token that cannot continue the grammar**. Example: in `reject "a" when length < ;` that is the `;`. If a statement misses its final `;`, the error is at the token that follows (often the first token of the next line).
- After E03 the parser **leaves the whole statement out** and skips tokens until it has passed the next `;`, or until the next token is the keyword `let`, `reject` or `accept` (which is not skipped), or the end of file. Then it carries on with the next statement.
- A statement that does not start with `let`, `reject` or `accept` is E03 at its first token (so a second `recipe ...;` line is E03).
- One E03 per statement at most.

**P5 Statement length limit.** A statement may use at most **128 tokens**, counting from its first token and including its final `;`. The header counts as a statement too. When the parser needs to look at the **129th token** of a statement, it reports **E10** at that token instead, leaves the statement out, and skips as in P4 (starting from that token). E10 wins over E03 at the same token. This limit keeps the parser, the checker and the evaluator shallow, so no recipe, however damaged, can exhaust the stack.

**P6 Positions in the tree.** `include/trl/ast.hpp` holds two positions in every expression node:

| Node | `line`/`col` (its own token) |
| --- | --- |
| number, `true`/`false`, name | that token |
| call | the function name |
| `not`, unary `-` | the operator |
| `+ - * / < <= > >= == != and or` | the operator |
| `between`, `in` | the keyword |

`start_line`/`start_col` is the **first token of the whole expression**. For an expression in brackets, it is the outermost `(`. For `a + b` it is the start of `a`. A statement keeps the position of its first token (`let`, `reject` or `accept`). A `let` also keeps the position of its name, and a `reject` the position of its reason string.

---

## 4. Names, types and units (rules C1 to C8)

The checker walks the statements in order and gives every expression a **type**: true/false, number (with a unit), or hint. It fills in `Expr::vt`.

**C1 What a recipe can use.**

| Name | Type | Meaning |
| --- | --- | --- |
| `length` | number, mm | longest size of the grain |
| `width` | number, mm | size across; `0` if the camera could not measure it |
| `area` | number, mm2 | area seen from above |
| `chalk` | number, % | share of the grain that looks chalky, 0 to 100 |
| `r`, `g`, `b` | plain number | mean red, green, blue, 0 to 255 |
| `lane` | plain number | the valve lane, 0 to 63 |
| `hint` | hint | what the vision board thinks it is: `kernel`, `paddy`, `stone` or `husk` |

Units are `mm`, `mm2`, `%` and plain (no unit). The four hint values are known only inside `{ }` after `in`.

Built-in functions: `abs(x)`, `min(x, y)`, `max(x, y)`, `round(x, digits)`.

**C2 Where diagnostics go.** A problem with a node is reported at the node's own token (table in P6). There are two exceptions, both reported at the **start** of the expression: E07 for a rule condition that is not true/false (C4), and E07 for a bad second argument of `round` (C4).

**C3 Names.**
- A name in an expression must be a feature (C1) or a `let` defined in an **earlier** statement. Otherwise **E04** at the name. (So a let cannot use itself, or a let further down.)
- A call must name a built-in function. Otherwise **E04** at the function name. This is reported even when an argument has an error too.
- Each value inside `{ }` must be a hint value. Otherwise **E04** at that value. This is always reported.
- `let NAME = ...;` cannot reuse the name of a feature, a built-in function, or an earlier let (even a let whose expression had an error): **E05** at the name. The earlier meaning stays. The expression of the let is still checked.
- A let takes the type of its expression. If the expression had an error, the let still exists; using it is not reported again (C6).

**C4 Types (E07).**

| Construct | Needs | Gives | Otherwise |
| --- | --- | --- | --- |
| `not x` | x true/false | true/false | E07 at `not` |
| `a and b`, `a or b` | both true/false | true/false | E07 at the operator |
| `- x` | x a number | number, same unit | E07 at `-` |
| `+ - * /` | both numbers | number (unit: C5) | E07 at the operator |
| `< <= > >= == !=` | both numbers | true/false | E07 at the operator |
| `x between lo and hi` | three numbers | true/false | E07 at `between` |
| `x in {...}` | x of type hint | true/false | E07 at `in` (only when x itself has no error) |
| `abs(x)` | exactly 1 argument, a number | same type as x | E07 at `abs` |
| `min(x, y)`, `max(x, y)` | exactly 2 arguments, both numbers | same type as x | E07 at the name |
| `round(x, d)` | exactly 2 arguments, x a number | same type as x | E07 at `round` |
| `round(x, d)`, the `d` | written as a plain number literal whose value is 0, 1, 2 or 3 | | E07 at the start of `d` |
| a rule's `when` condition | true/false | | E07 at the start of the condition |
| a let | anything | the type of the expression | |

For calls, check in this order: unknown function (E04); then, if any argument has an error, nothing more; then the number of arguments; then the types; then units (C5). `round(length, 1.0)` is fine; `round(length, 1mm)`, `round(length, -1)`, `round(length, 0 + 1)` and `round(length, 4)` are E07.

**C5 Units (E06).**

| Operation | Rule | Otherwise |
| --- | --- | --- |
| `a + b`, `a - b` | same unit; gives that unit | E06 at the operator |
| `a * b` | plain × U = U; U × plain = U; mm × mm = mm2 | E06 at `*` |
| `a / b` | U / plain = U; U / U = plain; mm2 / mm = mm | E06 at `/` |
| comparisons | same unit on both sides | E06 at the operator |
| `between` | the same unit on all three values | E06 at `between` |
| `min`, `max` | the same unit on both arguments | E06 at the name |
| `abs`, `round`, unary `-` | keep the unit | |

So `chalk >= 15%` is fine, but `chalk >= 15` is E06: a plain number is not a percentage. `r - b > 40` is fine because r and b are plain numbers.

**C6 No cascades.** Check the children of a node first. If any child has an error type, the node reports **nothing more** and its own type is an error. The only things reported regardless of their children are the E04s in C3 (unknown function, unknown hint value). A number with an unknown unit (E09) has an error type.

**C7 Reasons.** A reject reason must be 1 to 30 characters, each a lower-case letter `a`–`z`, a digit, a space or a hyphen. Otherwise **E11** at the reason string. (The sorter's screen and its reports cannot show anything else.)

**C8 Warnings.**
- **W01** at 1:1 if the recipe has no `otherwise` rule at all (grains that match no rule are then accepted, which is easy to forget).
- **W02** at the first token of every statement (let or rule) that comes **after the first** `otherwise` rule. Such statements never run. They are still checked normally.

**Diagnostics summary.**

| Code | Kind | Meaning | Rule |
| --- | --- | --- | --- |
| E01 | error | unexpected character | L7 |
| E02 | error | string not closed on its line | L5 |
| E03 | error | syntax error | P4 |
| E04 | error | unknown name, function or hint value | C3 |
| E05 | error | name already defined | C3 |
| E06 | error | units do not fit | C5 |
| E07 | error | wrong kind of value | C4 |
| E08 | error | missing or wrong header | P1 |
| E09 | error | unknown unit | L4 |
| E10 | error | statement longer than 128 tokens | P5 |
| E11 | error | reason not allowed | C7 |
| W01 | warning | no otherwise rule | C8 |
| W02 | warning | statement can never run | C8 |

`trl check` prints them sorted by line, then column, then code, in this form (the message is yours):

```
data/recipes/demo.trl:7:27: error E06: cannot compare % with a plain number
```

The checker runs even when the parser found syntax errors; it checks the statements that were kept.

---

## 5. Running a recipe (rules R1 to R6)

`trl run` only runs a recipe that has no errors (warnings are fine).

**R1 Order.** For each grain, go through the statements from top to bottom. A `let` works out its value (R2). A rule **fires** if it is an `otherwise` rule or its condition is true. The first rule that fires decides: `reject "reason"` rejects the grain with that reason; `accept` accepts it. If no rule fires, the grain is accepted.

**R2 Lets.** A let is worked out **when the run reaches it**, for every grain, even if nothing uses it. Lets after the deciding rule are not worked out. Every grain starts with no lets.

**R3 Numbers.** All arithmetic is in `double`. Units do not change values: `4.5mm` is 4.5, `12%` is 12, and `chalk` is 0 to 100. Comparisons compare the two `double` values exactly. `x between lo and hi` is `lo <= x and x <= hi`. `hint in {...}` is true if the grain's hint is one of the values.

**R4 and / or.** `a and b` does not work out `b` when `a` is false. `a or b` does not work out `b` when `a` is true. (So `width > 0mm and length / width > 3` is safe.)

**R5 Built-ins and errors.**
- `abs`, `min`, `max` as usual.
- `round(x, d)` rounds to `d` decimals, halves away from zero: `std::round(x * 10^d) / 10^d`. So `round(2.25, 1)` is 2.3 and `round(-2.25, 1)` is -2.3.
- **Division by zero** is a runtime error: the run stops (throw `trl::RuntimeError`). The message must name the line and column of the `/` and the grain's id. `trl run` then prints it and exits with code 3, and writes no output files.

**R6 Output** (already written in `src/report.cpp` and `src/cli.cpp`). `trl run <recipe> <grains> <folder>` writes `<folder>/<recipe stem>_decisions.csv`:

```
id,decision,reason
210001,accept,-
210002,reject,broken
```

and `<folder>/<recipe stem>_summary.txt`, one line, reasons sorted by their bytes:

```
recipe="Demo mill v2" grains=3200 accepted=2348 rejected=852 reasons=broken:512,chalky:340
```

---

## 6. The `trl` tool

| Command | What it does | Exit code |
| --- | --- | --- |
| `trl check <recipe.trl>` | prints every diagnostic, then `<file>: ok` if there are no errors | 0 ok, 1 errors |
| `trl run <recipe.trl> <grains.csv> <folder>` | checks, then runs (R6) and prints the summary line | 0 ok, 1 errors, 3 runtime error |
| `trl convert <legacy.ini> [<out.trl>]` | turns an old settings file into a recipe (`docs/LEGACY-V1.md`) | 0 ok, 1 refused |

The grain table is CSV with the header `id,lane,hint,length,width,area,r,g,b,chalk` (read by `src/grains.cpp`, complete).
