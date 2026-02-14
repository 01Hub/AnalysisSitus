#!/usr/bin/env node

/**
 * Update search placeholder text to be shorter
 */

const fs = require('fs');
const path = require('path');

const OLD_PLACEHOLDER = 'placeholder="Search documentation..."';
const NEW_PLACEHOLDER = 'placeholder="Search..."';

function updateFile(filePath) {
  try {
    let content = fs.readFileSync(filePath, 'utf-8');

    if (content.includes(OLD_PLACEHOLDER)) {
      content = content.replace(new RegExp(OLD_PLACEHOLDER, 'g'), NEW_PLACEHOLDER);
      fs.writeFileSync(filePath, content, 'utf-8');
      return true;
    }
    return false;
  } catch (err) {
    console.error(`Error: ${path.basename(filePath)}: ${err.message}`);
    return false;
  }
}

// Find and update all HTML files
const dirs = [
  __dirname,
  path.join(__dirname, 'features'),
  path.join(__dirname, 'featuresext')
];

let updated = 0;

dirs.forEach(dir => {
  if (!fs.existsSync(dir)) return;

  const files = fs.readdirSync(dir).filter(f => f.endsWith('.html'));
  files.forEach(file => {
    const filePath = path.join(dir, file);
    if (updateFile(filePath)) {
      updated++;
      console.log(`✅ ${path.relative(__dirname, filePath)}`);
    }
  });
});

console.log(`\n✅ Updated ${updated} files`);
console.log('Changed: "Search documentation..." → "Search..."');
