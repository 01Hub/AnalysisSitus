# Comparison with TObj

## Overview

TObj is another OCAF-based framework shipped with Open CASCADE Technology. This comparison helps understand when to choose Active Data vs TObj.

## Feature Comparison

| Feature | Active Data | TObj |
|---------|-------------|------|
| **Tree Separation** | User tree ≠ Storage tree (uses TDataStd_TreeNode) | User tree = Storage tree |
| **OCAF Exposure** | Completely hidden (no TDF_Label needed) | TDF_Label required for object creation |
| **Custom Attributes** | Forbidden (uses standard set only) | Encouraged for extensibility |
| **Storage Drivers** | Standard OCAF drivers | Custom drivers needed |
| **Sub-models** | Not supported | Supported concept |
| **Object Flags** | Generic application-specific flags | Standard flags (hidden, saved, etc.) |
| **Data Model Type** | **Active** (TFunction enabled) | **Passive** |
| **Variables Mechanism** | Built-in (TFunction-based) | Not included |
| **Compatibility Conversion** | Comprehensive toolkit | Not provided |
| **Learning Curve** | Moderate | Easier to learn |
| **Copy/Paste** | Sophisticated (handles complex refs) | Straightforward |

## Detailed Differences

### 1. Storage vs User Hierarchy

**TObj:**
```
Storage Tree = User Tree
    A
   / \
  B   C  (same in OCAF and GUI)
```

**Active Data:**
```
Storage Tree:        User Tree:
Partition A            Root
├─ Node1              ├─ Node1
├─ Node2              └─ Node2
Partition B               ├─ Node3
└─ Node3                  └─ Node4

(Separate structures)
```

**Implications:**
- TObj: Simpler, direct mapping
- Active Data: More flexible, complex copy/paste needs

### 2. OCAF Abstraction Level

**TObj:**
```cpp
// Need TDF_Label
TDF_Label nodeLabel = parent->FindChild(tag);
Handle(MyTObjNode) node = MyTObjNode::Create(nodeLabel);
```

**Active Data:**
```cpp
// Pure OOP, no TDF_Label
Handle(MyADNode) node = MyADNode::Instance();
model->AddNode(node, parent);
```

**Implications:**
- TObj: Direct OCAF manipulation possible
- Active Data: OCAF completely hidden

### 3. Attribute Philosophy

**TObj:**
- Encourages custom attributes
- Extend with domain-specific types
- Need custom storage/retrieval drivers

**Active Data:**
- Fixed set of Parameter types
- Express everything with primitives
- Use standard OCAF drivers

**Example:**

```cpp
// TObj approach:
class MyCustomAttribute : public TDF_Attribute {
  ComplexStructure myData;
  // Custom persistence
};

// Active Data approach:
class MyNode : public ActData_BaseNode {
  // PID_Field1 (Int)
  // PID_Field2 (Real)
  // PID_Field3 (String)
  // Express ComplexStructure through primitives
};
```

### 4. Active vs Passive

**TObj (Passive):**
```
User modifies data → Nothing happens automatically
```

**Active Data (Active):**
```
User modifies data → Tree Functions execute
                   → Dependent values update
                   → Execution graph traversed
```

**Example Use Case:**
```
In CAD/CAE:
  Change dimension → Geometry rebuilds
                  → Mesh regenerates
                  → Analysis re-runs
                  
TObj: Manual re-execution needed
Active Data: Automatic through dependency graph
```

### 5. Compatibility Conversion

**TObj:**
- No built-in tools
- Developer implements from scratch
- Manual version tracking

**Active Data:**
- CAF Converter framework
- CAF Conversion Context
- CAF Dumper for comparison
- Automatic version management

### 6. Variables

**TObj:**
- Not provided
- Implement if needed

**Active Data:**
- Built-in variable system
- Expression evaluation support
- Automatic dependency tracking

```cpp
// Active Data:
model->AddVariable("length", 10.0);
model->AddVariable("width", 5.0);
model->AddVariable("area", "length * width"); // Auto-evaluates

// TObj:
// Implement yourself
```

## When to Choose What?

### Choose TObj When:

✓ **Passive data model** sufficient
✓ **Simple hierarchy** (user tree = storage tree)
✓ **Direct OCAF access** desired
✓ **Custom attributes** needed
✓ **Easier learning curve** prioritized
✓ **Sub-models** required
✓ **Lightweight** solution preferred

### Choose Active Data When:

✓ **Active data model** needed (parametric dependencies)
✓ **Automatic re-calculation** required
✓ **Complex relationships** between objects
✓ **Compatibility conversion** important
✓ **Variables mechanism** needed
✓ **Standard OCAF compliance** valued
✓ **Copy/paste** with complex references needed
✓ **Established best practices** preferred

## Use Case Examples

### TObj Suitable For:

- Document management systems
- Simple hierarchical data
- Configuration storage
- File system representation
- Straightforward CAD assemblies

### Active Data Suitable For:

- Parametric CAD systems
- CAE preprocessing/postprocessing
- Engineering analysis tools
- Feature-based modeling
- Design automation
- Applications with calculation workflows

## Migration Considerations

### From TObj to Active Data:

**Challenges:**
- Restructure custom attributes → standard Parameters
- Separate storage/user trees
- Implement Tree Functions for active behavior
- Adapt to different API style

**Benefits:**
- Gain parametric capabilities
- Get compatibility conversion tools
- Automatic dependency management
- More structured approach

### From Active Data to TObj:

**Challenges:**
- Lose parametric features
- Lose compatibility tools
- Lose variables mechanism
- Implement custom functionality

**Benefits:**
- Simpler architecture
- Direct OCAF control
- Custom attribute freedom
- Easier learning

## Conclusion

**TObj** = Abstracted OCAF-based product (simpler, more direct)

**Active Data** = OCAF usage practice (more structured, more features)

Both are valid approaches. Choice depends on:
1. Project requirements (passive vs active)
2. Team expertise (OCAF knowledge)
3. Long-term maintenance needs
4. Desired feature set

For engineering applications requiring parametric dependencies and automatic updates, **Active Data provides significant advantages**.

For simpler data management without calculation workflows, **TObj may be more appropriate**.

---

**Previous**: [← Backward Compatibility](06-backward-compatibility.md)
