// The English page, needs Chrome and playwright:  node --test simulator/web/language.test.js
const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const path = require('path');
const { openBrowser } = require('../../manual/browser');

const WEB = path.join(__dirname, '../../source/main/web');
const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.css': 'text/css' };
const HANGUL = /[가-힣]/;
const read = name => fs.readFileSync(path.join(WEB, name), 'utf8');

let browser;
test.before(async () => { browser = await openBrowser(); });
test.after(() => browser.close());

async function open(locale) {
    const page = await (await browser.newContext({ locale })).newPage();
    await page.route('**/*', route => {
        const name = new URL(route.request().url()).pathname.slice(1) || 'index.html';
        if (name === 'update') return route.fulfill({ json: { version: '1.0.0', board: 'x', max_size: 1 } });
        const file = path.join(name === 'fake_ws.js' ? __dirname : WEB, name);
        const body = fs.readFileSync(file);
        return route.fulfill({
            contentType: TYPES[path.extname(name)] ?? 'image/x-icon',
            body: name === 'index.html' ? body.toString().replace('<script src="backup.js"', '<script src="fake_ws.js"></script><script src="backup.js"') : body
        });
    });
    await page.goto('http://localhost/');
    await page.waitForSelector('#status.is_good');
    await page.waitForSelector('#preset_order li', { state: 'attached' });
    return page;
}

test('every Korean text has an English one', async () => {
    const english = await (await open('en-US')).evaluate(() => Object.keys(ENGLISH));
    const inScripts = ['script.js', 'presets.js', 'setlists.js', 'tones.js', 'events.js', 'footswitch.js', 'backup.js', 'update.js']
        .flatMap(name => [...read(name).replace(/^\s*\/\/.*$/gm, '').matchAll(/'((?:[^'\\\n]|\\.)*)'/g)].map(match => match[1].replace(/\\n/g, '\n')));
    const inFirmware = [...fs.readFileSync(path.join(WEB, '../firmware_update.c'), 'utf8').matchAll(/"([^"\n]*)"/g)].map(match => match[1]);
    const inPage = [...read('index.html').matchAll(/>([^<>]+)<|placeholder="([^"]+)"|, '([^']+)'\)/g)].map(match => (match[1] ?? match[2] ?? match[3]).trim());
    const missing = [...inScripts, ...inFirmware, ...inPage].filter(text => HANGUL.test(text) && !english.includes(text));
    assert.deepStrictEqual(missing, []);
});

test('nothing Korean is left on the English page', async () => {
    const page = await open('en-US');
    const left = await page.evaluate(() => {
        document.getElementById('language').remove();
        const labels = [...document.querySelectorAll('[aria-label], [placeholder]')].map(element => element.ariaLabel ?? element.placeholder);
        const walker = document.createTreeWalker(document.documentElement, NodeFilter.SHOW_TEXT);
        while (walker.nextNode()) labels.push(walker.currentNode.data);
        return labels;
    });
    assert.deepStrictEqual(left.filter(text => HANGUL.test(text)), []);
});

test('questions are English, and the button changes the language for good', async () => {
    const page = await open('en-US');
    let question = '';
    page.on('dialog', dialog => { question = dialog.message(); dialog.dismiss(); });
    await page.click('nav a[href="#backup"]');
    await page.click('.danger');
    assert.match(question, /^Reset all settings\?[\s\S]*TonexConfig/);
    assert.ok(!HANGUL.test(question));
    await page.click('#language');
    await page.waitForSelector('text=연결됨');
    await page.reload();
    await page.waitForSelector('text=연결됨');
});

test('no page is wider than a phone in either language', async () => {
    for (const locale of ['ko-KR', 'en-US']) {
        const page = await open(locale);
        await page.setViewportSize({ width: 360, height: 700 });
        for (const link of await page.locator('nav a').all()) {
            await link.click();
            const width = await page.evaluate(() => document.documentElement.scrollWidth);
            assert.ok(width <= 360, `${locale} ${await link.textContent()}: ${width}`);
        }
        await page.context().close();
    }
});
