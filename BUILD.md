# Build Instructions

## Quick Start

### On Linux:

```bash
# Create build directory
mkdir build
cd build

# Configure
cmake ..

# Build
make

# Or build with all cores
make -j$(nproc)
```

### On Windows (with Visual Studio):

```bash
# Create build directory
mkdir build
cd build

# Configure (generates Visual Studio solution)
cmake ..

# Build
cmake --build . --config Debug

# Or open in Visual Studio
start PrintCapture.sln
```

### On Windows (with MinGW):

```bash
mkdir build
cd build
cmake -G "MinGW Makefiles" ..
mingw32-make
```

---

## Build Targets

- **PrintCaptureCore** - Core library (platform-agnostic)
- **PrintCaptureWindows** - Windows platform library (Windows only)
- **PrintCaptureLinux** - Linux platform library (Linux only)

---

## CMake Options

```bash
# Release build (optimized)
cmake -DCMAKE_BUILD_TYPE=Release ..

# Disable apps (only build libraries)
cmake -DBUILD_APPS=OFF ..

# Specify compiler
cmake -DCMAKE_CXX_COMPILER=g++ ..
cmake -DCMAKE_CXX_COMPILER=clang++ ..
```

---

## Troubleshooting

### "CMake version too old"
Update CMake to at least 3.15:
```bash
# Ubuntu/Debian
sudo apt install cmake

# Or download from cmake.org
```

### "C++17 not supported"
Update your compiler:
```bash
# GCC 7+ or Clang 5+ required
gcc --version
clang --version
```

### On Windows, missing Visual Studio
Install Visual Studio 2017 or newer, or use MinGW.

---

## Clean Build

```bash
# Remove build directory
rm -rf build

# Start fresh
mkdir build && cd build
cmake ..
make
```
