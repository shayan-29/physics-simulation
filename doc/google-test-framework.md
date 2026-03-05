# Google Test Framework

[googletest](https://github.com/google/googletest) is a testing framework for C++ projects.

## Build and Installation

1. Clone the repository:

   ```cmd
   git clone https://github.com/google/googletest.git -b v1.15.2
   ```

- NOTE: Make sure the version you're cloning is correct

2. Create build:

   ```cmd
   cd googletest                   # Main directory of the cloned repository.
   mkdir build                     # Create a directory to hold the build output.
   cd build
   cmake -DBUILD_SHARED_LIBS=ON .. # Generate native build scripts for GoogleTest.
   ```

3. Install using make:

   ```cmd
   make
   ```

   - All the necessary dynamic libraries should now be installed inside of the `lib/` subdirectory

4. (Optional) If you want to automatically install googletest for your whole system, run:

   ```cmd
   sudo make install    # Install in /usr/local/ by default
   ```

   - To confirm that your compiler can recognize the libraries, run:

     ```cmd
     sudo ldconfig -v | grep -E 'gmock|gtest'
     ```

     The output should be something like this:

     ```cmd
     libgtest_main.so.1.15.2 -> libgtest_main.so.1.15.2
     libgmock.so.1.15.2 -> libgmock.so.1.15.2
     libgmock_main.so.1.15.2 -> libgmock_main.so.1.15.2
     libgtest.so.1.15.2 -> libgtest.so.1.15.2
     ```

## Exporting Dynamic Library to Projects

If you want to explicitly export and package the dynamic libraries with your project then you simply have to copy the files over. Start by creating a `lib/` subdirectory inside your project and proceed with the following:

```cmd
# You should still be in the `googletest/build/` from before
cp -r lib/*.so* <your-proj-dir>/lib
```

- NOTE: For macOS: the generated files should have the `.dylib`, so be sure to replace `.so` with `.dylib`

- NOTE: Besure to replace '\<your-proj-dir\>' with the directory to your project

## Invoking the Library
