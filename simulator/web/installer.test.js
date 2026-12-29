// The install page with a fake board, needs Chrome and playwright:  node --test simulator/web/installer.test.js
const test = require('node:test');
const assert = require('node:assert');
const crypto = require('crypto');
const fs = require('fs');
const path = require('path');
const { openBrowser } = require('../../manual/browser');

const FOLDER = path.join(__dirname, '../../installer');
const ADDRESS = 'http://localhost/';
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css' };
const PARTS = { 'bootloader.bin': 0, 'app.bin': 0x10000 };
const hash = (name, data) => crypto.createHash(name).update(data).digest('hex');
const getData = name => Buffer.from(`contents of ${name}`);
const firmware = {
    version: '9.9.9',
    parts: Object.entries(PARTS).map(([name, offset]) => ({ path: name, offset, md5: hash('md5', getData(name)), sha256: hash('sha256', getData(name)) }))
};

// "board" replaces what the fake board answers
const FAKE_LIBRARY = `
    export class Transport { async disconnect() { window.isClosed = true; } }
    export class ESPLoader {
        chip = { CHIP_NAME: window.board.chip ?? 'ESP32-S3' };
        async main() { if (window.board.isSilent) throw new Error('Failed to connect'); }
        async detectFlashSize() { return window.board.size ?? '16MB'; }
        async writeFlash(options) {
            window.written = options.fileArray.map(file => [file.address, new TextDecoder().decode(file.data)]);
            window.isErased = options.eraseAll;
            window.isGuarded = window.onbeforeunload !== null;
            if (window.board.isUnplugged) throw new Error('The device has been lost.');
            options.fileArray.forEach((file, index) => options.reportProgress(index, 10, 10));
        }
        async flashMd5sum(address) { return window.board.md5 ?? ${JSON.stringify(Object.fromEntries(firmware.parts.map(part => [part.offset, part.md5])))}[address]; }
        async after() { throw new Error('no reset'); }
    }`;

let browser;
test.before(async () => { browser = await openBrowser(); });
test.after(() => browser.close());

async function open({ board = {}, locale = 'ko-KR', isDamaged = false, answersYes = true, query = '' } = {}) {
    const page = await (await browser.newContext({ locale })).newPage();
    await page.addInitScript(value => {
        window.board = value;
        Object.defineProperty(navigator, 'serial', { value: { requestPort: async () => {
            if (value.isCancelled) throw new DOMException('No port selected', 'NotFoundError');
            return {};
        } } });
    }, board);
    page.on('dialog', dialog => (answersYes ? dialog.accept() : dialog.dismiss()));
    await page.route('**/*', route => {
        const name = new URL(route.request().url()).pathname.slice(1) || 'index.html';
        if (name === 'firmware.json') return route.fulfill({ json: firmware });
        if (name === 'library.js') return route.fulfill({ contentType: TYPES['.js'], body: FAKE_LIBRARY });
        if (name in PARTS) return route.fulfill({ body: isDamaged ? Buffer.from('<html>') : getData(name) });
        const body = fs.readFileSync(path.join(FOLDER, name));
        return route.fulfill({
            contentType: TYPES[path.extname(name)] ?? 'image/x-icon',
            body: name === 'index.html' ? body.toString().replace(/"https:[^"]*bundle\.js"/, '"/library.js"') : body
        });
    });
    await page.goto(ADDRESS + query);
    await page.waitForSelector('button[data-erase=true]:enabled');
    return page;
}

async function press(page, isErasing) {
    await page.click(`[data-erase=${isErasing}]`);
    await page.waitForSelector('#message.is_good, #message.is_bad');
    return { text: await page.textContent('#message'), isGood: await page.locator('#message.is_good').count() === 1 };
}

test('a first install erases the board and writes all parts', async () => {
    const page = await open();
    const result = await press(page, true);
    assert.ok(result.isGood, result.text);
    assert.deepStrictEqual(await page.evaluate(() => window.written), firmware.parts.map(part => [part.offset, getData(part.path).toString()]));
    assert.ok(await page.evaluate(() => window.isErased && window.isClosed));
    assert.strictEqual(await page.locator('button[data-erase]:enabled').count(), 2);
});

test('an update erases nothing', async () => {
    const page = await open();
    assert.ok((await press(page, false)).isGood);
    assert.strictEqual(await page.evaluate(() => window.isErased), false);
});

test('nothing is written to a wrong board, or from a wrong file', async () => {
    const cases = [
        [{ board: { chip: 'ESP32-C3' } }, 'ESP32-S3'], [{ board: { size: '8MB' } }, '8MB'],
        [{ board: { isSilent: true } }, 'BOOT'], [{ isDamaged: true }, '펌웨어 파일']
    ];
    for (const [options, expected] of cases) {
        const page = await open(options);
        const result = await press(page, true);
        assert.ok(!result.isGood && result.text.includes(expected), result.text);
        assert.strictEqual(await page.evaluate(() => window.written), undefined);
    }
});

test('wrong contents on the board are found', async () => {
    assert.ok(!(await press(await open({ board: { md5: 'x' } }), false)).isGood);
});

test('closing the page is only questioned while it writes, and pulling the cable can be tried again', async () => {
    const page = await open({ board: { isUnplugged: true } });
    assert.strictEqual((await press(page, false)).isGood, false);
    assert.deepStrictEqual(await page.evaluate(() => [window.isGuarded, window.onbeforeunload, window.isClosed]), [true, null, true]);
    await page.evaluate(() => { window.board = {}; });
    assert.ok((await press(page, false)).text.length > 0);
    await page.waitForSelector('#message.is_good');
});

test('saying no, or choosing no board, changes nothing', async () => {
    for (const options of [{ answersYes: false }, { board: { isCancelled: true } }]) {
        const page = await open(options);
        await page.click('[data-erase=true]');
        await page.waitForSelector('button[data-erase=true]:enabled');
        assert.strictEqual(await page.evaluate(() => window.written), undefined);
        assert.ok(await page.locator('#work').isHidden());
    }
});

test('a link can choose the language, the button still wins after that', async () => {
    const page = await open({ locale: 'ko-KR', query: '?lang=en' });
    assert.ok(await page.getByText('Before you start').isVisible());
    await page.click('#language');
    await page.reload();
    assert.ok(await page.getByText('준비').isVisible());
    const other = await open({ locale: 'en-US', query: '?lang=constructor' });
    assert.ok(await other.getByText('Before you start').isVisible());
    assert.ok(await other.getByText('준비').isHidden());
});

test('the page speaks the language of the browser, and can be switched', async () => {
    const page = await open({ locale: 'en-US' });
    assert.ok(await page.getByText('Before you start').isVisible());
    assert.ok(await page.getByText('준비').isHidden());
    assert.match((await press(page, false)).text, /^Done/);
    await page.click('#language');
    assert.ok(await page.getByText('준비').isVisible());
    await page.reload();
    assert.ok(await page.getByText('준비').isVisible());
});
