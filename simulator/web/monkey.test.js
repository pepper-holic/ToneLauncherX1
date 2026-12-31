// The settings page with an impatient visitor and a bad connection, needs Chrome and playwright:  node --test simulator/web/monkey.test.js
const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');
const { openBrowser } = require('../../manual/browser');

const WEB = path.join(__dirname, '../../source/main/web');
const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.css': 'text/css' };
const ACTIONS = 1500;
const MUTATIONS = 20000;
const WEIRD = [null, undefined, -1, 1e99, 0.5, NaN, '', '<b>', '가', [], {}, true, [null], '9'.repeat(500)];
const range = (count, value) => Array.from({ length: count }, (_, i) => value(i));

function createRandom(seed) {
    let state = seed;
    return limit => {
        state = (Math.imul(state, 1103515245) + 12345) >>> 0;
        return (state >>> 16) % limit;
    };
}

async function open(browser) {
    const page = await (await browser.newContext({ locale: 'ko-KR' })).newPage();
    const errors = [];
    page.on('pageerror', error => errors.push(error.message));
    await page.addInitScript(() => { window.confirm = () => true; });
    await page.route('**/*', route => {
        const name = new URL(route.request().url()).pathname.slice(1) || 'index.html';
        if (name === 'update') return route.fulfill({ json: { version: '1.0.0', board: 'x', max_size: 1 } });
        const body = fs.readFileSync(path.join(name === 'fake_ws.js' ? __dirname : WEB, name));
        return route.fulfill({
            contentType: TYPES[path.extname(name)] ?? 'image/x-icon',
            body: name === 'index.html' ? body.toString().replace('<script src="backup.js"', '<script src="fake_ws.js"></script><script src="backup.js"') : body
        });
    });
    await page.goto('http://localhost/');
    await page.waitForSelector('#preset_order li', { state: 'attached' });
    return { page, errors };
}

// clicks, types and loses the connection at random, inside the page as that is much faster
async function misbehave(page, seed, actions) {
    return page.evaluate(async ([seed, actions, texts]) => {
        let state = seed;
        const random = limit => {
            state = (Math.imul(state, 1103515245) + 12345) >>> 0;
            return (state >>> 16) % limit;
        };
        // connected again soon, or most clicks would meet a page that refuses everything
        const setTimer = window.setTimeout;
        window.setTimeout = (callback, delay) => setTimer(callback, delay === RETRY_MS ? delay / 40 : delay);
        for (let i = 0; i < actions; i++) {
            // the PC map alone has 128 lists, so half of the time it is something else
            const kinds = random(2) === 0 ? 'nav a, button, select, input:not([type=file])' : 'main button, #wifi input';
            const controls = [...document.querySelectorAll(kinds)].filter(control => control.id !== 'language');
            const control = controls[random(controls.length)];
            if (control.tagName === 'SELECT') {
                control.selectedIndex = random(control.options.length);
                control.dispatchEvent(new Event('change', { bubbles: true }));
            } else if (control.type === 'text' || control.type === 'password' || control.type === 'number' || control.type === 'range') {
                control.value = control.type === 'number' ? random(100000) - 50000 : texts[random(texts.length)];
                control.dispatchEvent(new Event('input', { bubbles: true }));
            } else {
                control.click();
            }
            if (random(60) === 0) {
                websocket.onclose();
            }
            if (random(15) === 0) {
                await new Promise(resolve => setTimeout(resolve, random(40)));
            }
        }
        return window.simSent;
    }, [seed, actions, ['', 'tonex', '가나다라마바사아자차카', '<img src=x onerror=alert(1)>', '"\\', '🎸'.repeat(12), 'x'.repeat(200)]]);
}

