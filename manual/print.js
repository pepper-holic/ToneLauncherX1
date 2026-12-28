// Prints manual.html as a PDF and reports what doesn't fit:  node print.js PAGE OUTPUT
const { pathToFileURL } = require('url');
const { openBrowser } = require('./browser');

const FOOTER_SPACE = 58;

// Pages have a fixed size, so what doesn't fit would be cut off
function findProblems(footerSpace) {
    const problems = [...document.images].filter((image) => !image.naturalWidth).map((image) => `missing ${image.src}`);
    document.querySelectorAll('.page').forEach((page, index) => {
        const limit = page.getBoundingClientRect().bottom - footerSpace;
        const parts = [...page.querySelectorAll(':scope > :not(footer):not(.info)')];
        const space = Math.round(limit - Math.max(...parts.map((part) => part.getBoundingClientRect().bottom)));
        const isWide = [...page.querySelectorAll('*:not(.tap)')].some((part) => part.clientWidth && part.scrollWidth > part.clientWidth + 2 && getComputedStyle(part).display !== 'inline');
        if (space < 0) problems.push(`page ${index + 1}: ${-space} px too long`);
        if (isWide) problems.push(`page ${index + 1}: too wide`);
    });
    return problems;
}

(async () => {
    const [source, output] = process.argv.slice(2);
    const browser = await openBrowser();
    const page = await browser.newPage();
    await page.goto(pathToFileURL(source).href);
    await page.evaluate(() => document.fonts.ready.then(() => true));
    const problems = await page.evaluate(findProblems, FOOTER_SPACE);
    await page.pdf({ path: output, preferCSSPageSize: true, printBackground: true, outline: true, tagged: true });
    await browser.close();
    console.log(problems.join('\n') || 'All pages fit');
    process.exitCode = problems.length ? 1 : 0;
})();
