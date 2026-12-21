# Tile Layer Pro

Console graphics editor for Windows.

## Build

Use C++ Builder 3.

## Run

### Wine

```
wine tilepro.exe
```

## Portable tests

Run make test with Python 3 and a C++17 compiler. The suite checks the
C++Builder project and form bindings, then compiles the original tile
methods and bit-pattern initialization using small Windows type stand-ins.
It tests pixel order, all twelve formats, bitmap offsets, skipped tiles
and round trips with synthetic data. Run make sanitize to include
AddressSanitizer and UndefinedBehaviorSanitizer. The Windows UI still
requires C++Builder.
