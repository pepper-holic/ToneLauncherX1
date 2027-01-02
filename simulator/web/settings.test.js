// node --test simulator/web/settings.test.js
const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const main = path.join(__dirname, '../../source/main');
const read = name => fs.readFileSync(path.join(main, name), 'utf8');
const html = read('web/index.html');
const server = read('wifi_config.c');

function load(...names) {
    const context = vm.createContext({ translate: (text, value = '') => text.replace('{0}', value), TextEncoder, window: { addEventListener() {} } });
    names.forEach(name => vm.runInContext(read(`web/${name}`), context));
    return context;
}

test('moves a preset without changing the old list', () => {
    const order = [0, 1, 2, 3];
    assert.deepStrictEqual([...load('presets.js').movePreset(order, 2, 1)], [0, 2, 1, 3]);
    assert.deepStrictEqual(order, [0, 1, 2, 3]);
});

test('knows how many presets a bank has', () => {
    const { countPresetsPerBank } = load('presets.js');
    assert.deepStrictEqual(['1x4', '1x5A', '1x5B', '1x2 다음/이전', '사용 안 함', ''].map(countPresetsPerBank), [4, 5, 3, 0, 0, 0]);
});

test('checks the WiFi name and password', () => {
    const { findWifiProblem } = load('presets.js', 'setlists.js', 'events.js', 'script.js');
    assert.strictEqual(findWifiProblem('home', '', 'tonex'), null);
    assert.strictEqual(findWifiProblem('home', '12345678', 'My-tonex-2'), null);
    assert.ok(findWifiProblem('', '', 'tonex'));
    assert.ok(findWifiProblem('가'.repeat(11), '', 'tonex'));
    assert.ok(findWifiProblem('home', '1234567', 'tonex'));
    ['', 'my tonex', '톤엑스', '-tonex', 'tonex.local', 'x'.repeat(32)].forEach(name => assert.ok(findWifiProblem('home', '', name), name));
});

test('sends only the notes that were changed', () => {
    const { findChangedNotes } = load('presets.js');
    assert.deepStrictEqual(JSON.parse(JSON.stringify(findChangedNotes(['a', ' 솔로용 ', '', 'd '], ['a', '', 'c', 'd']))),
        [{ PRESET: 1, TEXT: '솔로용' }, { PRESET: 2, TEXT: '' }]);
});

test('the longest note fits into the controller', () => {
    const size = Number(read('control.h').match(/MAX_PRESET_USER_TEXT_LENGTH\s+(\d+)/)[1]);
    assert.ok(read('web/presets.js').includes(`NOTE_MAX_BYTES = ${size - 1};`));
    assert.ok(html.includes(`한글 ${Math.floor((size - 1) / 3)}자, 영문 ${size - 1}자까지`));
});

test('checks the length of the Bluetooth names', () => {
    const { findBluetoothProblem } = load('presets.js', 'setlists.js', 'events.js', 'script.js');
    assert.strictEqual(findBluetoothProblem({ BT_CUST_NAME: '', BT_PERIPH_NAME: 'x'.repeat(24) }), null);
    assert.ok(findBluetoothProblem({ BT_CUST_NAME: '가'.repeat(9), BT_PERIPH_NAME: 'x' }));
});

test('footswitch functions have values that MIDI can send', () => {
    const context = load('midi_functions.js', 'footswitch.js');
    const values = number => context.findFunctionValues(number);
    assert.strictEqual(values(14), 'toggle');
    assert.strictEqual(values(102), undefined);
    assert.strictEqual(values(13)[127], 'POST AMP');
    assert.deepStrictEqual(Object.keys(values(97)), ['0', '1', '2']);
    assert.strictEqual(values(96), 'toggle');
});

test('the page has a control for each setting of the controller', () => {
    const start = server.indexOf('static void wifi_build_config_json(void)\r\n{') + 1 || server.indexOf('static void wifi_build_config_json(void)\n{') + 1;
    const known = [...server.slice(start, server.indexOf('PRESET_COLORS', start)).matchAll(/"([A-Z][A-Z0-9_]+)"/g)].map(match => match[1])
        .concat('LCDPAN_CLOCK', 'LCDPAN_PORCH')
        .filter(key => !/^(CMD|GETCONFIG|PRESET_ORDER|PRESET_COLORS|PC_MAP|DIRECT_GPIO_SWITCHES|(INT|EXT)FS_ES\d_\w+)$/.test(key));
    const onPage = [...html.matchAll(/data-key="(\w+)"/g)].map(match => match[1]);
    assert.ok(known.length > 20);
    assert.deepStrictEqual(onPage.filter(key => key !== 'WIFI_PW').sort(), [...new Set(known)].sort());
});

test('all files of the page are in the firmware, and all links have a page', () => {
    const files = [...html.matchAll(/(?:src|href)="([\w.]+)(?:\?\d+)?"/g)].map(match => match[1]);
    assert.ok(files.length >= 8);
    files.forEach(name => assert.ok(read('CMakeLists.txt').includes(` ${name}`) && server.includes(`"${name}"`), name));
    [...html.matchAll(/href="#(\w+)"/g)].forEach(match => assert.ok(html.includes(`<section id="${match[1]}"`), match[1]));
});
