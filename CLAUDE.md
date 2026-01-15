# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Analysis Situs is an open-source C++17 CAD geometric algorithm development platform built on OpenCascade (OCCT). It provides tools for B-Rep (Boundary Representation) data structure analysis, feature recognition, and shape interrogation.

## Build Commands

### CMake Configuration

```bash
# Configure with required 3rd-party directory
cmake -B build -S . -D3RDPARTY_DIR=<path-to-3rdparties> -DINSTALL_DIR=<install-path>

# Build configurations: Release, Debug, RelWithDebInfo
cmake --build build --config Release
```

### Key CMake Options

- `3RDPARTY_DIR` (required): Root directory containing all third-party dependencies
- `DISTRIBUTION_TYPE`: "Complete" (full UI) or "Algo" (algorithms only, no UI)
- `USE_MOBIUS`: Enable Möbius CAGD library integration
- `USE_THREADING`: Enable TBB multi-threading
- `USE_RAPIDJSON`: Enable glTF export
- `USE_FBX_SDK`: Enable FBX assembly export

### Required Dependencies

- OCCT (OpenCascade)
- Eigen

### Dependencies for Complete Distribution

- Qt 5
- VTK 8.2
- TCL 8.6

## Running Tests

### C++ Unit Tests

Run the `asiTest` executable after building:
```bash
./build/<platform>/<compiler>/bin/asiTest    # Release
./build/<platform>/<compiler>/bind/asiTest   # Debug
```

### TCL Script Tests

Tests are located in `tests/` and run via the TCL interpreter within the application:
```tcl
# Run a single test case
test feature-recognition inspection A01

# Run a test grid
testgrid feature-recognition inspection

# Run all tests and get a summary
testsummarize <results-dir>
```

Environment variable `ASI_TEST_DATA` must point to the `data/` directory.

## Architecture

### Module Structure

The codebase follows a layered architecture with clear separation of concerns:

**Core Algorithm Libraries (asi* prefix):**
- `asiAlgo` - All geometric algorithms: surface approximation, blend recognition, collision detection, spatial structures (BVH, octree), canonical geometry recognition
- `asiData` - Data node types extending Active Data framework for parts, meshes, features, re-topology
- `asiActiveData` - Parametric data framework (nodes, parameters, transactions, persistence)
- `asiEngine` - Orchestration layer: data model management, function drivers, file I/O
- `asiAsm` - Assembly handling via OCCT's XDE, data exchange (glTF, FBX)
- `asiSmm` - Sheet metal operations

**UI/Visualization (Complete distribution only):**
- `asiVisu` - VTK visualization pipelines and filters
- `asiUI` - Qt-based GUI components, dialogs, editors
- `asiTcl` - TCL interpreter integration and plugin system

**Command Plugins (cmd* prefix):**
- `cmdEngine` - Core B-Rep operations, import/export, viewer control
- `cmdAsm` - Assembly operations
- `cmdTest` - Testing utilities
- `cmdMisc` - Miscellaneous operations
- `cmdRE` - Re-topology commands
- `cmdDDF` - Data distribution framework
- `cmdSmm` - Sheet metal commands
- `cmdMobius` - Möbius integration (optional)

### Key Patterns

**Active Data Framework**: Nodes contain typed Parameters organized into Partitions within a Model. Supports transactions for undo/redo.

```cpp
// Accessing part geometry
Handle(asiData_PartNode) partNode = model->GetPartNode();
TopoDS_Shape shape = partNode->GetShape();
```

**Handle-based Memory Management**: Use OCCT's Handle<> smart pointers throughout.

**TCL Command Registration**: Commands are registered as plugins using macros:
```cpp
// In cmd* modules
asiTcl_PluginMacro(command_name, "synopsis", "arguments")
{
    // Implementation
    return TCL_OK;
}
```

**VTK Pipeline Pattern**: Visualization uses filters that transform data, composed into pipelines.

### Data Flow

1. Import geometry via `cmdEngine` (STEP, BREP, IGES)
2. Store in `asiData_PartNode` within `asiEngine_Model`
3. Run algorithms from `asiAlgo` (feature recognition, analysis)
4. Results stored in data nodes (AAG, features, meshes)
5. Visualize via `asiVisu` pipelines

### Adding New Functionality

1. Implement algorithm in `asiAlgo`
2. Create data structures in `asiData` if needed
3. Add command wrapper in appropriate `cmd*` module
4. Create test cases in `asiTest` or `tests/` TCL scripts
5. Add visualization pipeline in `asiVisu` if needed

## Output Directories

Build outputs are placed in: `build/<platform><bitness>/<compiler>/`
- `bin/` - Release executables and DLLs
- `bind/` - Debug executables and DLLs
- `lib/` - Release libraries
- `libd/` - Debug libraries

## Main Executables

- `asiExe` - Main GUI application
- `asiExeCli` - Command-line interface
- `asiExeServer` - Server mode
- `asiTest` - Unit test runner
