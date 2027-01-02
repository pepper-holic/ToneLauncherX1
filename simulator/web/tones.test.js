// The tone file and the setlist page, needs Chrome and playwright:  node --test simulator/web/tones.test.js
const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const path = require('path');
const { openBrowser } = require('../../manual/browser');

const WEB = path.join(__dirname, '../../source/main/web');
const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.css': 'text/css' };
let browser;

test.before(async () => { browser = await openBrowser(); });
test.after(() => browser.close());

async function open(hash) {
    const page = await (await browser.newContext({ locale: 'ko-KR' })).newPage();
    page.on('dialog', dialog => dialog.accept());
    await page.route('**/*', route => {
        const name = new URL(route.request().url()).pathname.slice(1) || 'index.html';
        if (name === 'update') return route.fulfill({ json: { version: '1.0.0', board: 'x', max_size: 1 } });
        const body = fs.readFileSync(path.join(name === 'fake_ws.js' ? __dirname : WEB, name));
        return route.fulfill({
            contentType: TYPES[path.extname(name)] ?? 'image/x-icon',
            body: name === 'index.html' ? body.toString().replace('<script src="backup.js"', '<script src="fake_ws.js"></script><script src="backup.js"') : body
        });
    });
    await page.goto(`http://localhost/#${hash}`);
    await page.waitForSelector('#status.is_good');
    await page.waitForSelector('#setlist_songs .song', { state: 'attached' });
    return page;
}

const getSent = (page, command) => page.evaluate(command => window.simSent.filter(({ CMD }) => CMD === command), command);

test('tones are saved in a file that can be loaded again', async () => {
    const page = await open('backup');
    const [download] = await Promise.all([page.waitForEvent('download'), page.evaluate(() => saveToneFile())]);
    const text = fs.readFileSync(await download.path(), 'utf8');
    const file = JSON.parse(text);
    assert.strictEqual(file.presets.length, 20);
    assert.deepStrictEqual(file.presets[3].scenes.map(scene => scene.length), [100, 0, 0]);

    const load = body => page.setInputFiles('#tone_file', { name: 'tones.json', mimeType: 'application/json', buffer: Buffer.from(body) });
    await load(text);
    await page.waitForFunction(() => window.simSent.some(({ CMD }) => CMD === 'SAVETONES'));
    const sent = await getSent(page, 'SETTONES');
    assert.deepStrictEqual(sent.map(({ PRESET }) => PRESET), Array.from({ length: 20 }, (_, i) => i));
    assert.deepStrictEqual(sent[3].TONE, file.presets[3].tone);

    file.presets[19].tone[5] = null;
    for (const bad of ['{', 'null', '{}', JSON.stringify(file)]) {
        await page.evaluate(() => document.getElementById('toast').classList.remove('show'));
        await load(bad);
        await page.waitForSelector('#toast.show');
    }
    assert.strictEqual((await getSent(page, 'SETTONES')).length, 20);
});

test('a tone that the controller refuses ends the restore', async () => {
    const page = await open('backup');
    const isSaved = await page.evaluate(async () => {
        const send = websocket.send.bind(websocket);
        websocket.send = text => (text.includes('"SETTONES"') ? websocket.onmessage({ data: '{"CMD":"SETTONES","OK":0}' }) : send(text));
        await sendToneFile({ presets: [{ name: 'a', tone: [1], scenes: [[], [], []] }] }).catch(() => {});
        return window.simSent.some(({ CMD }) => CMD === 'SAVETONES');
    });
    assert.strictEqual(isSaved, false);
});

test('tones that the controller could not store are not called restored', async () => {
    const page = await open('backup');
    const problem = await page.evaluate(async () => {
        window.simStoreResult = 2;
        return sendToneFile({ presets: [{ name: 'a', tone: [1], scenes: [[], [], []] }] }).then(() => '', error => error.message);
    });
    assert.strictEqual(problem, '컨트롤러 저장 실패');
});

test('titles, scenes, boosts and tempos are sent for the chosen setlist', async () => {
    const page = await open('setlist');
    const second = page.locator('.song').nth(1);
    await second.locator('input[type=text]').fill(' 앙코르 ');
    await second.getByLabel('Scene').selectOption('2');
    await second.getByLabel('Boost').selectOption('1');
    await second.locator('input[type=number]').fill('20');
    await page.click('#setlist .main');
    assert.strictEqual((await getSent(page, 'SETSETLIST')).length, 0);
    await second.locator('input[type=number]').fill('77');
    await page.click('#setlist .main');
    await page.waitForFunction(() => document.getElementById('toast').textContent === '세트리스트 저장 완료');
    const [message] = await getSent(page, 'SETSETLIST');
    assert.strictEqual(message.LIST, 0);
    assert.deepStrictEqual(message.SONGS[1], { PRESET: 0, SCENE: 2, BPM: 77, BOOST: 1, TITLE: '앙코르' });
    assert.strictEqual(message.SONGS.length, 3);
});

test('songs that were added on the LCD meanwhile are not lost without asking', async () => {
    const page = await open('setlist');
    const questions = [];
    page.removeAllListeners('dialog');
    page.on('dialog', dialog => {
        questions.push(dialog.message());
        return dialog.dismiss();
    });
    await page.evaluate(() => {
        const [first, ...others] = window.simSetlists;
        window.simSetlists = [{ ...first, SONGS: [...first.SONGS, { PRESET: 6, SCENE: 0, BPM: 0, BOOST: 0, TITLE: '' }] }, ...others];
    });
    await page.locator('.song input[type=text]').first().fill('Typed');
    await page.click('#setlist .main');
    await page.waitForFunction(() => document.querySelectorAll('.song').length === 4);
    assert.strictEqual(questions.length, 1);
    assert.strictEqual((await getSent(page, 'SETSETLIST')).length, 0);
});

test('a setlist that the controller refuses is not called saved', async () => {
    const page = await open('setlist');
    await page.evaluate(() => {
        const send = websocket.send.bind(websocket);
        websocket.send = text => (text.includes('"SETSETLIST"') ? undefined : send(text));
    });
    await page.locator('.song input[type=text]').first().fill('Typed');
    await page.click('#setlist .main');
    await page.waitForFunction(() => document.getElementById('toast').textContent === '세트리스트 저장 실패');
    assert.strictEqual(await page.locator('.song input[type=text]').first().inputValue(), 'Typed');
});
