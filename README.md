# Circle

Circle is a declarative language for specifying how a cell should respond to a signal. The research goal is to translate a desired behavior into a biological implementation. The first executable target is a **virtual cell**. A C++17 compiler reads a `.ce` specification and emits a standalone Python model so you can inspect and test the behavior over time. A physical implementation and its experimental validation are future research.

## A light-responsive reporter

Suppose a reporter should brighten gradually when the light comes on and fade when it goes off. This program specifies that its level moves halfway toward the current light input on each tick. Both the input and the fluorescence output use arbitrary model units.

```text
input light
state level tracks light by 0.5
output fluorescence = level
```

Starting at zero, the light sequence `0, 8, 8, 0` produces fluorescence values of `0, 4, 6, 3`. Switching the light off after the third tick leaves a visible response on the fourth. [Example source](examples/light_reporter.ce)

## Build and run

Build the CLI with GNU Make and a C++17 toolchain. Running the compiled model and the test suite also requires Python 3 with its standard library.

```sh
make
./build/circle check examples/light_reporter.ce
./build/circle run examples/light_reporter.ce light=8
```

`check` exits quietly on success. `run` evaluates one tick from zero and prints `fluorescence=4`. To carry state between ticks, compile the same program and import the result.

```sh
./build/circle compile examples/light_reporter.ce > build/light_reporter.py
PYTHONPATH=build python3 - <<'PY'
import light_reporter as model

state = model.initial_state()
for light in (0, 8, 8, 0):
    outputs, state = model.step({"light": light}, state)
    print(outputs["fluorescence"])
PY
```

Run `make test` to exercise source validation, native evaluation and the generated Python module.

## Framework

| Component | Responsibility |
| --- | --- |
| [Language specification](docs/language.md) | Defines source syntax, numerical behavior and the interface of a compiled model. |
| [Front end](src/frontend.cpp) | Checks declarations and resolves signal names to slots in the [model representation](src/program.hpp). |
| [Reference runtime](src/runtime.cpp) | Evaluates a model tick and returns the outputs and next state. |
| [Python target](src/compiler.cpp) | Emits a model that can be imported into a simulation or used in an experiment notebook. |
| [Command line](src/main.cpp) | Exposes `check`, `run` and `compile`. |

The next modeling milestone is to give ticks a physical duration and signals explicit units, then compare a predicted reporter time course against independent measurements. The example above is a specification with a hand-checkable result. Its coefficient is chosen for illustration.
