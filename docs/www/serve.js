#!/usr/bin/env node

/**
 * Simple HTTP server for testing documentation locally
 *
 * Usage: node serve.js [port]
 * Default port: 8000
 */

const http = require('http');
const fs = require('fs');
const path = require('path');

const PORT = process.argv[2] || 8000;
const ROOT_DIR = __dirname;

const MIME_TYPES = {
  '.html': 'text/html',
  '.css': 'text/css',
  '.js': 'application/javascript',
  '.json': 'application/json',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
  '.gif': 'image/gif',
  '.svg': 'image/svg+xml',
  '.ico': 'image/x-icon',
};

const server = http.createServer((req, res) => {
  // Parse URL and remove query string
  let filePath = req.url.split('?')[0];

  // Default to index.html
  if (filePath === '/') {
    filePath = '/index.html';
  }

  // Security: prevent directory traversal
  filePath = path.normalize(filePath).replace(/^(\.\.[\/\\])+/, '');

  const fullPath = path.join(ROOT_DIR, filePath);
  const ext = path.extname(fullPath).toLowerCase();

  // Check if file exists
  fs.access(fullPath, fs.constants.F_OK, (err) => {
    if (err) {
      res.writeHead(404, { 'Content-Type': 'text/html' });
      res.end('<h1>404 Not Found</h1><p>The requested file was not found.</p>');
      console.log(`❌ 404: ${filePath}`);
      return;
    }

    // Read and serve file
    fs.readFile(fullPath, (err, data) => {
      if (err) {
        res.writeHead(500, { 'Content-Type': 'text/html' });
        res.end('<h1>500 Internal Server Error</h1>');
        console.error(`❌ Error reading ${filePath}:`, err);
        return;
      }

      const mimeType = MIME_TYPES[ext] || 'application/octet-stream';
      res.writeHead(200, {
        'Content-Type': mimeType,
        'Cache-Control': 'no-cache'  // Disable caching for development
      });
      res.end(data);
      console.log(`✅ ${req.method} ${filePath} (${mimeType})`);
    });
  });
});

server.listen(PORT, () => {
  console.log('\n' + '='.repeat(60));
  console.log('📚 Analysis Situs Documentation Server');
  console.log('='.repeat(60));
  console.log(`\n🌐 Server running at: http://localhost:${PORT}/`);
  console.log(`📂 Serving from: ${ROOT_DIR}`);
  console.log(`\n📖 Open in browser:`);
  console.log(`   http://localhost:${PORT}/index.html`);
  console.log(`   http://localhost:${PORT}/test-search.html`);
  console.log(`   http://localhost:${PORT}/search-demo.html`);
  console.log(`\n⏹  Press Ctrl+C to stop\n`);
});

server.on('error', (err) => {
  if (err.code === 'EADDRINUSE') {
    console.error(`\n❌ Port ${PORT} is already in use!`);
    console.error(`   Try a different port: node serve.js 8001\n`);
  } else {
    console.error('\n❌ Server error:', err);
  }
  process.exit(1);
});
