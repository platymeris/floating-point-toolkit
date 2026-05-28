# Floating Point Toolkit

Command-line C tool for experimenting with compact floating-point representations.

The project works with:

- single precision (`float32`) values represented as raw hexadecimal bits;
- half precision (`float16`) values represented as raw hexadecimal bits;
- formatted hexadecimal output;
- arithmetic operations: addition, subtraction, multiplication and division;
- several rounding modes accepted by the command-line interface.

## Build

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Usage

Print a `float32` value:

```bash
./build/floating_point_toolkit f 0 0x3f800000
```

Print a `float16` value:

```bash
./build/floating_point_toolkit h 0 0x3c00
```

Run an operation:

```bash
./build/floating_point_toolkit h 0 0x4000 "*" 0x4000
```

Arguments:

```text
<format> <rounding> <number>
<format> <rounding> <number1> <operation> <number2>
```

Formats:

- `f` for float32;
- `h` for float16.

Rounding modes are encoded as integers `0..3`.

## Notes

This repository is a cleaned public version of an educational systems-programming assignment. It is useful as a compact example of bit-level numeric representation work in C.
