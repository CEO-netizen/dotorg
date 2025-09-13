# .ORG Programming Language

.ORG is a simple interpreted programming language designed for GUI applications and complex backend code, created in spite to Microsoft's .NET.

## Features

- Basic data types: numbers, strings, booleans
- Variables and expressions
- Control flow: if, while
- Print statements
- GUI elements: window, button, label (using GTK)
- Simple syntax
- Event-driven GUI with button click handlers calling functions

## Syntax

```
var x = 10
print x
if x > 5 {
    print "big"
}
while x > 0 {
    x = x - 1
}
window "My App"
button "Click" on_click myFunction
label "Hello"
fun myFunction() {
    print "Button clicked!"
}
```

## Building

```
make
```

## Running

```
./org examples/gui_example.org
```

## Examples

- `examples/gui_example.org`: Basic GUI with window, button, label
- `examples/backend_example.org`: Backend code with variables, loops
- `examples/complex_example.org`: Combination of GUI and backend with event-driven button

## Libraries

Currently, no external libraries are supported. All functionality is built-in.