function checkMessage(message) {
    const bytes = text => Buffer.byteLength(text);
    const isIndexes = (list, length, limit) => list.length === length && list.every(value => Number.isInteger(value) && value >= 0 && value < limit);
    if (message.CMD === 'SETCONFIG') {
        Object.entries(message).filter(([, value]) => typeof value !== 'string').forEach(([key, value]) =>
            assert.ok(Number.isInteger(value) && value >= 0 && value <= 255, `${key}: ${value}`));
        assert.ok(bytes(message.BT_CUST_NAME) <= 24 && bytes(message.BT_PERIPH_NAME) <= 24);
    } else if (message.CMD === 'SETWIFI') {
        assert.ok(bytes(message.WIFI_SSID) >= 1 && bytes(message.WIFI_SSID) <= 32 && bytes(message.WIFI_PW) <= 63);
        assert.match(message.MDNS_NAME, /^[a-z\d-]{1,31}$/i);
    } else if (message.CMD === 'SETPRESETORDER') {
        assert.ok(isIndexes(message.PRESET_ORDER, 20, 20) && new Set(message.PRESET_ORDER).size === 20);
    } else if (message.CMD === 'SETPCMAP') {
        assert.ok(isIndexes(message.MAP.map(value => (value >= 200 && value < 214 ? 0 : value)), 128, 20));
    } else if (message.CMD === 'SETSETLIST') {
        assert.ok(message.LIST >= 0 && message.LIST < 4 && bytes(message.NAME) <= 42 && message.SONGS.length <= 30);
        message.SONGS.forEach(({ PRESET, SCENE, BPM, TITLE }) =>
            assert.ok(PRESET < 20 && SCENE >= 0 && SCENE <= 3 && (BPM === 0 || (BPM >= 40 && BPM <= 240)) && bytes(TITLE) <= 42));
    }
}

test('random clicks, texts and lost connections break nothing, and only valid settings are sent', async () => {
    const browser = await openBrowser();
    try {
        const visits = await Promise.all([1, 2, 3, 4].map(async seed => {
            const { page, errors } = await open(browser);
            const sent = await misbehave(page, seed, ACTIONS);
            assert.deepStrictEqual(errors, []);
            sent.forEach(checkMessage);
            return sent;
        }));
        // or the test would prove nothing
        ['SETCONFIG', 'SETWIFI', 'SETPRESETORDER', 'SETPCMAP', 'SETSETLIST', 'RESETCONFIG'].forEach(command =>
            assert.ok(visits.flat().some(message => message.CMD === command), `never sent ${command}`));
    } finally {
        await browser.close();
    }
});

test('what is typed before the pedal is ready stays', async () => {
    const browser = await openBrowser();
    try {
        const { page } = await open(browser);
        await page.evaluate(() => { document.querySelector('[data-key=BT_PERIPH_NAME]').value = 'typed'; });
        // the pedal is ready now
        await page.evaluate(() => websocket.onmessage({ data: JSON.stringify({ CMD: 'GETSYNCCOMPLETE', SYNC: 1 }) }));
        await page.waitForTimeout(200);
        assert.strictEqual(await page.inputValue('[data-key=BT_PERIPH_NAME]'), 'typed');
    } finally {
        await browser.close();
    }
});

test('a damaged backup is refused, or has only valid values', () => {
    const sent = [];
    const context = vm.createContext({ translate: (text, value = '') => text.replace('{0}', value), sendWS: message => sent.push(message), setTimeout, clearTimeout, TextEncoder });
    ['presets.js', 'setlists.js', 'backup.js'].forEach(name => vm.runInContext(fs.readFileSync(path.join(WEB, name), 'utf8'), context));
    const config = { CMD: 'GETCONFIG', BT_MODE: 1, BT_CUST_NAME: 'x', PRESET_ORDER: range(20, i => i), PC_MAP: range(128, i => i % 20) };
    const extras = { PC_MAP: range(128, i => i), SKINS: range(20, i => i), TEXTS: range(20, () => 'a'), FAVORITES: range(20, () => 0), SETLIST: [1, 2] };
    const setlists = { LISTS: range(4, i => ({ NAME: `${i}`, SONGS: range(i, () => ({ PRESET: 1, SCENE: 2, BPM: 90, TITLE: 'a' })) })) };
    const current = context.createBackup({ config, extras, setlists });
    const text = JSON.stringify(current);
    const random = createRandom(99);
    let refused = 0;

    for (let i = 0; i < MUTATIONS; i++) {
        const backup = JSON.parse(text);
        const keys = Object.keys(backup);
        const key = keys[random(keys.length)];
        const value = WEIRD[random(WEIRD.length)];
        if (random(2) === 0 && typeof backup[key] === 'object') {
            const parts = Object.keys(backup[key]);
            backup[key][parts[random(parts.length)]] = value;
        } else {
            backup[key] = value;
        }
        if (context.findBackupProblem(backup, current) !== null) {
            refused++;
            continue;
        }
        sent.length = 0;
        context.sendBackup(backup, current);
        assert.ok(sent[0].PRESET_ORDER.length === 20 && sent[1].TEXTS.every(item => typeof item === 'string'));
        assert.ok(sent[1].SETLIST.every(item => Number.isInteger(item) && item >= 0 && item < 20));
        assert.ok(Number.isInteger(sent.at(-1).BT_MODE) && typeof sent.at(-1).BT_CUST_NAME === 'string');
    }
    assert.ok(refused > MUTATIONS / 2);
});
