# Auto-Generated Table of Contents (TOC)

## Overview

The documentation now supports auto-generated, sticky table of contents panels styled like modern documentation sites (e.g., Ondsel blog):

✅ **Auto-generation** - Automatically builds TOC from H1, H2, H3 headings
✅ **Right sidebar layout** - Positioned on the right without overlapping content
✅ **Sticky positioning** - Follows you as you scroll
✅ **Active highlighting** - Shows which section you're currently reading
✅ **Smooth scrolling** - Click any link for smooth navigation
✅ **Nested structure** - Properly handles multi-level headings
✅ **Responsive** - Hides on mobile/tablet (<1024px) for optimal viewing

## How to Add TOC to a Page

### Step 1: Add the JavaScript

In the `<head>` section, add the TOC script (before other scripts):

```html
<!--
  Quick navigation script. Use a div with "toc-panel" class having a
  nested div with "toc" id to place the navigation panel.
 -->
<script src="../js/toc.js"></script>
```

### Step 2: Add the TOC Container

Right after `<div class="content-body">` and `<!-- [BEGIN] contents -->`, add:

```html
<div class="toc-panel"><div id="toc"></div></div>
```

### Step 3: Add IDs to Headings

Make sure all H1, H2, and H3 headings have unique `id` attributes:

```html
<h1 id="main-title">Main Title</h1>
<h2 id="section-one">Section One</h2>
<h3 id="subsection-a">Subsection A</h3>
```

**ID naming convention:**
- Use lowercase
- Use hyphens for spaces
- Keep it descriptive but short
- Example: `<h2 id="cpp-usage">C++ Usage</h2>`

## Example Pages

- **Demo**: `docs/www/toc-demo.html` - Full demonstration with examples
- **Real page**: `docs/www/features/features_aag.html` - Production example

## Files Modified

1. **`docs/www/js/toc.js`** - Completely rewritten with:
   - Proper nested list handling
   - Scroll-based active section highlighting
   - Smooth scrolling navigation
   - Automatic content wrapping for flexbox layout
   - No jQuery dependency (vanilla JS)

2. **`docs/www/css/situ-main-style.css`** - Major updates:
   - **Fixed positioning** - `.toc-panel` fixed to viewport right edge
   - **No content flow interference** - Main content uses full width
   - **Clean styling** - Minimal design with "On this page" header
   - **Active highlighting** - Blue accent for current section
   - **Responsive** - Hides TOC below 1400px
   - **Smooth scrolling** - Global smooth scroll behavior

3. **`docs/www/features/features_aag.html`** - Example implementation:
   - Added `toc.js` script
   - Added TOC panel container
   - Added IDs to all 12 headings

4. **`docs/www/toc-demo.html`** - Demo page showcasing all features

## Layout System

### Desktop (>1400px)
```
┌─────────────────────────────────────────────┐
│         Header / Navigation                 │
├─────────────────────────────────────────────┤
│                                   ┌────────┐│
│   Main Content (Full Width)      │  TOC   ││
│                                   │ Panel  ││
│   Article text flows normally... │ [Fixed]││
│                                   │        ││
│                                   └────────┘│
└─────────────────────────────────────────────┘
        TOC is fixed to viewport edge →
```

### Mobile/Tablet (<1400px)
```
┌─────────────────────────────────────┐
│         Header / Navigation         │
├─────────────────────────────────────┤
│                                     │
│        Main Content                 │
│        (Full Width)                 │
│                                     │
│        [TOC Hidden]                 │
│                                     │
└─────────────────────────────────────┘
```

## Features

### 1. Auto-Generation
The script automatically finds all H1, H2, H3 headings with IDs and builds a nested list.

### 2. Fixed Viewport Positioning
The TOC is positioned outside the content flow:
- Main content: uses full available width
- TOC panel: fixed to right edge of viewport (200px width)
- No overlap with content - positioned in the page margin

### 3. Active Highlighting
As you scroll, the TOC link for the current section is highlighted with:
- Blue color (#447790)
- Medium font weight (500)
- Left border accent

### 4. Smooth Scrolling
Clicking any TOC link smoothly scrolls to that section with a small offset from the top.

### 5. Smart Nesting
The script properly handles heading level jumps (e.g., H1 → H3) without breaking the structure.

### 6. Responsive Design
- **Desktop (>1024px)**: Two-column layout with TOC sidebar
- **Mobile/Tablet (<1024px)**: Single column, TOC hidden
- **Scrollable**: TOC scrolls independently if content exceeds viewport

### 7. Performance
- Debounced scroll events (50ms) for smooth performance
- Only processes headings once on page load
- Minimal DOM queries

## Browser Compatibility

- ✅ Chrome/Edge (modern)
- ✅ Firefox (modern)
- ✅ Safari (modern)
- ⚠️ IE11 requires polyfills

## Customization

### Change TOC Title
The title "On this page" is generated via CSS `::before`. Edit in `situ-main-style.css`:

```css
.toc-panel::before {
  content: "Your Custom Title";
}
```

### Change Which Headings to Include
Edit the selector in `toc.js`:

```javascript
const tocHtml = buildToc('.content-body', 'h1[id], h2[id]'); // Only H1 and H2
```

### Adjust Scroll Offset
Change the `yOffset` value in `toc.js`:

```javascript
const yOffset = -50; // More space from top
```

### Change Active Color
Edit `.active-toc-link` in `situ-main-style.css`:

```css
.toc-panel a.active-toc-link {
  color: #your-color;
  border-left-color: #your-color;
}
```

### Adjust TOC Width
Edit `.toc-panel` in `situ-main-style.css`:

```css
.toc-panel {
  flex: 0 0 320px; /* Change from 280px */
  width: 320px;
}
```

### Adjust Content Width
Edit `.content-main` in `situ-main-style.css`:

```css
.content-main {
  max-width: 900px; /* Change from 800px */
}
```

## Pages with TOC

Currently enabled on:
- ✅ `toc-demo.html` (demonstration)
- ✅ `features/features_aag.html` (example)
- ✅ `features/features_active-script.html`
- ✅ `features/features_ad-backward-compatibility.html`
- ✅ `features/features_ad-comparison-tobj.html`
- ✅ `features/features_ad-copy-paste.html`
- ✅ `features/features_ad-getting-started.html`

## Next Steps

To add TOC to remaining pages:

1. Identify pages with substantial content (3+ sections)
2. Add TOC script reference in `<head>`
3. Add `<div class="toc-panel"><div id="toc"></div></div>` after content-body opening
4. Add unique IDs to all H1, H2, H3 headings
5. Test the page locally - check:
   - TOC appears on right side
   - No content overlap
   - Active highlighting works
   - Smooth scrolling works
   - Mobile view hides TOC properly

## Troubleshooting

### TOC overlaps content
- Check that flexbox layout is applied (inspect `.content-body`)
- Ensure JavaScript wrapping function runs (check for `.content-main` wrapper)

### TOC doesn't appear
- Verify headings have `id` attributes
- Check browser console for JavaScript errors
- Ensure `toc.js` is loaded before page content

### Active highlighting doesn't work
- Check that headings are inside `.content-body`
- Verify scroll event listener is attached
- Ensure headings have unique IDs

### Layout broken on mobile
- Check media query at 1024px
- Verify TOC is hidden: `display: none`
- Ensure content-body reverts to block display
