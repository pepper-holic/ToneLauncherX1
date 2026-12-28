// node --test simulator/web/update.test.js
const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const source = fs.readFileSync(path.join(__dirname, '../../source/main/web/update.js'), 'utf8');
const BUILD = path.join(__dirname, '../../source/build_ws43b/TonexController.bin');
const info = { board: 'Waveshare 4.3B', max_size: 4 * 1024 * 1024 };

function load() {
    const context = vm.createContext({
        translate: (text, value = '') => text.replace('{0}', value),
        document: { getElementById: () => ({}) }, fetch: () => Promise.reject(new Error('no controller')), DataView, Uint8Array
    });
    vm.runInContext(source, context);
    return context;
}

function makeFile(board, magic = 0x4B4E5854) {
    const bytes = Buffer.alloc(320);
    bytes[0] = 0xE9;
    bytes.writeUInt32LE(magic, 288);
    bytes.write(board, 292);
    return bytes.buffer.slice(bytes.byteOffset, bytes.byteOffset + 320);
}

test('takes a firmware of the same board', () => {
    const page = load();
    const board = page.readFirmwareBoard(makeFile('Waveshare 4.3B'));
    assert.strictEqual(board, info.board);
    assert.strictEqual(page.findFirmwareProblem(1000, board, info), null);
});

test('refuses other files', () => {
    const page = load();
    assert.strictEqual(page.readFirmwareBoard(new ArrayBuffer(10)), null);
    assert.strictEqual(page.readFirmwareBoard(makeFile('Waveshare 4.3B', 1)), null);
    assert.ok(page.findFirmwareProblem(1000, null, info));
    assert.ok(page.findFirmwareProblem(1000, 'other', info));
    assert.ok(page.findFirmwareProblem(info.max_size + 1, info.board, info));
});

test('finds the board in the real firmware', { skip: !fs.existsSync(BUILD) }, () => {
    const bytes = fs.readFileSync(BUILD);
    const page = load();
    const board = page.readFirmwareBoard(bytes.buffer.slice(bytes.byteOffset, bytes.byteOffset + 320));
    assert.strictEqual(page.findFirmwareProblem(bytes.length, board, info), null);
});
