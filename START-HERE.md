# Start here: Task 4, Recipe Language Parser and Evaluator

This is all you need for your certificate. `README.md` describes the full version. It is optional, for those who want to do more.

## Steps

1. **Look at a recipe.** A rice mill writes rules for its sorting machine. Open starter/data/recipes/dhanvel_v2.trl and starter/data/grains/dhanvel.csv.
2. **Make a small language.** Your language has one rule on each line, for example: reject short when length < 4.5. Lines that start with # are comments. Write a file with four rules.
3. **Split into words.** Write a C++ function that splits a line into words and numbers. Test it with too many spaces.
4. **Read the rules.** Turn each line into a struct with name, column, sign (< or >) and number. A wrong line gives a clear message with its line number.
5. **Read the grains.** Load the grains file. Your rules may use the columns length, width, area, r, g, b and chalk.
6. **Sort the grains.** Go through the rules from top to bottom for each grain. The first rule that fits wins. If none fits, the grain is accepted. Print how many grains each rule rejects.
7. **Allow "and".** Let one rule have two conditions, for example: reject yellow when r > 200 and b < 150.
8. **Test and explain.** Write five tests, two of them with wrong rules. In the README, explain your language on half a page with an example.

## What you submit

- One public GitHub link with the code, your rules, the five tests and a README

Write this title at the top of your work: **Task 4: Recipe Language Parser and Evaluator**

Paste one link that opens without signing in into Task 4 on your Torodo dashboard. More links go into the note for your reviewer.

## What your reviewer looks for

- A new rule works without changing the C++ code.
- A wrong rule gives a message with the line number.
- Rules with "and" work.
- Five tests pass.
