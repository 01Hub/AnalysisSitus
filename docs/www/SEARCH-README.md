# Client-Side Search for Analysis Situs Documentation

## Overview

A lightweight, instant client-side search system for static HTML documentation. No server required!

## Features

✅ **Instant results** - Search as you type, 300ms debounce
✅ **Smart ranking** - Prioritizes title, headings, keywords
✅ **Query highlighting** - Highlights matching terms in results
✅ **Section navigation** - Jump directly to relevant headings
✅ **Category organization** - Shows page categories
✅ **Responsive** - Works on desktop and mobile
✅ **Offline capable** - Everything runs client-side
✅ **Lightweight** - ~342KB index for 204 pages

## Files

```
docs/www/
├── build-search-index.js      # Index generator script
├── search-index.json           # Generated search index (342KB)
├── css/search.css              # Search UI styling
├── js/search.js                # Search functionality
├── search-demo.html            # Demo page
└── SEARCH-README.md            # This file
```

## Quick Start

### 1. Generate Search Index

Run this whenever documentation changes:

```bash
cd docs/www
node build-search-index.js
```

Output:
```
✅ Search index generated successfully!
📄 Indexed 204 pages
💾 Saved to: C:\work\Asitus\docs\www\search-index.json
📦 File size: 341.73 KB
```

### 2. Add Search to a Page

Add to `<head>`:

```html
<link rel="stylesheet" type="text/css" href="./css/search.css">
<script src="./js/search.js"></script>
```

Add to header navigation (as a new `<td>` in the header table):

```html
<td class="header-menu" style="width: 400px; padding-right: 20px;">
  <div class="search-container">
    <input type="text" id="search-input"
           placeholder="Search documentation..."
           autocomplete="off" />
    <span class="search-icon"></span>
    <div id="search-results"></div>
  </div>
</td>
```

### 3. Test It

Open `search-demo.html` in a browser and try searching!

## How It Works

### Index Generation

The `build-search-index.js` script:

1. Crawls all `.html` files in `docs/www/`
2. Extracts for each page:
   - Title
   - Headings (H1, H2 with IDs)
   - Content (first 1000 chars)
   - Keywords
   - Category
3. Creates a JSON index file
4. Skips directories: `js/`, `css/`, `imgs/`, `webfonts/`, `vtkjs/`, `active-data-pages/`
5. Skips files: `toc-demo.html`, `commands*.html`

### Search Algorithm

When user types, `search.js`:

1. Normalizes query (lowercase, remove special chars)
2. Calculates relevance score for each page:
   - Exact title match: 100 points
   - Title contains word: 50 points
   - Heading contains word: 30 points
   - Keyword match: 20 points
   - Category match: 15 points
   - Content contains word: 10 points
3. Returns top 10 results sorted by score
4. Highlights matching terms in results

### User Experience

- **Lazy loading**: Index loads on first search
- **Debouncing**: 300ms delay after typing stops
- **Minimum query length**: 2 characters
- **Keyboard support**: Escape to close results
- **Click outside**: Auto-closes results
- **Direct navigation**: Click result to go to page
- **Section links**: Jump to specific headings

## Customization

### Change Number of Results

Edit `search.js`:

```javascript
.slice(0, 10); // Change 10 to desired number
```

### Change Debounce Delay

Edit `search.js`:

```javascript
searchTimeout = setTimeout(() => {
  // ...
}, 300); // Change 300 to desired ms
```

### Change Scoring Weights

Edit the `calculateScore()` function in `search.js`:

```javascript
// Adjust these values:
if (normalizedTitle === normalizedQuery) score += 100;
if (normalizedTitle.includes(word)) score += 50;
// etc.
```

### Customize Appearance

Edit `search.css` to change:
- Colors
- Border radius
- Shadow effects
- Font sizes
- Spacing

### Exclude Files/Directories

Edit `build-search-index.js`:

```javascript
// Skip directories
if (['js', 'css', 'your-dir'].includes(file)) {
  continue;
}

// Skip files
if (file.startsWith('skip-me') || file.endsWith('-test.html')) {
  continue;
}
```

## Index Structure

```json
{
  "pages": [
    {
      "title": "AAG Overview",
      "url": "features/features_aag.html",
      "category": "Features",
      "excerpt": "Attributed adjacency graph (AAG) is the auxiliary...",
      "keywords": ["aag", "amazing", "adjacency", "graph"],
      "headings": [
        { "id": "aag-overview", "text": "AAG Overview", "level": 1 },
        { "id": "motivation", "text": "Motivation", "level": 2 }
      ],
      "content": "Attributed adjacency graph (AAG) is the auxiliary..."
    }
  ],
  "generated": "2026-02-15T10:30:00.000Z"
}
```

## Performance

### Index Size

- **204 pages**: ~342KB
- **500 pages**: ~800KB (estimated)
- **1000 pages**: ~1.5MB (estimated)

### Load Times

- First search: ~500ms (load index + search)
- Subsequent searches: <50ms (cached index)
- Network: Depends on connection, but cached after first load

### Optimization Tips

1. **Limit content size**: Currently stores first 1000 chars
   - Reduce in `extractContent()` if index is too large

2. **Reduce excerpt size**: Currently 200 chars
   - Adjust in `build-search-index.js`

3. **Compress index**: Use gzip compression on server
   - Can reduce size by ~70%

4. **CDN caching**: Serve `search-index.json` from CDN
   - Better global performance

## Browser Compatibility

- ✅ Chrome/Edge 90+
- ✅ Firefox 88+
- ✅ Safari 14+
- ✅ Opera 76+
- ⚠️ IE11: Not supported (uses modern JS)

## Troubleshooting

### Search doesn't work

1. Check browser console for errors
2. Verify `search-index.json` exists and loads
3. Check network tab for 404 errors
4. Ensure JS files are loaded in correct order

### No results found

1. Verify pages have content between `<!-- [BEGIN] contents -->` markers
2. Check if index needs regenerating
3. Try different search terms

### Results are incorrect

1. Regenerate index: `node build-search-index.js`
2. Clear browser cache
3. Check if page titles/headings have IDs

### Index generation fails

1. Ensure Node.js is installed
2. Check file permissions
3. Verify HTML files are valid
4. Check script output for specific errors

## Future Enhancements

Possible improvements:

- [ ] Add fuzzy matching for typos
- [ ] Add search filters (by category, date)
- [ ] Add keyboard navigation (arrow keys)
- [ ] Add search history
- [ ] Add "did you mean" suggestions
- [ ] Support for synonyms
- [ ] Multi-language support
- [ ] Search analytics

## Maintenance

### When to Regenerate Index

Run `node build-search-index.js` when:

- New pages are added
- Page titles change
- Content is updated
- Headings are modified
- Pages are moved/deleted

### Automation

Add to your build process:

```bash
# In package.json
{
  "scripts": {
    "build:search": "node docs/www/build-search-index.js"
  }
}
```

Or create a git pre-commit hook:

```bash
#!/bin/sh
# .git/hooks/pre-commit
cd docs/www && node build-search-index.js
git add search-index.json
```

## License

Same as Analysis Situs (3-clause BSD license)
