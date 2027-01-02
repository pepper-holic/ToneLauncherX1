// After an update the browser must not go on with the files of the old version
const { test } = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const path = require('path');

const MAIN = path.join(__dirname, '../../source/main');
const CACHED_UP_TO_0_2_1 = ['language', 'presets', 'setlists', 'events', 'footswitch', 'tones'];
const page = fs.readFileSync(path.join(MAIN, 'web/index.html'), 'utf8');
const server = fs.readFileSync(path.join(MAIN, 'wifi_config.c'), 'utf8');

test('the browser asks for each script and style again', () => {
    const files = [...page.matchAll(/(?:src|href)="([\w.]+\.(?:js|css))/g)].map(match => match[1]);
    assert.ok(files.length > 10);
    for (const file of files) {
        const answer = server.split(`strcmp(requested, "${file}") == 0`)[1]?.split('return')[0];
        assert.match(answer ?? '', /"Cache-Control", "no-cache"/, file);
    }
});

test('files that are still kept from version 0.2.1 have another address', () => {
    for (const name of CACHED_UP_TO_0_2_1) {
        assert.ok(page.includes(`"${name}.js?2"`), name);
    }
});
