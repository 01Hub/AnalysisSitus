#!/usr/bin/env node

/**
 * Align search panel to the right by updating the table cell styling
 */

const fs = require('fs');
const path = require('path');

const OLD_STYLE = 'style="width: 400px; padding-right: 20px;"';
const NEW_STYLE = 'style="width: 280px; padding-right: 10px; text-align: right;"';

function updateFile(filePath) {
  try {
    let content = fs.readFileSync(filePath, 'utf-8');

    if (content.includes(OLD_STYLE)) {
      content = content.replace(new RegExp(OLD_STYLE, 'g'), NEW_STYLE);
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
console.log('Search panel now aligned to the right');
