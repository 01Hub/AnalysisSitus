#!/usr/bin/env node

/**
 * Watch for HTML file changes and auto-rebuild search index
 *
 * Usage: node watch-and-rebuild.js
 */

const fs = require('fs');
const path = require('path');
const { exec } = require('child_process');

const WATCH_DIR = __dirname;
const DEBOUNCE_DELAY = 2000; // Wait 2 seconds after last change

let rebuildTimeout = null;
let isRebuilding = false;

function rebuildIndex() {
  if (isRebuilding) {
    console.log('⏳ Rebuild already in progress, skipping...');
    return;
  }

  isRebuilding = true;
  console.log('🔨 Rebuilding search index...');

  exec('node build-search-index.js', { cwd: __dirname }, (error, stdout, stderr) => {
    isRebuilding = false;

    if (error) {
      console.error('❌ Error rebuilding index:', error.message);
      return;
    }

    if (stderr) {
      console.error('⚠️  Warnings:', stderr);
    }

    console.log(stdout);
    console.log('✅ Index rebuilt successfully!');
    console.log('👀 Watching for changes...\n');
  });
}

function scheduleRebuild() {
  // Clear existing timeout
  if (rebuildTimeout) {
    clearTimeout(rebuildTimeout);
  }

  // Schedule rebuild after debounce delay
  rebuildTimeout = setTimeout(rebuildIndex, DEBOUNCE_DELAY);
  console.log('📝 Change detected, will rebuild in 2 seconds...');
}

function watchDirectory(dir, baseDir) {
  try {
    const files = fs.readdirSync(dir);

    for (const file of files) {
      const filePath = path.join(dir, file);
      const stat = fs.statSync(filePath);

      if (stat.isDirectory()) {
        // Skip certain directories
        if (['js', 'css', 'imgs', 'webfonts', 'vtkjs', 'active-data-pages', 'node_modules'].includes(file)) {
          continue;
        }
        watchDirectory(filePath, baseDir);
      } else if (file.endsWith('.html')) {
        // Watch HTML file for changes
        fs.watch(filePath, (eventType) => {
          if (eventType === 'change') {
            const relativePath = path.relative(baseDir, filePath);
            console.log(`📄 Modified: ${relativePath}`);
            scheduleRebuild();
          }
        });
      }
    }
  } catch (err) {
    console.error(`Error watching ${dir}:`, err.message);
  }
}

// Initial build
console.log('🚀 Starting watch mode...');
console.log('📂 Watching:', WATCH_DIR);
console.log('');

rebuildIndex();

// Watch for changes
watchDirectory(WATCH_DIR, WATCH_DIR);

console.log('');
console.log('Press Ctrl+C to stop watching');
