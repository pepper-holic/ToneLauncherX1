// Each Korean letter of the screen must be in its fonts, or it is drawn as an empty box
const assert = require('node:assert');
const fs = require('node:fs');
const path = require('node:path');
const test = require('node:test');

const MAIN = path.join(__dirname, '..', '..', 'source', 'main');

function getLetters() {
    const files = fs.readdirSync(MAIN).filter((name) => /^display_.*\.c$/.test(name));
    return new Set(files.flatMap((name) => fs.readFileSync(path.join(MAIN, name), 'utf8').match(/[가-힣]/g) ?? []));
}

function getMissing(font) {
    const text = fs.readFileSync(path.join(MAIN, 'fonts', `${font}.c`), 'utf8');
    const codes = new Set([...text.matchAll(/\/\* U\+([0-9A-F]+)/g)].map((match) => parseInt(match[1], 16)));
    return [...getLetters()].filter((letter) => !codes.has(letter.codePointAt(0)));
}

for (const font of ['ui_font_korean_20', 'ui_font_korean_24']) {
    test(`${font} has all letters of the screen`, () => {
        assert.ok(getLetters().size > 100);
        assert.deepStrictEqual(getMissing(font), []);
    });
}
