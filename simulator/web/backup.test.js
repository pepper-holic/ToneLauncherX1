// node --test simulator/web/backup.test.js
const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const source = fs.readFileSync(path.join(__dirname, '../../source/main/web/backup.js'), 'utf8');
const presets = fs.readFileSync(path.join(__dirname, '../../source/main/web/presets.js'), 'utf8');
const setlistCode = fs.readFileSync(path.join(__dirname, '../../source/main/web/setlists.js'), 'utf8');
const range = (count, value) => Array.from({ length: count }, (_, i) => value(i));

function load() {
    const sent = [];
    const context = vm.createContext({ translate: (text, value = '') => text.replace('{0}', value), sendWS: message => sent.push(message), setTimeout, clearTimeout, SocketConnected: 1, TextEncoder });
    vm.runInContext(presets, context);
    vm.runInContext(setlistCode, context);
    vm.runInContext(source, context);
    return { context, sent };
}

const config = {
    CMD: 'GETCONFIG', BT_MODE: 1, BT_CUST_NAME: 'x', WIFI_SSID: 'home', MDNS_NAME: 'tonex',
    PRESET_COLORS: [], PRESET_ORDER: range(20, i => 19 - i), PC_MAP: range(128, i => Math.min(i, 19))
};
const extras = { CMD: 'GETEXTRAS', PC_MAP: range(128, i => i), SKINS: range(20, i => i), TEXTS: range(20, () => '설명'), FAVORITES: range(20, i => i % 2), SETLIST: [4, 0, 4] };
const song = { PRESET: 4, SCENE: 2, BPM: 120, TITLE: '노래' };
const setlists = { CMD: 'GETSETLISTS', SELECTED: 0, LISTS: [{ NAME: '공연', SONGS: [song] }, ...range(3, () => ({ NAME: '', SONGS: [] }))] };
const change = (backup, changes) => ({ ...JSON.parse(JSON.stringify(backup)), ...changes });

test('backup has no WiFi settings', () => {
    const { context } = load();
    const text = JSON.stringify(context.createBackup({ config, extras, setlists }));
    assert.ok(!text.includes('WIFI') && !text.includes('home'));
});

test('a saved backup can be restored', () => {
    const { context, sent } = load();
    const current = context.createBackup({ config, extras, setlists });
    const backup = change(current, {});
    assert.strictEqual(context.findBackupProblem(backup, current), null);
    context.sendBackup(backup, current);
    assert.deepStrictEqual(sent.map(m => m.CMD), ['SETPRESETORDER', 'SETEXTRAS', 'SETSETLIST', 'SETSETLIST', 'SETSETLIST', 'SETSETLIST', 'SETCONFIG']);
    assert.strictEqual(sent.at(-1).BT_MODE, 1);
    assert.strictEqual(sent[1].TEXTS[0], '설명');
    assert.strictEqual(sent[1].PC_MAP[100], 100);
    assert.deepStrictEqual([...sent[1].SETLIST], [4, 0, 4]);
    assert.strictEqual(context.findBackupProblem(change(current, { setlist: [] }), current), null);
});

test('a file of version 0.2 has only one setlist', () => {
    const { context, sent } = load();
    const current = context.createBackup({ config, extras, setlists });
    const { setlists: _, ...old } = change(current, {});
    assert.strictEqual(context.findBackupProblem(old, current), null);
    context.sendBackup(old, current);
    assert.deepStrictEqual(sent.map(m => m.CMD), ['SETPRESETORDER', 'SETEXTRAS', 'SETCONFIG']);
});

test('the setlists of version 0.2.1 have no boost', () => {
    const { context, sent } = load();
    const current = context.createBackup({ config, extras, setlists });
    assert.strictEqual(context.findBackupProblem(current, current), null);
    context.sendBackup(current, current);
    assert.strictEqual(sent[2].SONGS[0].BOOST, 0);
});

test('damaged setlists are rejected', () => {
    const { context } = load();
    const current = context.createBackup({ config, extras, setlists });
    const others = setlists.LISTS.slice(1);
    [null, [], others, [null, ...others], ...[{ PRESET: 20 }, { SCENE: 4 }, { BPM: 39 }, { BPM: 100.5 }, { BOOST: 3 }, { BOOST: '1' }, { TITLE: 1 }, { TITLE: '가'.repeat(15) }]
        .map(bad => [{ NAME: '', SONGS: [{ ...song, ...bad }] }, ...others])]
        .forEach((bad, i) => assert.notStrictEqual(context.findBackupProblem(change(current, { setlists: bad }), current), null, `case ${i}`));
});

test('unknown settings in the file are not sent', () => {
    const { context, sent } = load();
    const current = context.createBackup({ config, extras, setlists });
    context.sendBackup(change(current, { settings: { ...current.settings, CMD: 'RESETCONFIG', GROUPS: 127 } }), current);
    assert.strictEqual(sent.at(-1).CMD, 'SETCONFIG');
    assert.ok(!('GROUPS' in sent.at(-1)));
});

test('bad files are rejected', () => {
    const { context } = load();
    const current = context.createBackup({ config, extras, setlists });
    const bad = [
        null, {}, [], change(current, { version: 2 }), change(current, { presetOrder: range(20, () => 0) }),
        change(current, { presetOrder: range(5, i => i) }), change(current, { pcMap: range(128, () => 128) }), change(current, { pcMap: range(128, () => 214) }),
        change(current, { skins: 'x' }), change(current, { texts: range(20, () => 1) }), change(current, { favorites: range(20, () => 2) }),
        change(current, { setlist: undefined }), change(current, { setlist: [20] }), change(current, { setlist: range(61, () => 0) }),
        change(current, { settings: {} }), change(current, { settings: { ...current.settings, BT_MODE: '1' } }),
        change(current, { settings: { ...current.settings, BT_MODE: -1 } })
    ];
    bad.forEach((backup, i) => assert.notStrictEqual(context.findBackupProblem(backup, current), null, `case ${i}`));
});

test('replies are collected, others ignored', async () => {
    const { context, sent } = load();
    context.handleBackupReply(config);
    const reading = context.readControllerSettings();
    assert.deepStrictEqual(sent.map(m => m.CMD), ['GETCONFIG', 'GETEXTRAS', 'GETSETLISTS']);
    [{ CMD: 'GETPARAMS' }, extras, setlists, config].forEach(context.handleBackupReply);
    assert.strictEqual((await reading).extras, extras);
});
