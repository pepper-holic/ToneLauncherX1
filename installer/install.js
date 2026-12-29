// Writes the firmware to the board over USB, from the browser. release.py makes firmware.json and the files it names

const CHIP = 'ESP32-S3';
const FLASH_SIZE = '16MB';
const BAUD_RATE = 460800;
// the USB port of the chip itself, and the serial converter that some boards have
const PORT_FILTERS = [{ usbVendorId: 0x303a }, { usbVendorId: 0x1a86 }];
const LANGUAGE_KEY = 'language';

const TEXTS = {
    ko: {
        loading: '펌웨어를 받는 중입니다',
        connecting: '보드에 연결하는 중입니다',
        erasing: '보드를 지우는 중입니다. 1분쯤 걸릴 수 있습니다',
        writing: percent => `쓰는 중입니다. USB를 빼지 마세요 (${percent}%)`,
        checking: '제대로 써졌는지 확인하는 중입니다',
        done: '끝났습니다. USB를 뺐다가 BOOT를 누르지 않고 다시 꽂으세요',
        confirmErase: '보드에 있는 설정과 Scenes를 모두 지우고 설치할까요?\n\n페달의 톤은 바뀌지 않습니다.',
        noFirmware: '펌웨어 파일을 받지 못했습니다. 인터넷 연결을 확인하고 페이지를 새로 고치세요',
        wrongChip: '이 보드는 ESP32-S3가 아닙니다. Waveshare 4.3B 보드가 맞는지 확인하세요',
        wrongFlash: size => `보드의 저장 공간이 16MB가 아닙니다 (${size}). Waveshare 4.3B 보드가 맞는지 확인하세요`,
        damaged: '쓴 내용이 원본과 다릅니다. 케이블을 바꿔 다시 해 보세요',
        failed: '설치하지 못했습니다. USB를 뺐다가 BOOT를 누른 채 다시 꽂고 한 번 더 하세요'
    },
    en: {
        loading: 'Downloading the firmware',
        connecting: 'Connecting to the board',
        erasing: 'Erasing the board. This can take a minute',
        writing: percent => `Writing. Don't unplug the board (${percent}%)`,
        checking: 'Checking what was written',
        done: 'Done. Unplug the board, then plug it in again without holding BOOT',
        confirmErase: 'Erase all settings and scenes on the board and install?\n\nThe tones in the pedal stay.',
        noFirmware: "Couldn't download the firmware. Check your connection and reload the page",
        wrongChip: 'This board has no ESP32-S3. Check that it is the Waveshare 4.3B',
        wrongFlash: size => `This board doesn't have 16MB of flash (${size}). Check that it is the Waveshare 4.3B`,
        damaged: "The board doesn't hold what was written. Try another cable",
        failed: 'Install failed. Unplug the board, hold BOOT while you plug it in, and try again'
    }
};

const element = id => document.getElementById(id);
const getTexts = () => TEXTS[document.documentElement.lang];

// a problem with a message for the user, any other error becomes "failed"
class InstallError extends Error {}

function showLanguage(language) {
    document.documentElement.lang = language;
}

// a link can ask for a language with ?lang=, then comes the earlier choice, then the browser
function getFirstLanguage() {
    const asked = new URLSearchParams(location.search).get('lang');
    if (Object.hasOwn(TEXTS, asked)) return asked;
    return localStorage.getItem(LANGUAGE_KEY) ?? (navigator.language.startsWith('ko') ? 'ko' : 'en');
}

function showMessage(text, style = '') {
    element('work').hidden = false;
    element('message').textContent = text;
    element('message').className = style;
}

function log(text) {
    element('log').textContent += `${text}\n`;
}

async function fetchChecked(path) {
    const response = await fetch(path, { cache: 'no-cache' }).catch(() => null);
    if (!response?.ok) {
        log(`${path}: ${response?.status ?? 'no answer'}`);
        throw new InstallError(getTexts().noFirmware);
    }
    return response;
}

async function downloadPart(part) {
    const data = new Uint8Array(await (await fetchChecked(part.path)).arrayBuffer());
    const hash = new Uint8Array(await crypto.subtle.digest('SHA-256', data));
    const text = [...hash].map(byte => byte.toString(16).padStart(2, '0')).join('');

    if (text !== part.sha256) {
        log(`${part.path}: wrong contents`);
        throw new InstallError(getTexts().noFirmware);
    }
    return { ...part, data };
}

