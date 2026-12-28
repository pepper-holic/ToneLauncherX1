// Modified in 2026 for an unofficial version, see NOTICE
// Settings of the controller that need a keyboard or a file. The tones are edited on its LCD
const RETRY_MS = 2000;
const TOAST_MS = 2750;
const BT_NAME_MAX = 24;
const CONFIG_RESET_ALL = 0x7F;
const CONFIG_RESET_WIFI = 0x08;

let websocket;
let SocketConnected = 0;
let maxPresets = 20;
let isConfigLoaded = false;
let toastTimer;

function sendWS(data) {
    if (SocketConnected === 1) {
        websocket.send(JSON.stringify(data));
    }
}

function setToast(message) {
    const toast = document.getElementById('toast');
    toast.textContent = translate(message);
    toast.classList.add('show');
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => toast.classList.remove('show'), TOAST_MS);
}

function isReady() {
    if (SocketConnected !== 1 || !isConfigLoaded) {
        setToast('컨트롤러에 연결되어 있지 않습니다');
        return false;
    }
    return true;
}

// ---- pages ----

function showPage(name) {
    document.querySelectorAll('main > section').forEach(page => { page.hidden = page.id !== name; });
    document.querySelectorAll('nav a').forEach(link => link.classList.toggle('is_open', link.hash === `#${name}`));
    window.scrollTo(0, 0);
}

function showPageOfAddress() {
    const name = location.hash.slice(1);
    showPage(document.querySelector(`nav a[href="#${CSS.escape(name)}"]`) ? name : 'midi');
}

// ---- settings: each control has the name that the controller uses in data-key ----

function getControls(page) {
    return [...document.querySelectorAll(page ? `#${page} [data-key]` : 'main > section:not(#wifi) [data-key]')];
}

function readControl(control) {
    if (control.type === 'checkbox') {
        return control.checked ? 1 : 0;
    }
    return control.type === 'text' || control.type === 'password' ? control.value : Number(control.value);
}

function showControl(control, value) {
    if (control.type === 'checkbox') {
        control.checked = value === 1;
    } else {
        control.value = value;
    }
    showSliderValue(control);
}

function showSliderValue(control) {
    if (control.type === 'range') {
        control.nextElementSibling.textContent = control.value;
    }
}

function readControls(page) {
    return Object.fromEntries(getControls(page).map(control => [control.dataset.key, readControl(control)]));
}

function showConfig(config) {
    showFootswitches(config);
    [...getControls(), ...getControls('wifi')].filter(control => control.dataset.key in config)
        .forEach(control => showControl(control, config[control.dataset.key]));
    presets.order = config.PRESET_ORDER;
    presets.colors = config.PRESET_COLORS;
    presets.pcMap = config.PC_MAP;
    isConfigLoaded = true;
    drawPresets();
}

const countBytes = text => new TextEncoder().encode(text).length;

// the controller cuts longer names off, in the middle of a letter
function findBluetoothProblem(settings) {
    const isTooLong = [settings.BT_CUST_NAME, settings.BT_PERIPH_NAME].some(name => countBytes(name) > BT_NAME_MAX);
    return isTooLong ? '블루투스 이름이 너무 깁니다.\n(한글은 8자까지)' : null;
}

function saveSettings() {
    if (!isReady()) {
        return;
    }
    const settings = readControls();
    const problem = findBluetoothProblem(settings);
    if (problem === null) {
        sendWS({ CMD: 'SETCONFIG', ...settings, ...readFootswitches() });
    }
    setToast(problem || '설정을 저장했습니다.\n다시 시작합니다');
}

