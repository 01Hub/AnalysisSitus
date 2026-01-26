# Getting Started with Active Data Framework

## What is Active Data?

Active Data Framework provides a structured approach to organizing application data based on OCAF (Open CASCADE Application Framework). It brings object-oriented design patterns to OCAF-driven development.

## Why Active Data?

### Main Motivations

1. **Simplified OCAF Usage**: OCAF is powerful but requires assembling data models from low-level "bricks". Active Data provides higher-level object-oriented abstractions.

2. **Relationship Management**: Maintains interrelations between objects as the data model evolves (prevents memory leaks, updates references during moves/deletions).

3. **Unified Storage Format**: 
   - Nodes of same type stored together internally
   - Enables semi-automatic compatibility conversion
   - Supports automated correctness checks

4. **No OCAF Knowledge Required**: You can use Active Data without understanding OCAF internals, though OCAF knowledge is beneficial.

## Data Model Structure

### Hierarchy Overview

```
Data Model
├── Header with version
├── Partitions
│   ├── Partition (type A)
│   ├── Partition (type B)
│   └── Partition (type C)
│       ├── Node (type C)
│       └── Node (type C)
├── Copy/Paste buffer
└── LogBook for execution graph
```

### Core Components

#### 1. Data Model
Root object serving as entry point to entire data. Owns one or several Partitions depending on Node types.

#### 2. Partition
Groups Nodes of particular type together. Allows well-structured internal OCAF tree where different types aren't mixed.

#### 3. Node
Main abstraction representing domain-specific data objects. Internally composed of:
- **Properties**: Represented by Parameters
- **Relations**: Between properties

#### 4. Parameter
Primitive portion of data or relation attribute. Available types:

**Data Parameters:**
- `ActData_AsciiStringParameter` - ASCII string
- `ActData_StringArrayParameter` - 1D array of ASCII strings
- `ActData_StringMatrixParameter` - 2D array of ASCII strings
- `ActData_BoolParameter` - Boolean value
- `ActData_BoolArrayParameter` - 1D array of Boolean values
- `ActData_BoolMatrixParameter` - 2D array of Boolean values
- `ActData_IntParameter` - Integer value
- `ActData_IntArrayParameter` - 1D array of integers
- `ActData_IntMatrixParameter` - 2D array of integers
- `ActData_RealParameter` - Double precision floating-point
- `ActData_RealArrayParameter` - 1D array of reals
- `ActData_RealMatrixParameter` - 2D array of reals
- `ActData_ShapeParameter` - CAD shape
- `ActData_MeshParameter` - Mesh data (non-standard AD type)
- `ActData_SelectionParameter` - Mask of integer IDs (bitset)
- `ActData_NameParameter` - Unicode string
- `ActData_GroupParameter` - Header for logical groups (no value)

**Special Parameters:**
- `ActData_TypeNameParameter` - ASCII string for Node type (single instance per Node)

**Relational Parameters:**
- `ActData_TreeNodeParameter` - Parent-child hierarchy (user tree for GUI)
- `ActData_TreeFunctionParameter` - Dependency graph between Parameters
- `ActData_ReferenceParameter` - Reference to arbitrary data object or property
- `ActData_ReferenceListParameter` - List of references

#### 5. Tree Function
Abstraction for parametric dependency between arbitrary input/output Parameters. Identified by global unique IDs (GUIDs). Execution mechanism automatically invokes all Tree Functions on model update.

## Node Structure and States

### Node States

Data Nodes have three possible states:

1. **DETACHED**: Not bound to any raw data, cannot be used for manipulation
2. **ATTACHED + WELL-FORMED**: Bound to valid raw data, ready for use
3. **ATTACHED + BAD-FORMED**: Bound to invalid raw data (limited access, can populate to make WELL-FORMED)

### Node Parameters

Each Node contains two groups:

**Internal Parameters:**
- Technical framework aspects
- Immutable kernel present in any Node
- Stores object type, parent-child relations, back-references
- Managed implicitly by framework

**Custom Parameters:**
- Defined by application developer
- Stored separately from internal Parameters
- Represents actual domain-specific data

## Design Guidelines

### Expressing Data Objects

**Key Principles:**

1. **Static Collections**: Array/matrix Parameters have static sizes (except ReferenceList)
   - Workaround: Use auxiliary objects (hidden from users) for dynamic collections

2. **Standard Parameters Only**: Do not extend available Parameter types
   - Why: Maintains OCAF compatibility, follows AD philosophy
   - Solution: Express complex structures using standard primitives
   - Example: Instead of custom attribute, use hidden Nodes and sub-Nodes

3. **Semantic IDs**: Parameters can store semantic IDs for physical nature
   - Use for: Measurement units, validity ranges, etc.
   - Implementation: Reference to XML dictionary or similar

## Example: Cartesian Point Node

### Structure Definition

```
Cartesian Coord Node
├── X (double)
├── Y (double)
└── Z (double)
```

### Node Class Definition

```cpp
DEFINE_STANDARD_HANDLE(ABCData_XYZNode, ActData_BaseNode)

class ABCData_XYZNode : public ActData_BaseNode
{
public:
  // Parameter IDs
  enum ParamId
  {
    PID_PointName = ActData_BaseNode::UserParam_Last,
    PID_X,
    PID_Y,
    PID_Z,
    PID_Last = ActData_BaseNode::UserParam_Last + 
               ActData_BaseNode::RESERVED_PARAM_RANGE
  };

public:
  DEFINE_STANDARD_RTTI(ABCData_XYZNode, ActData_BaseNode)
  DEFINE_NODE_FACTORY(ABCData_XYZNode, Instance)

  static Handle(ActAPI_INode) Instance();

  virtual TCollection_ExtendedString GetName();
  virtual void SetName(const TCollection_ExtendedString& theName);

  void Init();

private:
  ABCData_XYZNode();
};
```

### Constructor Implementation

```cpp
ABCData_XYZNode::ABCData_XYZNode() : ActData_BaseNode()
{
  REGISTER_PARAMETER (Name, PID_PointName);
  REGISTER_PARAMETER_EXPR(Real, PID_X);
  REGISTER_PARAMETER_EXPR(Real, PID_Y);
  REGISTER_PARAMETER_EXPR(Real, PID_Z);
}
```

### Registration Macros

- **REGISTER_PARAMETER**: Associates ID with Parameter type
- **REGISTER_PARAMETER_EXPR**: Same + binds expression evaluation mechanism

## Working with Data

### Creating Nodes

Use factory method (enabled by `DEFINE_NODE_FACTORY` macro):

```cpp
Handle(ABCData_XYZNode) point = ABCData_XYZNode::Instance();
```

### Accessing Parameters

Parameters are addressed by their enumerated IDs defined in the Node class.

### Data Persistence

The framework automatically handles:
- Saving to disk (binary or text formats)
- Loading from files
- Maintaining data consistency

---

**Next**: [Tree Functions →](02-tree-functions.md)
