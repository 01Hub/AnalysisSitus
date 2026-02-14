#!/usr/bin/env node

/**
 * Batch add search functionality to documentation pages
 *
 * This script updates HTML pages to include:
 * 1. Search CSS and JS in <head>
 * 2. Search box in header navigation
 *
 * Usage: node add-search-to-pages.js
 */

const fs = require('fs');
const path = require('path');

// Pages to update (root level)
const ROOT_PAGES = [
  'featuresext.html',
  'faq.html',
  'get_started.html',
  'about.html',
  'acknowledgments.html',
  'contact_us.html',
  'donate.html',
  'license.html',
  'terminology.html',
  'references.html',
  'history.html'
];

// Pages in features/ directory
const FEATURE_PAGES_TO_UPDATE = 10; // Update first 10 as examples

const SEARCH_HEAD_BLOCK = `  <!-- [begin] Search -->
  <link rel="stylesheet" type="text/css" href="./css/search.css">
  <script src="./js/search.js"></script>
  <!-- [end] Search -->

`;

const SEARCH_HEAD_BLOCK_FEATURES = `  <!-- [begin] Search -->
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

function addSearchToPage(filePath, isFeaturePage = false) {
  try {
    let content = fs.readFileSync(filePath, 'utf-8');
    let modified = false;

    // Check if search is already added
    if (content.includes('search.css') || content.includes('id="search-input"')) {
      console.log(`⏭️  Skipped (already has search): ${path.basename(filePath)}`);
      return false;
    }

    // Add search CSS/JS to <head>
    const searchBlock = isFeaturePage ? SEARCH_HEAD_BLOCK_FEATURES : SEARCH_HEAD_BLOCK;

    // Try to add before Code highlight block
    if (content.includes('<!-- [begin] Code highlight -->')) {
      content = content.replace(
        '  <!-- [begin] Code highlight -->',
        searchBlock + '  <!-- [begin] Code highlight -->'
      );
      modified = true;
    } else if (content.includes('</head>')) {
      // Fallback: add before </head>
      content = content.replace('</head>', searchBlock + '</head>');
      modified = true;
    }

    // Add search box to header navigation
    // Look for the pattern: Contact us</a></td>\n</tr>\n</table>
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
      console.log(`✅ Updated: ${path.basename(filePath)}`);
      return true;
    } else {
      console.log(`⚠️  No changes: ${path.basename(filePath)}`);
      return false;
    }

  } catch (err) {
    console.error(`❌ Error processing ${filePath}: ${err.message}`);
    return false;
  }
}

// Main execution
console.log('🔍 Adding search to documentation pages...\n');

let updatedCount = 0;
let skippedCount = 0;

// Update root pages
console.log('📄 Updating root pages:');
for (const page of ROOT_PAGES) {
  const filePath = path.join(__dirname, page);
  if (fs.existsSync(filePath)) {
    if (addSearchToPage(filePath, false)) {
      updatedCount++;
    } else {
      skippedCount++;
    }
  }
}

// Update some feature pages
console.log('\n📁 Updating feature pages (first 10):');
const featuresDir = path.join(__dirname, 'features');
const featureFiles = fs.readdirSync(featuresDir)
  .filter(f => f.endsWith('.html'))
  .slice(0, FEATURE_PAGES_TO_UPDATE);

for (const file of featureFiles) {
  const filePath = path.join(featuresDir, file);
  if (addSearchToPage(filePath, true)) {
    updatedCount++;
  } else {
    skippedCount++;
  }
}

console.log('\n' + '='.repeat(50));
console.log(`✅ Updated: ${updatedCount} pages`);
console.log(`⏭️  Skipped: ${skippedCount} pages`);
console.log('='.repeat(50));

if (updatedCount > 0) {
  console.log('\n💡 Search functionality has been added to the selected pages!');
  console.log('📝 You can manually add it to remaining pages using the same pattern.');
}
