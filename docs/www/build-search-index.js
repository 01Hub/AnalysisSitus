#!/usr/bin/env node

/**
 * Build Search Index for Analysis Situs Documentation
 *
 * This script crawls all HTML files in the docs/www directory and creates
 * a searchable JSON index for client-side search functionality.
 *
 * Usage: node build-search-index.js
 */

const fs = require('fs');
const path = require('path');

// Simple HTML parser without external dependencies
function extractTextFromHTML(html) {
  // Remove script and style tags
  let text = html.replace(/<script\b[^<]*(?:(?!<\/script>)<[^<]*)*<\/script>/gi, '');
  text = text.replace(/<style\b[^<]*(?:(?!<\/style>)<[^<]*)*<\/style>/gi, '');

  // Remove HTML tags
  text = text.replace(/<[^>]+>/g, ' ');

  // Decode HTML entities
  text = text.replace(/&nbsp;/g, ' ');
  text = text.replace(/&lt;/g, '<');
  text = text.replace(/&gt;/g, '>');
  text = text.replace(/&amp;/g, '&');
  text = text.replace(/&quot;/g, '"');

  // Normalize whitespace
  text = text.replace(/\s+/g, ' ').trim();

  return text;
}

function extractTitle(html) {
  const match = html.match(/<title>([^<]+)<\/title>/i);
  return match ? match[1].replace('Analysis Situs: ', '').trim() : '';
}

function extractHeadings(html) {
  const headings = [];
  const h1Regex = /<h1[^>]*id="([^"]*)"[^>]*>([^<]+)<\/h1>/gi;
  const h2Regex = /<h2[^>]*id="([^"]*)"[^>]*>([^<]+)<\/h2>/gi;

  let match;
  while ((match = h1Regex.exec(html)) !== null) {
    headings.push({ id: match[1], text: match[2].trim(), level: 1 });
  }
  while ((match = h2Regex.exec(html)) !== null) {
    headings.push({ id: match[1], text: match[2].trim(), level: 2 });
  }

  return headings;
}

function extractContent(html) {
  // Extract content between <!-- [BEGIN] contents --> and <!-- [END] contents -->
  const contentMatch = html.match(/<!-- \[BEGIN\] contents -->(.*)<!-- \[END\] contents -->/s);
  if (contentMatch) {
    return extractTextFromHTML(contentMatch[1]);
  }
  return extractTextFromHTML(html);
}

function categorizeFile(filePath) {
  if (filePath.includes('features/features_')) {
    if (filePath.includes('features/features_ad-')) return 'Active Data';
    if (filePath.includes('features/features_asm-')) return 'Assembly';
    if (filePath.includes('features/features_interop-')) return 'Data Exchange';
    if (filePath.includes('features/features_build-')) return 'Build & Setup';
    return 'Features';
  }
  if (filePath.includes('featuresext/')) return 'Commercial Extensions';
  if (filePath.includes('index.html')) return 'Home';
  if (filePath.includes('faq.html')) return 'FAQ';
  if (filePath.includes('get_started.html')) return 'Getting Started';
  return 'General';
}

function crawlDirectory(dir, baseDir, index = []) {
  const files = fs.readdirSync(dir);

  for (const file of files) {
    const filePath = path.join(dir, file);
    const stat = fs.statSync(filePath);

    if (stat.isDirectory()) {
      // Skip certain directories
      if (['js', 'css', 'imgs', 'webfonts', 'vtkjs', 'active-data-pages'].includes(file)) {
        continue;
      }
      crawlDirectory(filePath, baseDir, index);
    } else if (file.endsWith('.html') && !file.startsWith('toc-demo') && !file.startsWith('commands')) {
      try {
        const html = fs.readFileSync(filePath, 'utf-8');
        const relativePath = path.relative(baseDir, filePath).replace(/\\/g, '/');

        const title = extractTitle(html);
        const headings = extractHeadings(html);
        const content = extractContent(html);
        const category = categorizeFile(relativePath);

        // Create excerpt (first 200 chars of content)
        const excerpt = content.substring(0, 200).trim() + '...';

        // Extract keywords from title and headings
        const keywords = [
          ...title.toLowerCase().split(/\s+/),
          ...headings.map(h => h.text.toLowerCase().split(/\s+/)).flat()
        ].filter(w => w.length > 3); // Filter short words

        const entry = {
          title,
          url: relativePath,
          category,
          excerpt,
          keywords: [...new Set(keywords)], // Remove duplicates
          headings: headings.map(h => ({ id: h.id, text: h.text, level: h.level })),
          content: content.substring(0, 1000) // Store first 1000 chars for searching
        };

        if (title) { // Only add pages with titles
          index.push(entry);
        }
      } catch (err) {
        console.error(`Error processing ${filePath}:`, err.message);
      }
    }
  }

  return index;
}

// Main execution
const docsDir = __dirname;
const index = crawlDirectory(docsDir, docsDir);

// Sort by category then title
index.sort((a, b) => {
  if (a.category !== b.category) {
    return a.category.localeCompare(b.category);
  }
  return a.title.localeCompare(b.title);
});

// Write index to file
const outputPath = path.join(docsDir, 'search-index.json');
const searchIndex = { pages: index, generated: new Date().toISOString() };
fs.writeFileSync(outputPath, JSON.stringify(searchIndex, null, 2));

console.log(`✅ Search index generated successfully!`);
console.log(`📄 Indexed ${index.length} pages`);
console.log(`💾 Saved to: ${outputPath}`);
console.log(`📦 File size: ${(fs.statSync(outputPath).size / 1024).toFixed(2)} KB`);
