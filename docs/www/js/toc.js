/**
 * Auto-generate Table of Contents from page headings
 * Includes scroll highlighting and smooth scrolling
 */

function buildToc(containerSelector = 'body', headingSelector = 'h1, h2, h3') {
  const container = document.querySelector(containerSelector);
  if (!container) return '';

  const headings = container.querySelectorAll(headingSelector);
  if (headings.length === 0) return '';

  let html = '';
  let stack = []; // Track nesting levels
  let lastLevel = 0;

  headings.forEach((heading, index) => {
    // Ensure heading has an ID for linking
    if (!heading.id) {
      heading.id = `toc-${heading.tagName.toLowerCase()}-${index}`;
    }

    const level = parseInt(heading.tagName.substring(1));
    const text = heading.textContent;

    // Handle level changes
    if (level > lastLevel) {
      // Opening deeper levels
      for (let i = lastLevel; i < level; i++) {
        html += "<ul class='ul-toc'>";
        stack.push(i + 1);
      }
    } else if (level < lastLevel) {
      // Closing back to shallower level
      while (stack.length > 0 && stack[stack.length - 1] > level) {
        html += "</ul>";
        stack.pop();
      }
    }

    // Add the list item with data-heading attribute for scroll tracking
    html += `<li><a href="#${heading.id}" data-heading="${heading.id}">${text}</a></li>`;
    lastLevel = level;
  });

  // Close any remaining open lists
  while (stack.length > 0) {
    html += "</ul>";
    stack.pop();
  }

  return html;
}

/**
 * Highlight active section based on scroll position
 */
function highlightActiveSection() {
  const headings = document.querySelectorAll('.content-body h1[id], .content-body h2[id], .content-body h3[id]');
  const tocLinks = document.querySelectorAll('.toc-panel a[data-heading]');

  if (headings.length === 0 || tocLinks.length === 0) return;

  // Find the current section (last heading above viewport center)
  const scrollPosition = window.scrollY + window.innerHeight * 0.2; // 20% from top
  let currentHeading = null;

  headings.forEach(heading => {
    if (heading.offsetTop <= scrollPosition) {
      currentHeading = heading;
    }
  });

  // Remove all active classes
  tocLinks.forEach(link => link.classList.remove('active-toc-link'));

  // Add active class to current section
  if (currentHeading) {
    const activeLink = document.querySelector(`.toc-panel a[data-heading="${currentHeading.id}"]`);
    if (activeLink) {
      activeLink.classList.add('active-toc-link');
    }
  }
}

/**
 * Add smooth scrolling to TOC links
 */
function enableSmoothScrolling() {
  const tocLinks = document.querySelectorAll('.toc-panel a[href^="#"]');

  tocLinks.forEach(link => {
    link.addEventListener('click', function(e) {
      e.preventDefault();
      const targetId = this.getAttribute('href').substring(1);
      const targetElement = document.getElementById(targetId);

      if (targetElement) {
        const yOffset = -20; // offset from top
        const y = targetElement.getBoundingClientRect().top + window.pageYOffset + yOffset;

        window.scrollTo({
          top: y,
          behavior: 'smooth'
        });

        // Update URL without jumping
        history.pushState(null, null, `#${targetId}`);
      }
    });
  });
}

/**
 * Initialize TOC on page load
 */
document.addEventListener('DOMContentLoaded', () => {
  const tocContainer = document.getElementById('toc');

  if (!tocContainer) {
    return; // No TOC container on this page
  }

  // Build and insert TOC
  const tocHtml = buildToc('.content-body', 'h1[id], h2[id], h3[id]');

  if (tocHtml) {
    tocContainer.innerHTML = tocHtml;

    // Enable smooth scrolling
    enableSmoothScrolling();

    // Enable scroll-based highlighting
    let scrollTimeout;
    window.addEventListener('scroll', () => {
      // Debounce for performance
      clearTimeout(scrollTimeout);
      scrollTimeout = setTimeout(highlightActiveSection, 50);
    });

    // Initial highlight
    highlightActiveSection();
  } else {
    // Hide TOC panel if no headings found
    const tocPanel = tocContainer.closest('.toc-panel');
    if (tocPanel) {
      tocPanel.style.display = 'none';
    }
  }
});

/**
 * Handle back/forward navigation
 */
window.addEventListener('hashchange', () => {
  highlightActiveSection();
});
