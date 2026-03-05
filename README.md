# Physics-Simulation

A physics engine with 3D graphical rendering using the Vulkan API. The physics engine will simulate classical mechanics concepts while the 3D renderer will implement high fidelity visuals with a minimal UI.

## Building with Make

All final executables will be in the `bin/` directory

### Release Build

To build the release version, run:

```shell
make
```

### Debugging

To build the debug version, run:

```shell
make debug
```

**NOTE:** To build and execute the debug executable in one go, run

```shell
make run
```

### Run Tests

To run all tests, run:

```shell
make test
```

### clean

To clear all compiled binaries for all builds, run:

```shell
make clean
```
