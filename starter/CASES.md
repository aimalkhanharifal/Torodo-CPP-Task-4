# Golden diagnostics cases

Each `cNN_*.trl` file is a small recipe. The matching `.expected` file lists the diagnostics that
`lex` + `parse` + `check` must produce, one per line, sorted: `<line>:<col> <error|warning> <code>`.
An empty `.expected` file means the recipe must give no diagnostics at all.
Only positions, severities and codes are compared. The message text is yours to write.

| Case | What it shows | Codes |
| --- | --- | --- |
| `c01_minimal_ok` | The smallest correct recipe: no diagnostics. | none |
| `c02_no_otherwise` | No otherwise rule: W01 at 1:1. | W01 |
| `c03_missing_header` | No header: E08 at the first token. | E08 |
| `c04_wrong_version` | Version 3: E08 at the number. | E08 |
| `c05_version_with_unit` | Version must be a plain number. | E08 |
| `c06_header_syntax` | Name not in quotes: E03, no E08. | E03 |
| `c07_second_header` | A second header is not a statement. | E03 |
| `c08_empty_file` | Empty file: E08 and W01, both at 1:1. | E08, W01 |
| `c09_unknown_name` | Spelling mistake in a feature name. | E04 |
| `c10_use_before_let` | A let is known only after its own statement. | E04 |
| `c11_self_reference` | A let cannot use itself. | E04 |
| `c12_redefine` | Features, built-ins and earlier lets cannot be defined again. | E05 |
| `c13_compare_units` | Comparing a measurement with a plain number. | E06 |
| `c14_add_units` | Adding or subtracting different units; no cascade from a broken let. | E06 |
| `c15_multiply_divide` | Unit rules for * and /. | E06 |
| `c16_condition_not_true_false` | A rule needs a true/false condition: E07 at its first token. | E07 |
| `c17_logic_needs_true_false` | and, not and == with the wrong kinds of value. | E07 |
| `c18_between` | between takes its own 'and'; same unit on all three values. | E06, E07 |
| `c19_in_sets` | Unknown hint values are always reported. | E04, E07 |
| `c20_functions` | Argument counts, kinds and units for abs, min and max. | E04, E06, E07 |
| `c21_round_digits` | round's second argument must be written as 0, 1, 2 or 3. | E07 |
| `c22_unknown_functions` | An unknown function is reported even when an argument is also wrong. | E04 |
| `c23_hint_values` | A let can hold hint; hint is not a number. | E07 |
| `c24_unary_minus` | Unary minus keeps the unit. | E06 |
| `c25_missing_semicolon` | A missing ';' loses the whole statement. | E03 |
| `c26_skip_to_semicolon` | Recovery skips to just after the next ';'. | E03, E04 |
| `c27_bad_statement_start` | A statement must start with let, reject or accept. | E03 |
| `c28_chained_comparison` | Comparisons do not chain. | E03 |
| `c29_empty_set` | A set needs at least one value. | E03 |
| `c30_unit_with_space` | Units are written straight after the number. | E03 |
| `c31_lexer_problems` | Unexpected characters and unknown units, with what follows from them. | E01, E03, E09 |
| `c32_unclosed_string` | An unclosed string drops the rest of its line. | E02, E03 |
| `c33_reason_text` | Reasons: 1 to 30 lower-case letters, digits, spaces or hyphens. | E11 |
| `c34_unreachable` | Everything after the first otherwise rule gets W02. | W02 |
| `c35_unreachable_still_checked` | Statements after otherwise are still checked. | E04, W02 |
| `c36_long_statement` | The 129th token of a statement gets E10. | E10 |
| `c37_deep_brackets` | Deep brackets hit the same limit (and must not crash). | E10 |
| `c38_exactly_128_tokens` | A statement of exactly 128 tokens is fine. | none |
| `c39_precedence_ok` | A tricky but correct recipe: no diagnostics. | none |
| `c40_no_cascade_from_lets` | A let with an error is still defined; its uses stay quiet. | E05, E06 |
