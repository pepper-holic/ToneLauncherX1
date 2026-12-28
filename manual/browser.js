const path = require('path');
const { execSync } = require('child_process');

function loadPlaywright() {
    try {
        return require('playwright');
    } catch {
        return require(path.join(execSync('npm root -g').toString().trim(), 'playwright'));
    }
}

exports.openBrowser = () => loadPlaywright().chromium.launch({ channel: 'chrome' });
