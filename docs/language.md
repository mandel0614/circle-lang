# The Circle model language

One `.ce` file describes one virtual-cell model. Inputs come from the environment. State variables carry values between ticks. Outputs expose the response to the caller.

## Declarations

Write one declaration per line, with all inputs first, then any states, then one or more outputs. Blank lines and text from `#` to the end of a line are ignored.

```ebnf
program     = { input_decl }, { state_decl }, output_decl, { output_decl } ;
input_decl  = "input", name ;
state_decl  = "state", name, "tracks", name, "by", fraction ;
output_decl = "output", name, "=", name, [ "-", name ] ;
```

Names are case-sensitive. They begin with an ASCII letter or underscore and may also contain digits after the first character. Input, state and output names share a namespace. Declare each name once. The names `input` and `output` are reserved. The words `state`, `tracks` and `by` have special meaning in a state declaration and can also be used as names.

A state tracks a declared input. Its fraction is a finite decimal literal from zero through one, inclusive. An output reads a declared input or state and can optionally subtract another input or state. For example, `output gap = light - level` reports how far the updated reporter level is from the current input.

## One simulation tick

1. Supply one finite number for every input and the previous value of every state. All states start at zero on the first tick.
2. For each state, compute `next = (1 - fraction) * previous + fraction * input`. Fraction zero retains the previous value and fraction one copies the input. The states update together.
3. Evaluate the outputs using the current inputs and the newly computed states. Return the outputs and next state together.

The model uses double-precision floating-point numbers. A tick is one sampling interval, and its physical duration is left to the caller. The fraction specifies the portion of the gap covered in one tick. Changing the sampling interval changes the physical interpretation of that fraction.

## Command line

| Command | Result |
| --- | --- |
| `circle check FILE` | Checks the whole program. Success produces no output. Source diagnostics include the file and line. |
| `circle run FILE NAME=VALUE ...` | Executes one tick from zero state and prints one `name=value` line per output in declaration order. Bind each input exactly once, in any order. |
| `circle compile FILE` | Writes an importable Python 3 module to standard output. Redirect it to a `.py` file to use it. |

The CLI accepts signed decimal inputs and scientific notation. Invalid source, invalid bindings and non-finite arithmetic cause a nonzero exit and a diagnostic on standard error.

## Compiled Python interface

| Symbol | Meaning |
| --- | --- |
| `INPUTS`, `STATES`, `OUTPUTS` | Signal names in declaration order. |
| `initial_state()` | A new dictionary mapping each state name to zero. |
| `step(inputs, state)` | Takes dictionaries keyed by the declared names and returns `(outputs, next_state)`. Both results are new dictionaries. |

Each call advances one tick. Pass the returned state to the next call to continue a run, or call `initial_state()` to start a separate simulation. Inputs and state must supply exactly their declared keys and finite numeric values. A failed step leaves the caller's dictionaries available for inspection or retry.
