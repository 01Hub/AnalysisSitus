/**
 * Client-side search for Analysis Situs Documentation
 * Loads search-index.json and provides instant search results
 */

let searchIndex = null;
let searchResults = [];

/**
 * Determine the correct path to search-index.json based on current page location
 */
function getSearchIndexPath() {
  // Get the current page's directory depth
  const currentPath = window.location.pathname;

  // Remove leading slash and split by /
  const pathParts = currentPath.replace(/^\//, '').split('/');

  // If we're at root level (e.g., /index.html or /www/index.html)
  // we need to check the last few parts
  const isInSubdirectory = pathParts.length > 1 &&
    (currentPath.includes('/features/') ||
     currentPath.includes('/featuresext/') ||
     currentPath.includes('/stories/'));

  if (isInSubdirectory) {
    return '../search-index.json';
  }

  // Otherwise, index is in same directory
  return './search-index.json';
}

/**
 * Adjust URL from search result to be relative to current page
 */
function adjustResultUrl(indexUrl) {
  // URLs in the index are relative to the root (e.g., "features/features_aag.html", "index.html")
  // We need to adjust them based on where the current page is located

  const currentPath = window.location.pathname;
  const isInSubdirectory = currentPath.includes('/features/') ||
                          currentPath.includes('/featuresext/') ||
                          currentPath.includes('/stories/');

  if (isInSubdirectory) {
    // We're in a subdirectory, need to adjust the URL
    // If the URL is in the same subdirectory, use just the filename
    // Otherwise, prepend ../

    const currentDir = currentPath.includes('/features/') ? 'features/' :
                       currentPath.includes('/featuresext/') ? 'featuresext/' :
                       'stories/';

    if (indexUrl.startsWith(currentDir)) {
      // Same directory - just use the filename
      return indexUrl.substring(currentDir.length);
    } else {
      // Different directory - prepend ../
      return '../' + indexUrl;
    }
  }

  // We're at root level, use the URL as-is (but make it explicitly relative)
  return './' + indexUrl;
}

/**
 * Load the search index
 */
async function loadSearchIndex() {
  if (searchIndex) return searchIndex;

  try {
    const indexPath = getSearchIndexPath();
    const response = await fetch(indexPath);
    const data = await response.json();
    searchIndex = data.pages;
    console.log(`✅ Search index loaded: ${searchIndex.length} pages`);
    return searchIndex;
  } catch (error) {
    console.error('Failed to load search index:', error);
    console.error('Tried path:', getSearchIndexPath());
    return [];
  }
}

/**
 * Normalize text for searching (lowercase, remove special chars)
 */
function normalizeText(text) {
  return text.toLowerCase()
    .replace(/[^\w\s-]/g, ' ')
    .replace(/\s+/g, ' ')
    .trim();
}

/**
 * Calculate relevance score for a page
 */
function calculateScore(page, query) {
  const normalizedQuery = normalizeText(query);
  const queryWords = normalizedQuery.split(' ').filter(w => w.length > 2);

  if (queryWords.length === 0) return 0;

  let score = 0;
  const normalizedTitle = normalizeText(page.title);
  const normalizedContent = normalizeText(page.content);
  const normalizedExcerpt = normalizeText(page.excerpt);

  queryWords.forEach(word => {
    // Exact title match (highest priority)
    if (normalizedTitle === normalizedQuery) {
      score += 100;
    }
    // Title contains word
    if (normalizedTitle.includes(word)) {
      score += 50;
    }
    // Heading contains word
    if (page.headings.some(h => normalizeText(h.text).includes(word))) {
      score += 30;
    }
    // Keyword match
    if (page.keywords.some(k => k.toLowerCase().includes(word))) {
      score += 20;
    }
    // Content contains word
    if (normalizedContent.includes(word)) {
      score += 10;
    }
    // Category match
    if (normalizeText(page.category).includes(word)) {
      score += 15;
    }
  });

  return score;
}

/**
 * Search the index
 */
function performSearch(query) {
  if (!searchIndex || !query || query.trim().length < 2) {
    return [];
  }

  const results = searchIndex
    .map(page => ({
      ...page,
      score: calculateScore(page, query)
    }))
    .filter(page => page.score > 0)
    .sort((a, b) => b.score - a.score)
    .slice(0, 10); // Return top 10 results

  return results;
}

/**
 * Highlight query terms in text
 */
function highlightText(text, query) {
  const words = normalizeText(query).split(' ').filter(w => w.length > 2);
  let highlighted = text;

  words.forEach(word => {
    const regex = new RegExp(`(${word})`, 'gi');
    highlighted = highlighted.replace(regex, '<mark>$1</mark>');
  });

  return highlighted;
}

/**
 * Render search results
 */
function renderSearchResults(results, query) {
  const resultsContainer = document.getElementById('search-results');

  if (!resultsContainer) return;

  if (results.length === 0) {
    resultsContainer.innerHTML = `
      <div class="search-no-results">
        <p>No results found for "<strong>${escapeHtml(query)}</strong>"</p>
        <p class="search-hint">Try different keywords or check spelling</p>
      </div>
    `;
    resultsContainer.style.display = 'block';
    return;
  }

  const html = results.map(result => {
    // Determine category type for styling
    const isCommercial = result.category === 'Commercial Extensions';
    const isOpenSource = ['Features', 'Active Data', 'Assembly', 'Data Exchange', 'Build & Setup'].includes(result.category);
    const categoryClass = isCommercial ? 'commercial' : (isOpenSource ? 'open-source' : '');

    // Adjust URL to be relative to current page
    const adjustedUrl = adjustResultUrl(result.url);

    return `
    <div class="search-result-item">
      <div class="search-result-category ${categoryClass}">${escapeHtml(result.category)}</div>
      <a href="${escapeHtml(adjustedUrl)}" class="search-result-title">
        ${highlightText(escapeHtml(result.title), query)}
      </a>
      <p class="search-result-excerpt">
        ${highlightText(escapeHtml(result.excerpt), query)}
      </p>
      ${result.headings.length > 0 ? `
        <div class="search-result-sections">
          ${result.headings.slice(0, 3).map(h =>
            `<a href="${escapeHtml(adjustedUrl)}#${escapeHtml(h.id)}" class="search-result-section">
              ${highlightText(escapeHtml(h.text), query)}
            </a>`
          ).join('')}
        </div>
      ` : ''}
    </div>
  `;
  }).join('');

  resultsContainer.innerHTML = html;
  resultsContainer.style.display = 'block';
}

/**
 * Escape HTML to prevent XSS
 */
function escapeHtml(text) {
  const div = document.createElement('div');
  div.textContent = text;
  return div.innerHTML;
}

/**
 * Initialize search functionality
 */
async function initSearch() {
  const searchInput = document.getElementById('search-input');
  const searchResults = document.getElementById('search-results');

  if (!searchInput || !searchResults) return;

  // Load the search index
  await loadSearchIndex();

  let searchTimeout;

  // Handle search input
  searchInput.addEventListener('input', (e) => {
    const query = e.target.value.trim();

    // Clear previous timeout
    clearTimeout(searchTimeout);

    // Hide results if query is too short
    if (query.length < 2) {
      searchResults.style.display = 'none';
      return;
    }

    // Debounce search (wait 300ms after user stops typing)
    searchTimeout = setTimeout(() => {
      const results = performSearch(query);
      renderSearchResults(results, query);
    }, 300);
  });

  // Handle focus - show results if there's a query
  searchInput.addEventListener('focus', () => {
    if (searchInput.value.trim().length >= 2) {
      searchResults.style.display = 'block';
    }
  });

  // Close results when clicking outside
  document.addEventListener('click', (e) => {
    if (!searchInput.contains(e.target) && !searchResults.contains(e.target)) {
      searchResults.style.display = 'none';
    }
  });

  // Handle keyboard navigation (Escape to close)
  searchInput.addEventListener('keydown', (e) => {
    if (e.key === 'Escape') {
      searchResults.style.display = 'none';
      searchInput.blur();
    }
  });
}

// Initialize when DOM is ready
if (document.readyState === 'loading') {
  document.addEventListener('DOMContentLoaded', initSearch);
} else {
  initSearch();
}

// Expose functions for debugging
if (typeof window !== 'undefined') {
  window.getSearchIndexPath = getSearchIndexPath;
  window.loadSearchIndex = loadSearchIndex;
}
