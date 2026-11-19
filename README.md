# jmalloc

A user-space memory allocator for Linux that implements `malloc`, `free`, `calloc` and `realloc` using [sbrk](https://manned.org/brk.2). It can run real programs via `LD_PRELOAD`

## Setup

```bash
./scripts/setup-toolchain.sh
```

## Build

```bash
make build
```

## Run example

```bash
make run
```

## Test

```bash
make test
```

To run the tests with `UBSan`:

```bash
make UBSAN=1 test
```

## Run program with the allocator

```bash
make build
LD_PRELOAD=$PWD/build/debug/libjmalloc.so htop
```
