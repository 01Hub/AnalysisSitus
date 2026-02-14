#!/usr/bin/env node

/**
 * Add search to featuresext pages
 */

const fs = require('fs');
const path = require('path');

const SEARCH_HEAD_BLOCK = `  <!-- [begin] Search -->
  <link rel="stylesheet" type="text/css" href="../css/search.css">
  <script src="../js/search.js"></script>
  <!-- [end] Search -->

`;

const SEARCH_BOX_HTML = `  <td class="header-menu" style="width: 400px; padding-right: 20px;">
    <div class="search-container">
      <input type="text" id="search-input" placeholder="Search documentation..." autocomplete="off" />
      <span class="search-icon"></span>
      <div id="search-results"></div>
    </div>
  </td>
`;

function addSearchToPage(filePath) {
  try {
    let content = fs.readFileSync(filePath, 'utf-8');

    // Skip if no header-menu (not a documentation page)
    if (!content.includes('header-menu')) {
      return 'not-applicable';
    }

    // Check if search is already added
    if (content.includes('search.css') || content.includes('id="search-input"')) {
      return 'skipped';
    }

    let modified = false;

    // Add search CSS/JS to <head>
    if (content.includes('<!-- [begin] Code highlight -->')) {
      content = content.replace(
        '  <!-- [begin] Code highlight -->',
        SEARCH_HEAD_BLOCK + '  <!-- [begin] Code highlight -->'
      );
      modified = true;
    } else if (content.includes('<!-- [begin] Pseudocode -->')) {
      content = content.replace(
        '  <!-- [begin] Pseudocode -->',
        SEARCH_HEAD_BLOCK + '  <!-- [begin] Pseudocode -->'
      );
      modified = true;
    } else if (content.includes('</head>')) {
      content = content.replace('</head>', SEARCH_HEAD_BLOCK + '</head>');
      modified = true;
    }

    // Add search box to header navigation
    const headerPattern = /(<td class="header-menu"><a href="[^"]*contact_us\.html">Contact us<\/a><\/td>)\s*<\/tr>\s*<\/table>/;

    if (headerPattern.test(content)) {
      content = content.replace(
        headerPattern,
        `$1\n${SEARCH_BOX_HTML}</tr>\n</table>`
      );
      modified = true;
    }

    if (modified) {
      fs.writeFileSync(filePath, content, 'utf-8');
      return 'updated';
    }

    return 'no-changes';

  } catch (err) {
    console.error(`Error: ${path.basename(filePath)}: ${err.message}`);
    return 'error';
  }
}

// Process featuresext directory
const dir = path.join(__dirname, 'featuresext');
const files = fs.readdirSync(dir).filter(f => f.endsWith('.html'));

let updated = 0;
let skipped = 0;
let notApplicable = 0;
let errors = 0;

console.log(`Processing ${files.length} extension pages...\n`);

files.forEach(file => {
  const result = addSearchToPage(path.join(dir, file));
  if (result === 'updated') {
    updated++;
    console.log(`✅ ${file}`);
  } else if (result === 'skipped') {
    skipped++;
  } else if (result === 'not-applicable') {
    notApplicable++;
  } else if (result === 'error') {
    errors++;
  }
});

console.log('\n' + '='.repeat(50));
console.log(`✅ Updated: ${updated}`);
console.log(`⏭️  Skipped: ${skipped} (already had search)`);
console.log(`➖ Not applicable: ${notApplicable} (no navigation)`);
console.log(`❌ Errors: ${errors}`);
console.log('='.repeat(50));
