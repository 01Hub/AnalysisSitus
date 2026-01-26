# Tree Functions

## Overview

Tree Functions bring the concept of "stored procedures" from databases to OCAF-based applications. They represent persistent algorithms stored alongside data.

### Comparison with Database Stored Procedures

| Aspect | Database Stored Procedures | Tree Functions |
|--------|---------------------------|----------------|
| **Location** | Stored at database level | Stored in OCAF document |
| **Purpose** | Simplify logic, improve performance | Create dependency graphs, enable automatic updates |
| **Architecture** | Client-server | Desktop application (local storage) |
| **Performance** | Critical concern | Less critical (local execution) |
| **Concurrency** | Requires protection/locking | Not needed (single user) |

### When to Use Tree Functions

Consider Tree Functions when you need to:

1. **Organize data into dependency graphs** - Establish relationships beyond simple hierarchy
2. **Enable automatic re-execution** - Dependent algorithms update when inputs change
3. **Create active data models** - Data that intelligently responds to modifications

## Architecture

### Active vs Passive Data Models

#### Passive Data Model (Without Tree Functions)

```
Algorithm → Data
```

- Algorithm is aware of data model
- Direct manipulation of data objects
- Algorithm logic fully separate from data

#### Active Data Model (With Tree Functions)

```
Data Model → Tree Function → Algorithm
     ↓              ↓              ↓
  Inputs      Execute()      Concrete Logic
```

- Data model maintains dependency graph
- Supplies algorithms with inputs and manages outputs
- Modification triggers Execute() method
- Tree Function inherits from `ActData_BaseTreeFunction`

### Decoupling Algorithms from Data: Adapter Pattern

**Problem**: Tree Functions risk mixing algorithmic logic with data model internals

**Solution**: Use Adapter pattern to separate concerns

```
Tree Function
     ↓
Concrete Input Adapter ←→ Abstract Input
     ↓                          ↓
Your Algorithm ←←←←←← Abstract Output
     ↓                          ↓
Concrete Output Adapter ←→ Algorithm Result
```

**Benefits of Separation:**

1. Change data model without affecting algorithms
2. Test algorithms without building sample data models
3. Reuse algorithms outside your application as libraries

### Example Workflow

```cpp
// Adapter interfaces
class AbstractInput {
public:
  virtual double GetX() = 0;
  virtual double GetY() = 0;
  virtual double GetZ() = 0;
};

class AbstractOutput {
public:
  virtual void SetNewX(double x) = 0;
  virtual void SetNewY(double y) = 0;
  virtual void SetNewZ(double z) = 0;
};

// Your algorithm (OCAF-independent)
class YourCustomAlgorithm {
public:
  void Execute(AbstractInput* input, AbstractOutput* output) {
    // Use only adapter methods
    double x = input->GetX();
    double y = input->GetY();
    double z = input->GetZ();
    
    // Process data...
    
    output->SetNewX(newX);
    output->SetNewY(newY);
    output->SetNewZ(newZ);
  }
};

// OCAF-specific adapters (bridge to data model)
class OCAFInput : public AbstractInput {
  // Implements GetX(), GetY(), GetZ() using OCAF
};

class OCAFOutput : public AbstractOutput {
  // Implements SetNewX(), SetNewY(), SetNewZ() using OCAF
};
```

## Example: Hydrodynamics Dependency Graph

```
Prepare CAD Model
     ├→ Build Mesh → Validate Mesh → CFD Analysis
     │                                      ↓
     ├→ Mass-Inertia Properties      Motion RAO
     │                                      ↓
     └→ Import Mesh → Validate Mesh ──→ Calculate Loads
```

**Key Points:**
- "Prepare CAD model" provides geometry
- Multiple paths: meshing, property calculation
- Directed links show input/output dependencies
- You define input/output Parameters for each function
- Framework handles dependency traversal

## Variables Mechanism

Active Data provides specialized Tree Functions for implementing global variables.

### Variable Structure

Each variable has:
- **Name**: Identifier
- **Value**: Computed or assigned value
- **Semantic ID**: Physical nature (units, range, etc.)
- **Evaluation String**: Mathematical expression

### Variable Types

Currently supported:
- Integer
- Real (with evaluation support via `ActData_RealEvaluatorFunc`)
- Boolean
- String

### Implementation

#### 1. Mark Parameters as Expressible

```cpp
ABCData_XYZNode::ABCData_XYZNode()
{
  REGISTER_PARAMETER (Name, PID_Name);
  REGISTER_PARAMETER (Shape, PID_DummyShapeA);
  REGISTER_PARAMETER_EXPR(Real, PID_Real); // Expressible!
  REGISTER_PARAMETER (TreeFunction, PID_TFunc);
}
```

#### 2. Connect Evaluator

```cpp
// Real Variable 1 depends on Integer Variables 1 & 2
RealVarNode1->ConnectEvaluator(
  ActData_RealVarNode::Param_Value,
  ActAPI_ParameterStream() << IntParam1 << IntParam2
);
```

### Dependency Graph Example

```
     x (variable)
      ↓
     y = f(x) (variable)
      ↓
ActData_RealEvaluatorFunc
      ↓
ActAux_ExprCalculator
      ↓
Your Custom Evaluator
      ↓
   ┌──┴──┬──┬──┐
Param  Param  Param
 0:1    0:2    0:3
```

### Service Methods

`ActData_BaseModel` provides:

```cpp
// Create new variable
AddVariable();

// Rename variable (updates all expression references)
RenameVariable();

// Delete variable (use standard DeleteNode())
```

### Expression Evaluation

- **Framework provides**: Mechanism for binding evaluators
- **You provide**: Actual evaluator (Python, Tcl, custom parser, etc.)
- **Syntax**: Application-specific (not defined by AD)

### Example Usage

See unit tests for complete examples:
- Test case: `ActTest_BaseModelEvaluation`

## Best Practices

1. **Keep algorithms separate** from Tree Functions (use adapters)
2. **Define clear interfaces** for input/output
3. **Use semantic IDs** for physical quantities
4. **Choose appropriate evaluator** for your domain
5. **Test algorithms independently** of data model

---

**Previous**: [← Getting Started](01-getting-started.md) | **Next**: [Copy & Paste →](03-copy-paste.md)
