# Undo & Redo

## Overview

Active Data's Undo/Redo functionality fully leverages standard OCAF capabilities while adding framework-specific features for active data models with Tree Functions.

## Requirements

### Core Requirements

1. **Organic fit with Tree Functions** - Moving between states must maintain data model validity

2. **Three usage scenarios:**
   - No Tree Functions (passive storage)
   - Tree Functions executed in same transaction as initiating data
   - Tree Functions executed in different transaction (requires LogBook recovery)

3. **Batch operations** - Ability to undo/redo multiple steps at once

4. **Application-specific metadata** - Bind data to transactions (e.g., Unicode names for GUI)

5. **Exclusions** - Certain operations outside UR scope:
   - Pre-population on `NewEmpty()` invocation
   - Compatibility conversion

## Transaction Engine

**Class**: `ActData_TransactionEngine` (and subclasses)
**Purpose**: Service provider for deployment and management of transactional scopes

### Simple Transaction Engine

**Class**: `ActData_TransactionEngine`

**Features:**
- Pure wrapper for OCAF `TDocStd_Document` transactions
- Delegates to standard OCCT services
- Base class for customized engines
- **Use when**: No transaction naming or custom metadata needed

**Structure:**
```
ActData_TransactionEngine
         ↓
   TDocStd_Document
```

### Extended Transaction Engine

**Class**: `ActData_ExtTransactionEngine`

**Features:**
- Extends Simple Transaction Engine
- Binds user-specific data to each transaction
- Maintains own Undo/Redo collections (Data Stack)
- Synchronizes with OCAF Modification Deltas

**Structure:**
```
ActData_ExtTransactionEngine
    ├── ActData_TransactionEngine
    │        ↓
    │  TDocStd_Document
    └── Data Stack (TxData collections)
```

#### TxData Structure

Stores dynamically growing collections of primitive types:
- Integer
- Real
- Boolean
- String

#### Data Stack Management

**Two Collections:**
- **Undo List**: Accumulates committed transactions
- **Redo List**: Populated when Undo is called

**Distribution Rules:**
```
COMMIT → [Item added to Undo]
UNDO   → [Move from Undo to Redo]
REDO   → [Move from Redo to Undo]
COMMIT (when Redo non-empty) → [Clear Redo]
```

**Undo Limit:**
- Configurable integer value
- Shared with OCAF Document
- When exceeded: oldest Delta thrown away
- Applies to both OCAF Deltas and TxData items

**Example Workflow:**

```
UNDO list         REDO list
[1 2 3 4 5]       []            ← After 5 commits

UNDO called:
[1 2 3 4]         [5]

UNDO called again:
[1 2 3]           [4 5]

COMMIT (item 6):
[1 2 3 4]         []            ← Redo cleared

If Undo Limit = 5 and COMMIT (item 7):
[2 3 4 5 6]       []            ← Oldest (1) removed
```

## Working Without Transactions

> **Warning**: Use with great care!

### Use Cases

Sometimes modifications shouldn't appear in Undo/Redo stack or you want to avoid attribute backup overhead.

### Problems with Mixed Approach

**Example Scenario:**

```
Transaction 1:
  Label A ← Attribute X

UNDO:
  Label A (empty)

Non-transactional change:
  Label A ← Attribute Y

REDO attempt:
  CRASH! (tries to create X but Y already exists)
```

**Conclusion**: Mixing transactional and non-transactional modifications is unsafe.

### Disable/Enable Methods

```cpp
// Disable transactions (use with caution!)
ActData_TransactionEngine::DisableTransactions();

// Re-enable transactions
ActData_TransactionEngine::EnableTransactions();
```

## Best Practices

1. **Always use transactions** for data modifications
2. **Choose appropriate engine**:
   - Simple: For anonymous transactions
   - Extended: For named transactions or custom metadata
3. **Set reasonable Undo Limit** to balance functionality and memory
4. **Test Undo/Redo** with Tree Function dependencies
5. **Avoid non-transactional modifications** unless absolutely necessary

## Example: Named Transactions

```cpp
// In your Model class, implement:
Handle(ActData_TransactionEngine) MyModel::createTransactionEngine()
{
  return new ActData_ExtTransactionEngine();
}

// Usage:
model->OpenCommand(); // Start transaction
  // ... modifications ...
  model->GetTransactionEngine()->SetName("Add Point");
model->CommitCommand(); // End transaction

// Later:
model->Undo(); // Undoes "Add Point" transaction
```

## LogBook Recovery

> **TODO**: SpyLog functionality still needs to be described.

For active data models where Tree Functions execute in separate transactions, the persistent LogBook ensures proper execution tracking across Undo/Redo operations.

---

**Previous**: [← Mesh Support](04-mesh.md) | **Next**: [Backward Compatibility →](06-backward-compatibility.md)
