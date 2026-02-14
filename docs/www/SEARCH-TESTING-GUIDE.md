# Search Testing Guide

## The Problem with file:// Protocol

If you're opening HTML files directly by double-clicking them (which uses `file://` protocol), the search **will not work** due to browser security (CORS policy).

```
❌ file:///C:/work/Asitus/docs/www/index.html  → Search FAILS
✅ http://localhost:8000/index.html            → Search WORKS
```

## Solution: Use Local HTTP Server

I've created a simple local server to test the documentation properly.

### Method 1: Quick Start (Windows) ⭐

**Double-click this file:**
```
docs\www\serve.bat
```

Then open your browser to:
```
http://localhost:8000/
```

### Method 2: Command Line

**Windows:**
```bash
cd docs\www
node serve.js
```

**Linux/Mac:**
```bash
cd docs/www
./serve.sh
```

**Or with custom port:**
```bash
node serve.js 8080
```

### What You'll See

```
============================================================
📚 Analysis Situs Documentation Server
============================================================

🌐 Server running at: http://localhost:8000/
📂 Serving from: C:\work\Asitus\docs\www

📖 Open in browser:
   http://localhost:8000/index.html
   http://localhost:8000/test-search.html
   http://localhost:8000/search-demo.html

⏹  Press Ctrl+C to stop
```

## Testing the Search

### 1. Debug Page (Recommended First)

Open: http://localhost:8000/debug-search.html

This page will:
- ✅ Show your environment (protocol, path, etc.)
- ✅ Test if index loads
- ✅ Test actual search for "gltf"
- ✅ Show detailed error messages

### 2. Test Search Page

Open: http://localhost:8000/test-search.html

Try searching for:
- **gltf** - glTF format pages
- **AAG** - Attributed Adjacency Graph
- **mesh** - Mesh processing
- **assembly** - Assembly documentation
- **feature recognition** - Feature recognition

### 3. Real Pages

Open: http://localhost:8000/index.html

Use the search box in the header (top right).

### 4. Feature Pages

Open: http://localhost:8000/features/features_aag.html

Search should work here too (tests the `../` path logic).

## Troubleshooting

### "Port already in use" Error

Someone else is using port 8000. Try a different port:
```bash
node serve.js 8001
```

### Search Still Doesn't Work

**Check browser console** (F12):

**Look for:**
```
✅ Search index loaded: 204 pages  ← Good!
```

**Or errors:**
```
❌ Failed to load search index: ...
```

**Common issues:**

1. **CORS Error**
   - You're using `file://` protocol
   - Solution: Use the local server

2. **404 Error on search-index.json**
   - Path detection is wrong
   - Check console: "Tried path: ..."
   - File the bug with page URL

3. **No results for valid terms**
   - Index might be outdated
   - Solution: Rebuild index
   ```bash
   cd docs/www
   node build-search-index.js
   ```

4. **JavaScript errors**
   - Check browser console for red errors
   - Report the error message

### Verify Index File Exists

```bash
# Windows
dir docs\www\search-index.json

# Linux/Mac
ls -lh docs/www/search-index.json
```

You should see:
```
-rw-r--r-- 1 user user 342K Feb 15 00:02 search-index.json
```

### Rebuild Search Index

If the index is missing or corrupted:

```bash
cd docs/www
node build-search-index.js
```

Expected output:
```
✅ Search index generated successfully!
📄 Indexed 204 pages
💾 Saved to: search-index.json
📦 File size: 341.73 KB
```

## Alternative: Python Simple Server

If you don't want to use Node.js, you can use Python:

**Python 3:**
```bash
cd docs/www
python -m http.server 8000
```

**Python 2:**
```bash
cd docs/www
python -m SimpleHTTPServer 8000
```

Then open: http://localhost:8000/

## Alternative: Browser Extensions

Some browsers have extensions that run local HTTP servers:

- **Chrome**: Web Server for Chrome
- **Firefox**: Live Server extension
- **VS Code**: Live Server extension

## Permanent Solution

For production deployment, the documentation would be served by a web server (Apache, Nginx, etc.), so CORS is not an issue.

The search is designed to work perfectly when deployed to:
- ✅ analysissitus.org
- ✅ GitHub Pages
- ✅ Any web server
- ✅ Local HTTP server (for testing)

But **not** with:
- ❌ file:// protocol (browser security restriction)

## Quick Test Checklist

- [ ] Start local server: `node serve.js`
- [ ] Open http://localhost:8000/debug-search.html
- [ ] Click "Test Load Index" button
- [ ] See "✅ Success! Loaded 204 pages"
- [ ] Click "Test Search for 'gltf'" button
- [ ] See results listed
- [ ] Open http://localhost:8000/index.html
- [ ] Use search box in header
- [ ] Type "gltf"
- [ ] See dropdown with results
- [ ] Click a result
- [ ] Navigate to that page

If all steps pass: ✅ Search is working!

## Summary

**To test search:**

1. **Run server**: `node serve.js` (or double-click `serve.bat`)
2. **Open browser**: http://localhost:8000/
3. **Search**: Type in search box
4. **Enjoy**: Instant results!

**Don't** open files directly with `file://` - it won't work due to browser security.
