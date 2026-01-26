# Backward Compatibility

## Overview

Backward compatibility conversion enables opening older data files in newer application versions. The mechanism handles both framework evolution and application-specific data model changes.

## Dual Conversion Architecture

```
┌─────────────────────────────┐
│       COMPATIBILITY         │
│  ┌──────────┐  ┌──────────┐│
│  │Framework │  │Application││
│  │          │↔│           ││
│  └──────────┘  └──────────┘│
└─────────────────────────────┘
```

### Why Two Components?

1. **Framework Conversion** (Automatic)
   - Handles changes in AD data storage scheme
   - Executed by framework automatically
   - Examples: Internal organization changes, new system Parameters

2. **Application Conversion** (Developer-Implemented)
   - Handles domain-specific data model changes
   - Implemented by application developer
   - Examples: Add/remove Parameters, change Node structure

### Independence

- AD framework version can change without affecting application data structure
- Application data structure can change without framework update
- Both can evolve simultaneously

## Version Management

### Two Version Numbers

Every data file contains:

```
┌─────────────────────────┐
│  Data File              │
│  ┌───────────────────┐  │
│  │ Framework: 1.2.3  │  │
│  │ Application: 2.5.1│  │
│  └───────────────────┘  │
│  ... actual data ...    │
└─────────────────────────┘
```

### Conversion Triggers

| Actual Version | File Version | Action |
|----------------|--------------|--------|
| Higher | Lower | **Convert** (upgrade file) |
| Equal | Equal | **No conversion** |
| Lower | Higher | **Error** (cannot open newer in older) |

## The Problem: Parameter Reorganization

### Example Scenario

**Version 1 (v1):**
```cpp
enum ParamId {
  PID_X = 100,  // X coordinate
  PID_Y = 101,  // Y coordinate
  PID_Z = 102   // Z coordinate
};
```

**OCAF Structure v1:**
```
Node [Label 1]
  ├─ Sub-Label 1 (tag 100) → Param_X
  ├─ Sub-Label 2 (tag 101) → Param_Y
  └─ Sub-Label 3 (tag 102) → Param_Z
```

**Version 2 (v2):** Remove Y coordinate
```cpp
enum ParamId {
  PID_X = 100,  // X coordinate
  PID_Z = 101   // Z coordinate (shifted!)
};
```

**Problem:**
```
Loading v1 file in v2 cursor:

Node Cursor v2 expects:     OCAF v1 contains:
  Slot PID_X (100) → X         Label 100 → X ✓
  Slot PID_Z (101) → Z         Label 101 → Y ✗ WRONG!
                               Label 102 → Z (uncharged)
```

**Solution:** Conversion must:
1. Remove label 101 (Y)
2. Re-tag label 102 → 101 (Z moves)
3. Update all references to Z

## Conversion Toolkit

### CAF Converter

**Class**: `ActData_CAFConverter`
**Location**: `ActiveData` library, Tools sub-package

**Purpose**: Executes upgrade logic through static conversion functions

**Versions Supported**: From 1.0.0 (first release) onward

#### Framework Converter (Automatic)

```cpp
// Automatically created by framework
// Application developer doesn't manage this
```

#### Application Converter (Developer-Managed)

```cpp
// In your Model class:
Handle(ActData_CAFConverter) MyDemo_Model::converterApp()
{
  return new ActData_CAFConverter(
    ActData_ConversionStream()
      << ActData_ConversionTuple(
           VersionLog_v1,      // From version
           VersionLog_v2,      // To version
           APP_CVRS::v1_to_v2  // Conversion function
         )
      << ActData_ConversionTuple(
           VersionLog_v2,
           VersionLog_v3,
           APP_CVRS::v2_to_v3
         )
      << ActData_ConversionTuple(
           VersionLog_v3,
           VersionLog_v4,
           APP_CVRS::v3_to_v4
         )
  );
}
```

**Return NULL** if no conversion needed.

#### Incremental Conversion

Conversions are chained:

```
v1 → v2 → v3 → v4
```

Opening v1 file in v4 environment:
1. Convert v1 → v2
2. Convert v2 → v3
3. Convert v3 → v4

**Critical**: No version gaps allowed!