// same limits as is_wifi_config_valid() in wifi_config.c, which counts bytes
function findWifiProblem(name, password, address) {
    if (countBytes(name) < 1 || countBytes(name) > 32) {
        return 'WiFi 이름은 1~32바이트여야 합니다.\n(한글은 10자까지)';
    }
    // empty keeps the current password
    if (password !== '' && (countBytes(password) < 8 || countBytes(password) > 63)) {
        return 'WiFi 비밀번호는\n8~63자로 입력하세요';
    }
    // browsers don't find any other name
    if (!/^[a-z\d]([a-z\d-]{0,29}[a-z\d])?$/i.test(address)) {
        return 'mDNS 이름에는 영문, 숫자,\n하이픈(-)만 쓸 수 있습니다';
    }
    return null;
}

function saveWifi() {
    if (!isReady()) {
        return;
    }
    const wifi = readControls('wifi');
    const problem = findWifiProblem(wifi.WIFI_SSID, wifi.WIFI_PW, wifi.MDNS_NAME);
    if (problem === null) {
        sendWS({ CMD: 'SETWIFI', ...wifi });
    }
    setToast(problem || 'WiFi 설정을 보냈습니다.\n다시 시작합니다');
}

function resetConfig(groups, name) {
    if (!isReady()) {
        return;
    }
    const wifiWarning = groups & CONFIG_RESET_WIFI
        ? translate('\nWiFi도 초기화되어 TonexConfig (비밀번호 12345678)로 다시 접속해야 합니다.') : '';
    if (confirm(translate('{0} 설정을 초기화할까요?\n\n되돌릴 수 없고, 컨트롤러가 다시 시작됩니다.', translate(name)) + wifiWarning)) {
        sendWS({ CMD: 'RESETCONFIG', GROUPS: groups });
        setToast(translate('{0} 초기화 요청을 보냈습니다.\n다시 시작합니다', translate(name)));
    }
}

// ---- connection ----

const REPLIES = {
    GETMODELLERDATA: data => {
        // it comes again when the pedal is ready. Loading everything again would undo what was typed meanwhile
        if (!isConfigLoaded || data.MAX_PRESETS !== maxPresets) {
            maxPresets = data.MAX_PRESETS;
            sendWS({ CMD: 'GETCONFIG' });
            sendWS({ CMD: 'GETEXTRAS' });
        }
    },
    GETSYNCCOMPLETE: data => {
        showStatus(data.SYNC === 1 ? '연결됨' : '페달을 기다리는 중', data.SYNC === 1);
        if (data.SYNC === 1) {
            sendWS({ CMD: 'GETMODELLERDATA' });
            sendWS({ CMD: 'GETPRESETNAMES' });
        } else {
            setTimeout(() => sendWS({ CMD: 'GETSYNCCOMPLETE' }), RETRY_MS);
        }
    },
    GETCONFIG: showConfig,
    GETEVENTS: showEvents,
    GETEXTRAS: showNotes,
    GETPRESETNAMES: data => {
        presets.names = Object.values(data.PRESET_NAMES);
        drawPresets();
    }
};

function showStatus(text, isGood) {
    const status = document.getElementById('status');
    status.textContent = translate(text);
    status.classList.toggle('is_good', isGood);
}

function connect() {
    websocket = new WebSocket(`ws://${location.hostname}/ws`);
    websocket.onopen = () => {
        SocketConnected = 1;
        sendWS({ CMD: 'GETMODELLERDATA' });
        sendWS({ CMD: 'GETSYNCCOMPLETE' });
        sendWS({ CMD: 'GETEVENTS' });
    };
    websocket.onclose = () => {
        SocketConnected = 0;
        isConfigLoaded = false;
        showStatus('연결 끊김', false);
        setTimeout(connect, RETRY_MS);
    };
    websocket.onmessage = event => {
        const data = JSON.parse(event.data);
        // a backup asks for the settings too: they must not replace what is being edited
        const isForBackup = backupRequest !== null;
        handleBackupReply(data);
        if (!isForBackup) {
            REPLIES[data.CMD]?.(data);
        }
    };
}

window.addEventListener('load', () => {
    document.addEventListener('input', event => showSliderValue(event.target));
    window.addEventListener('hashchange', showPageOfAddress);
    showPageOfAddress();
    connect();
});