async function checkBoard(loader) {
    if (loader.chip.CHIP_NAME !== CHIP) {
        throw new InstallError(getTexts().wrongChip);
    }
    const size = await loader.detectFlashSize();
    if (size !== FLASH_SIZE) {
        throw new InstallError(getTexts().wrongFlash(size));
    }
}

async function writeParts(loader, parts, isErasing) {
    const total = parts.reduce((sum, part) => sum + part.data.length, 0);
    const starts = parts.map((_, index) => parts.slice(0, index).reduce((sum, part) => sum + part.data.length, 0));

    if (isErasing) {
        showMessage(getTexts().erasing);
    }
    await loader.writeFlash({
        fileArray: parts.map(part => ({ data: part.data, address: part.offset })),
        // the files already hold the right values
        flashMode: 'keep',
        flashFreq: 'keep',
        flashSize: 'keep',
        eraseAll: isErasing,
        compress: true,
        reportProgress: (index, written, size) => {
            const done = (starts[index] + parts[index].data.length * written / size) / total;
            element('progress').value = done;
            showMessage(getTexts().writing(Math.floor(done * 100)));
        }
    });

    showMessage(getTexts().checking);
    for (const part of parts) {
        if (await loader.flashMd5sum(part.offset, part.data.length) !== part.md5) {
            throw new InstallError(getTexts().damaged);
        }
    }
}

async function install(firmware, isErasing) {
    // first, as the browser only asks for a port right after a click
    const port = await navigator.serial.requestPort({ filters: PORT_FILTERS });
    let transport = null;

    try {
        showMessage(getTexts().loading);
        const [{ ESPLoader, Transport }, ...parts] = await Promise.all([import('esptool-js'), ...firmware.parts.map(downloadPart)]);

        showMessage(getTexts().connecting);
        transport = new Transport(port);
        const loader = new ESPLoader({ transport, baudrate: BAUD_RATE, terminal: { clean() {}, writeLine: log, write: log } });
        await loader.main();
        await checkBoard(loader);
        await writeParts(loader, parts, isErasing);
        showMessage(getTexts().done, 'is_good');
        // it is written: a board that doesn't restart by itself does so when it is plugged in again
        await loader.after('hard_reset').catch(error => log(`${error}`));
    } finally {
        await transport?.disconnect().catch(error => log(`${error}`));
    }
}

function setButtonsEnabled(isEnabled) {
    document.querySelectorAll('[data-erase]').forEach(button => { button.disabled = !isEnabled; });
}

async function installClicked(firmware, isErasing) {
    if (isErasing && !confirm(getTexts().confirmErase)) {
        return;
    }

    setButtonsEnabled(false);
    // the browser asks before it closes the page
    window.onbeforeunload = event => event.preventDefault();
    element('progress').value = 0;
    element('log').textContent = '';
    try {
        await install(firmware, isErasing);
    } catch (error) {
        log(`${error}`);
        // the user closed the list of ports
        if (error.name !== 'NotFoundError') {
            showMessage(error instanceof InstallError ? error.message : getTexts().failed, 'is_bad');
        }
    } finally {
        window.onbeforeunload = null;
        setButtonsEnabled(true);
    }
}

async function start() {
    showLanguage(getFirstLanguage());
    element('language').onclick = () => {
        showLanguage(document.documentElement.lang === 'ko' ? 'en' : 'ko');
        localStorage.setItem(LANGUAGE_KEY, document.documentElement.lang);
        history.replaceState(null, '', location.pathname);
    };

    if (!('serial' in navigator)) {
        element('unsupported').hidden = false;
        return;
    }

    try {
        const firmware = await (await fetchChecked('firmware.json')).json();
        element('version').textContent = firmware.version;
        document.querySelectorAll('[data-erase]').forEach(button => {
            button.onclick = () => installClicked(firmware, button.dataset.erase === 'true');
        });
        setButtonsEnabled(true);
    } catch (error) {
        log(`${error}`);
        showMessage(getTexts().noFirmware, 'is_bad');
    }
}

start();
