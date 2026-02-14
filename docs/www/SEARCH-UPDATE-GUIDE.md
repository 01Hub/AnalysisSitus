# How to Update the Search Index

## The Problem

The search index (`search-index.json`) is **static** - it doesn't automatically update when you add or edit documentation pages.

## When to Update

Rebuild the search index whenever you:
- ✏️ Add new HTML pages
- 📝 Edit page titles or content
- 🔄 Modify headings (H1, H2, H3)
- 🗑️ Delete pages
- 📂 Move/rename pages

## Solutions (Pick One)

### Option 1: Manual Rebuild (Simplest) ⭐

**When**: After making documentation changes

**Windows**:
```bash
cd docs\www
node build-search-index.js
```

Or just **double-click**: `rebuild-search.bat`

**Linux/Mac**:
```bash
cd docs/www
./rebuild-search.sh
```

**Takes**: ~1-2 seconds

---

### Option 2: Watch Mode (Convenient for Active Development)

**Use when**: You're actively editing documentation

**Start watching**:
```bash
cd docs/www
node watch-and-rebuild.js
```

**What it does**:
- Watches all HTML files for changes
- Auto-rebuilds index 2 seconds after you save
- Runs in the background
- Press Ctrl+C to stop

**Perfect for**: Writing/editing multiple pages

---

### Option 3: Git Pre-Commit Hook (Automatic)

**Use when**: You want index to auto-update on git commit

**Installation**:

1. Copy the hook file:
```bash
cp docs/www/.git-pre-commit-hook .git/hooks/pre-commit
```

2. Make it executable (Linux/Mac):
```bash
chmod +x .git/hooks/pre-commit
```

3. For Windows, you may need Git Bash

**What it does**:
- Detects when you commit HTML changes
- Auto-rebuilds search index
- Adds updated index to your commit
- Fails commit if rebuild fails

**Perfect for**: Team environments, ensuring index is always up-to-date

---

### Option 4: CMake Integration (Advanced)

Add to your `CMakeLists.txt`:

```cmake
# Add search index rebuild target
add_custom_target(rebuild_search
    COMMAND ${NODE_EXECUTABLE} build-search-index.js
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/docs/www
    COMMENT "Rebuilding search index..."
)

# Auto-rebuild when installing docs
add_custom_command(TARGET install POST_BUILD
    COMMAND ${NODE_EXECUTABLE} build-search-index.js
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/docs/www
)
```

Then:
```bash
cmake --build . --target rebuild_search
```

---

## Quick Reference

| Method | When to Use | Pros | Cons |
|--------|-------------|------|------|
| **Manual** | Occasional updates | Simple, no setup | Easy to forget |
| **Watch mode** | Active editing | Automatic, immediate | Requires terminal |
| **Git hook** | Team workflow | Never forget | Requires git |
| **CMake** | Build integration | Part of build process | More complex |

## Recommended Workflow

### For Solo Development:
1. Use **watch mode** while editing docs
2. Or just **manual rebuild** when done

### For Team/Production:
1. Add **git pre-commit hook**
2. Or integrate into **build system**
3. Document in README for team

## Verifying the Update

After rebuilding, check:

```bash
# Windows
dir search-index.json

# Linux/Mac
ls -lh search-index.json
```

You should see:
- Updated timestamp
- File size ~340-350 KB (depends on content)

Or check the script output:
```
✅ Search index generated successfully!
📄 Indexed 204 pages
💾 Saved to: search-index.json
📦 File size: 341.73 KB
```

## Troubleshooting

### "Cannot find module" error

**Problem**: Node.js can't find the script

**Solution**: Make sure you're in `docs/www` directory
```bash
cd docs/www
node build-search-index.js
```

### "Permission denied" error

**Problem**: Script not executable (Linux/Mac)

**Solution**:
```bash
chmod +x rebuild-search.sh
chmod +x watch-and-rebuild.js
```

### Index doesn't update in browser

**Problem**: Browser cached old index

**Solution**:
- Hard refresh: Ctrl+F5 (Windows) or Cmd+Shift+R (Mac)
- Or clear browser cache
- Or add version query: `search-index.json?v=2`

### Watch mode doesn't detect changes

**Problem**: File watcher not working

**Solution**:
- Try manual rebuild instead
- Check if file is in excluded directory (`js/`, `css/`, etc.)
- Restart watch mode

## Best Practices

### ✅ DO:
- Rebuild after significant content changes
- Test search after rebuilding
- Commit updated `search-index.json` to git
- Document rebuild process for your team

### ❌ DON'T:
- Manually edit `search-index.json` (always regenerate)
- Forget to rebuild for weeks (index gets stale)
- Delete `search-index.json` (breaks search)

## Automation Ideas

### Weekly Scheduled Rebuild

**Windows Task Scheduler**:
```batch
schtasks /create /tn "Rebuild Search" /tr "node C:\path\to\docs\www\build-search-index.js" /sc weekly
```

**Linux Cron**:
```bash
0 0 * * 0 cd /path/to/docs/www && node build-search-index.js
```

### GitHub Actions (CI/CD)

```yaml
name: Rebuild Search Index
on:
  push:
    paths:
      - 'docs/www/**/*.html'

jobs:
  rebuild:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v2
      - uses: actions/setup-node@v2
      - run: cd docs/www && node build-search-index.js
      - run: git add docs/www/search-index.json
      - run: git commit -m "Update search index" || exit 0
      - run: git push
```

## Files You'll Use

```
docs/www/
├── build-search-index.js      # Main rebuild script
├── watch-and-rebuild.js       # Watch mode script
├── rebuild-search.bat         # Windows quick rebuild
├── rebuild-search.sh          # Linux/Mac quick rebuild
├── .git-pre-commit-hook       # Git hook template
└── search-index.json          # Generated index (commit this!)
```

## Summary

**Simplest approach**: Just run this when docs change:
```bash
cd docs/www
node build-search-index.js
```

**Or double-click** `rebuild-search.bat` on Windows!

That's it! The search index will be updated and users will see your changes. 🎉