```cpp
// ✗ WRONG (gap between v2 and v4):
ActData_ConversionStream()
  << ActData_ConversionTuple(v1, v2, v1_to_v2)
  << ActData_ConversionTuple(v3, v4, v3_to_v4)  // Missing v2→v3!

// ✓ CORRECT:
ActData_ConversionStream()
  << ActData_ConversionTuple(v1, v2, v1_to_v2)
  << ActData_ConversionTuple(v2, v3, v2_to_v3)  // No gap
  << ActData_ConversionTuple(v3, v4, v3_to_v4)
```

### CAF Conversion Asset

**Class**: `ActData_CAFConversionAsset`

**Purpose**: Ready-to-use atomic conversion operations

#### Available Operations

```cpp
// Update version numbers in document
ActualizeVersions();

// Change Parameter type (obsolete - use Context instead)
ChangeParameterType();
```

### CAF Conversion Context

**Class**: `ActData_CAFConversionContext`

**Purpose**: Comprehensive tool for Parameter modifications with automatic normalization

#### Supported Operations

1. **Insertion/Appending** - Add Parameters at specific positions
2. **Modification** - Update Parameter data
3. **Removal** - Delete Parameters

#### Key Features

- **Original PID addressing** - Work with version-specific Parameter IDs
- **Reference normalization** - Automatically updates all affected references
- **Tree Node preservation** - Maintains parent-child relations
- **"Ghost" label elimination** - Removes dummy labels via save/restore cycle

#### Workflow

```cpp
// 1. Create Context
ActData_CAFConversionContext ctx;

// 2. Record modifications (no actual changes yet)
ctx.InsertParameter(nodeID, beforePID, newParamDTO);
ctx.RemoveParameter(nodeID, targetPID);
ctx.ModifyParameter(nodeID, targetPID, newDataDTO);

// 3. Apply all modifications atomically
ctx.Apply(model);
```

**Philosophy**: Like OCCT's Re-Shaper
- Record all changes first
- Apply consistently in one operation
- Ensures efficiency and consistency

## Data Transfer Objects (DTOs)

### Why DTOs?

Parameters are transient Data Cursors - cannot be used directly for data transfer. DTOs solve this:

```
┌──────────────┐
│  Parameter   │ (Transient Cursor)
│  ┌────────┐  │
│  │  ↓     │  │
│  │ DTO    │  │ (Transferable Data)
│  └────────┘  │
└──────────────┘
```

### DTO Structure

```
Parameter DTO
  ├─ Global ID (GID)
  │   ├─ Node ID
  │   └─ Parameter ID (PID)
  └─ Data (type-specific)
```

### Modification Rules

1. **One modification type per GID** - Cannot combine:
   - Modification + Removal
   - Removal + Insertion
   - Modification + Insertion
   
2. **Multiple insertions OK** - Same "before PID" allowed

3. **Contiguous tagging** - Context ensures Parameter tags have no gaps

## Atomic Operations

### Insertion

**Purpose**: Add Parameter before existing one

**Basis PID**: Original PID of Parameter to insert before

**Use `-1`** for appending

**Example:**
```
v1: [100, 101, 102, 103]
Insert before 102:
v2: [100, 101, 102, 103, 104]
            ↑ new ↑ shifted
```

### Modification

**Purpose**: Update Parameter data (type cannot change)

**Basis PID**: Original PID of Parameter to update

**Reference-safe**: Does not affect relationships

### Removal

**Purpose**: Delete Parameter

**Basis PID**: Original PID of Parameter to remove

**Reference-unsafe**: Triggers normalization:
- Nullify plain references
- Remove from reference lists
- Disconnect Tree Functions
- Clean back-references

## Testing Approach

### Test Data Models

Specific test models with defined structures:
- **ABC-01**: Node C (working node) + Node B (external referrer)

### Test Methodology

```
1. Create sample data model
2. Apply Conversion Context modifications
3. Dump resulting model (CAF Dumper)
4. Compare with reference dump file
5. Reference validated manually once
```

### Example Test Model (ABC-01)

```
    A (root)
   / \
  C   B
  ↑   ↓
  └───┘ References:
        - Reference List
        - Reference Parameter
        - Tree Function (2 in, 1 out)
```

---

**Previous**: [← Undo & Redo](05-undo-redo.md) | **Next**: [Comparison with TObj →](07-comparison-tobj.md)
