# Copy & Paste

## Overview

Copy/Paste functionality in Active Data works with Data Nodes and their user-defined sub-trees (built with Tree Node Parameters). Individual Parameters cannot be copied without copying the parent Node.

## Requirements

### Core Principles

1. **Leverage OCAF standard functionality** - Benefit from built-in copy/paste mechanisms
2. **Support custom AD attributes** - All Active Data OCAF attributes provide proper `Paste()` implementation
3. **Produce well-formed results** - Maintain data integrity and reference consistency
4. **Preserve local dependencies** - References within copied sub-tree are maintained
5. **Handle external references intelligently** - Clean up or preserve based on customizable rules

### Reference Handling Rules

**Default Behavior:**
- **In-scoped references** (within copied tree): Adjusted to point to copies
- **Out-scoped references** (pointing outside): Removed by default
- **Exception**: Variable references preserved by default

**Customizable via Reference Filter:**
- Specify Tree Function types (GUIDs) to preserve globally
- Specify Reference Parameter IDs to keep external pointers

### Additional Requirements

- **Preserve Tree Node hierarchy** - User-tree structure intact after copy/paste
- **Two-stage operation** - Copy and Paste can be invoked separately
- **Temporal isolation** - Source modifications after Copy don't affect Paste result
- **Handle "ghost" references** - Broken references to deleted data handled gracefully
- **Prevent circular pastes** - Cannot paste into source or source's children
- **Silent modifications** - LogBook unaffected (no unwanted Tree Function triggers)

## Architecture

### Copy/Paste Engine

**Class**: `ActData_CopyPasteEngine`
**Location**: `ActiveData` library, Kernel sub-package

**Responsibilities:**
- Internal copy/paste logic
- Co-worker for `ActData_BaseModel`
- Manages buffering section in OCAF document

### Buffer Structure

```
Data Model
├── Versioning section
├── Partitioning section
├── Copy/Paste buffering section ← Temporary storage
│   └── Buffer HEAD Label
│       └── Temporary deep copy of source sub-tree
└── LogBook section
```

**Note**: Buffer is:
- Part of OCAF document (enables use of OCAF copy/paste tools)
- Cleaned on file load (not persisted)
- Useful for debugging (can be dumped)

## Workflow

### Usage Example

```cpp
// 1. User selects source Node
Handle(ActAPI_INode) sourceNode = ...;

// 2. Copy to buffer
model->CopyNode(sourceNode);

// 3. User can modify source (buffer unaffected)
sourceNode->SetSomeParameter(newValue);

// 4. Paste as child of target
Handle(ActAPI_INode) targetNode = ...;
Handle(ActAPI_INode) pastedNode = model->PasteAsChild(targetNode);
```

### Internal Process

The Copy/Paste Engine executes three main stages:

#### Stage 1: Flattening

```
Source Tree      Buffer Section
    A      →         A
   / \              B
  B   C             C
```

- Iterate over source user-tree
- Deep copy each Node
- Place in buffer section (flat structure, no Tree Node connectivity yet)
- Node types mixed (no sub-Partitions)
- Build **Relocation Table**: source label → copied label mapping
- Build **Sampler Tree**: topological structure of source tree

#### Stage 2: Sampler Tree Reconstruction

```
Sampler Tree      Relocation Table
    A             A_src → A_copy
   / \            B_src → B_copy
  B   C           C_src → C_copy
      ↓
Apply to copies
```

- Use Sampler Tree + Relocation Table
- Rebuild Tree Node connectivity on copies
- Result: Well-formed topological structure

**Why Sampler Tree?**
- Immutable during copy/paste
- Pure topology (no domain-specific binding)
- Can be reused for other algorithms

#### Stage 3: Normalization

**Reference Classification:**

| Reference Type | In-Scoped | Out-Scoped |
|---------------|-----------|------------|
| **Direct** | | |
| Tree Function Parameters | Adjust via Relocation Table | Remove or keep (filter) |
| Reference Parameters | Adjust via Relocation Table | Remove or keep (filter) |
| **Back References** | | |
| INPUT Readers | Adjust | Remove |
| OUTPUT Writers | Adjust | Remove |
| REFERER observers | Adjust | Remove |

**In-Scoped**: Reference stays within copied tree
**Out-Scoped**: Reference points outside copied tree

### Reference Filter

Customize which out-scoped references to preserve:

```cpp
// In your custom Model class
void MyDemo_Model::invariantCopyRefs(
  ActAPI_FuncGUIDStream& FuncGUIDs,
  ActAPI_ParameterLocatorStream& Refs) const
{
  // Preserve specific Tree Functions
  FuncGUIDs << MyDemo_MeshFunc::GUID();
  
  // Preserve specific Reference Parameters
  Refs << ActAPI_ParameterLocator(
    STANDARD_TYPE(MyDemo_AnimationNode)->Name(),
    MyDemo_AnimationNode::PID_TopoReference
  );
}
```

## Special Cases

### Ghost References

**Scenario**: Referenced Node/Parameter deleted between Copy and Paste

**Handling**:
- Out-scoped ghost references → Always removed (data consistency)
- In-scoped should not occur (entire sub-tree copied)

### Self-Contained Labels (OCAF Peculiarity)

**Definition**: Label where all references are local (to label and its children)

**Special Treatment**:
- OCAF handles these differently
- Scope Classifier must account for this
- See unit test case 3.5

## Unit Tests

Test model **ABC-01**:

```
    A (root)
   / \
  C   B (external referrer)
      ↓
    References to C:
    - Reference List
    - Reference Parameter  
    - Tree Function (2 inputs, 1 output)
```

### Test Cases

#### Case 1: Simple Copy
Copy plain Node without hierarchies/references. Verify independence from source.

#### Case 2: Tree Copy
Copy entire sub-tree. Verify topology preservation.

#### Case 3: Tree Function References

**Case 3.1**: In-scoped only → All preserved
**Case 3.2**: Out-scoped inputs → Disconnect
**Case 3.3**: Out-scoped outputs → Disconnect
**Case 3.4**: Fully external → Clean back-refs
**Case 3.5**: Self-contained → Preserve (OCAF special case)

#### Case 4: Evaluation Functions
Verify Tree Functions for variables not lost.

#### Case 5: Reference Parameters

**Case 5.1**: In-scoped → Adjust
**Case 5.2**: Out-scoped → Disconnect
**Case 5.3**: Out-scoped + filter → Preserve
**Case 5.4**: Repeated copy with filter → Filter propagates
**Case 5.5**: Filter after file open → Filter re-populated

#### Case 6: Mesh Attribute
Verify custom Mesh Attribute properly copied.

#### Case 7-9: Ghost References
Verify handling of deleted reference targets in various scenarios.

## Best Practices

1. **Define reference filters** for your specific needs
2. **Test copy/paste** with complex reference structures
3. **Consider memory** with large data sets (future: implement Cut operation)
4. **Use unit tests** as examples for implementation

---

**Previous**: [← Tree Functions](02-tree-functions.md) | **Next**: [Mesh Support →](04-mesh.md)
