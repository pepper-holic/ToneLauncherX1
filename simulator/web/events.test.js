// node --test simulator/web/events.test.js
const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const MAIN = path.join(__dirname, '../../source/main');
const read = name => fs.readFileSync(path.join(MAIN, name), 'utf8');

function load(name) {
    const context = vm.createContext({ translate: (text, value = '') => text.replace('{0}', value) });
    vm.runInContext(`${read(name)}; Object.assign(globalThis, { ${name === 'web/events.js' ? 'EVENT_TEXTS' : 'MIDI_ACTION_FIRST, MIDI_ACTIONS, isMidiAction'} })`, context);
    return context;
}

test('each event of the controller has a text', () => {
    const types = read('event_log.h').match(/LOG_NONE,([\s\S]*?)LOG_TYPE_COUNT/)[1].match(/LOG_\w+(?=,)/g);
    assert.deepStrictEqual(Object.keys(load('web/events.js').EVENT_TEXTS).map(Number), types.map((_, index) => index + 1));
});

test('events are described with the preset, the number and the time', () => {
    const page = load('web/events.js');
    const event = { TYPE: 4, VALUE: 2, COUNT: 3, START: 7, SECONDS: 65 };
    assert.strictEqual(page.describeEvent(event), '프리셋 3: 컨트롤러 없이 톤이 바뀜 ×3');
    assert.strictEqual(page.describeEventTime(event, 7), '이번에 켠 뒤 1:05');
    assert.strictEqual(page.describeEventTime(event, 9), '2번 전에 켰을 때 1:05');
    assert.ok(page.describeEvent({ ...event, TYPE: 99 }).includes('99'));
    assert.ok(page.describeEvent({ ...event, TYPE: 2, VALUE: 7, COUNT: 1 }).endsWith('(7)'));
});

test('a Bluetooth failure tells the step, the reason and the search', () => {
    const page = load('web/events.js');
    const event = { TYPE: 13, VALUE: 1, DETAIL: 133 * 256 + 24, COUNT: 2, START: 7, SECONDS: 29 };
    assert.strictEqual(page.describeEvent(event), '블루투스 연결에 실패함 (이유 1-133, 찾는 데 24초) ×2');
    assert.strictEqual(page.describeEvent({ ...event, VALUE: 0, DETAIL: 0, COUNT: 1 }), '블루투스 연결에 실패함');
    assert.strictEqual(page.describeEvent({ ...event, TYPE: 14, VALUE: 0, DETAIL: 40, COUNT: 1 }), '블루투스 장치를 늦게 찾음 (찾는 데 40초)');
});

test('memory that is nearly used up is told', () => {
    const page = load('web/events.js');
    const memory = { INTERNAL: 45000, BLOCK: 31000, EXTERNAL: 2100000, STACK: 1200, TASK: 'Dsp' };
    assert.strictEqual(page.describeMemory(memory), '충분 (43 KB / 30 KB / 2050 KB / Dsp 1200 B)');
    assert.ok(page.describeMemory({ ...memory, INTERNAL: 9000 }).startsWith('부족'));
    assert.ok(page.describeMemory({ ...memory, STACK: 200 }).startsWith('부족'));
    assert.strictEqual(page.describeMemory(undefined), '-');
});

test('only a restart of this start counts as its reason', () => {
    const page = load('web/events.js');
    const restart = { TYPE: 1, VALUE: 0, COUNT: 1, START: 7, SECONDS: 0 };
    assert.strictEqual(page.describeRestart([restart], 7), page.EVENT_TEXTS[1]);
    assert.strictEqual(page.describeRestart([restart], 8), '정상');
});

test('the functions of the footswitch are the same in the firmware and on the page', () => {
    const page = load('web/presets.js');
    const table = read('midi_actions.c').match(/Actions\[\] = \{([\s\S]*?)\n\};/)[1];
    assert.strictEqual(page.MIDI_ACTIONS.length, table.match(/^ {4}\{/gm).length);
    assert.strictEqual(page.MIDI_ACTION_FIRST, Number(read('midi_actions.h').match(/MIDI_ACTION_FIRST\s+(\d+)/)[1]));
    assert.ok(page.isMidiAction(200) && page.isMidiAction(213) && !page.isMidiAction(214) && !page.isMidiAction(127));
});
