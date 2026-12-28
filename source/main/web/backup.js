// Saves the controller settings to a file, and restores them from it.
// WiFi is left out: the password must not end up in a file, and a restore must not cut the connection.

const BACKUP_FORMAT = 'tonex-controller-backup';
const BACKUP_VERSION = 1;
const BACKUP_MAX_SIZE = 100 * 1024;
const BACKUP_TIMEOUT_MS = 5000;
const PC_MAP_SIZE = 128;
const SETLIST_MAX = 30;
const NOT_RESTORED = ['CMD', 'WIFI_MODE', 'WIFI_POWER', 'WIFI_SSID', 'WIFI_PW', 'MDNS_NAME',
    'PRESET_COLORS', 'PRESET_ORDER', 'PC_MAP'];

let backupRequest = null;

// Asks the controller for everything that belongs in a backup
function readControllerSettings() {
    return new Promise((resolve, reject) => {
        const timer = setTimeout(() => {
            backupRequest = null;
            reject(new Error('컨트롤러가 응답하지 않습니다'));
        }, BACKUP_TIMEOUT_MS);

        backupRequest = { replies: {}, resolve, timer };
        sendWS({ 'CMD': 'GETCONFIG' });
        sendWS({ 'CMD': 'GETEXTRAS' });
    });
}

// Called for every message from the controller
function handleBackupReply(data) {
    if (backupRequest === null || (data.CMD !== 'GETCONFIG' && data.CMD !== 'GETEXTRAS')) {
        return;
    }

    backupRequest.replies = { ...backupRequest.replies, [data.CMD]: data };
    const { GETCONFIG: config, GETEXTRAS: extras } = backupRequest.replies;
    if (config && extras) {
        clearTimeout(backupRequest.timer);
        backupRequest.resolve({ config, extras });
        backupRequest = null;
    }
}

function createBackup({ config, extras }) {
    return {
        format: BACKUP_FORMAT,
        version: BACKUP_VERSION,
        settings: Object.fromEntries(Object.entries(config).filter(([key]) => !NOT_RESTORED.includes(key))),
        presetOrder: config.PRESET_ORDER,
        // the one in GETCONFIG is clamped to the preset count
        pcMap: extras.PC_MAP,
        skins: extras.SKINS,
        texts: extras.TEXTS,
        favorites: extras.FAVORITES,
        setlist: extras.SETLIST
    };
}

// Returns why the backup can't be used, or null when it is fine. "current" is a backup of the connected controller
function findBackupProblem(backup, current) {
    const isIndexArray = (list, length, limit) => Array.isArray(list) && list.length === length
        && list.every(value => Number.isInteger(value) && value >= 0 && value < limit);
    const presetCount = current.presetOrder.length;

    if (backup === null || typeof backup !== 'object' || backup.format !== BACKUP_FORMAT) {
        return '톤발사대X1 백업 파일이 아닙니다';
    }
    if (backup.version !== BACKUP_VERSION) {
        return '지원하지 않는 백업 버전입니다';
    }
    if (!isIndexArray(backup.presetOrder, presetCount, presetCount) || new Set(backup.presetOrder).size !== presetCount) {
        return '프리셋 순서가 현재 페달과 맞지 않습니다';
    }
    const isPcMap = Array.isArray(backup.pcMap) && isIndexArray(backup.pcMap.map(value => (isMidiAction(value) ? 0 : value)), PC_MAP_SIZE, PC_MAP_SIZE);
    if (!isPcMap) {
        return 'PC 맵이 올바르지 않습니다';
    }
    if (!isIndexArray(backup.skins, presetCount, 256) || !isIndexArray(backup.favorites, presetCount, 2)) {
        return '스킨이나 즐겨찾기가 올바르지 않습니다';
    }
    if (!isIndexArray(backup.setlist, Math.min(backup.setlist?.length, SETLIST_MAX), presetCount)) {
        return '세트리스트가 올바르지 않습니다';
    }
    if (!Array.isArray(backup.texts) || backup.texts.length !== presetCount || !backup.texts.every(text => typeof text === 'string')) {
        return '메모가 올바르지 않습니다';
    }
    if (backup.settings === null || typeof backup.settings !== 'object') {
        return '설정값이 없습니다';
    }

    const isValidSetting = key => {
        const value = backup.settings[key];
        return typeof value === typeof current.settings[key]
            && (typeof value === 'string' || (Number.isInteger(value) && value >= 0));
    };
    const badKey = Object.keys(current.settings).find(key => !isValidSetting(key));
    return badKey ? translate('설정값이 올바르지 않습니다 ({0})', badKey) : null;
}

function sendBackup(backup, current) {
    // only the settings that this firmware knows
    const settings = Object.fromEntries(Object.keys(current.settings).map(key => [key, backup.settings[key]]));

    sendWS({ 'CMD': 'SETPRESETORDER', 'PRESET_ORDER': backup.presetOrder });
    sendWS({ 'CMD': 'SETEXTRAS', 'SKINS': backup.skins, 'TEXTS': backup.texts, 'PC_MAP': backup.pcMap, 'FAVORITES': backup.favorites, 'SETLIST': backup.setlist });
    // last, as the controller restarts after this one
    sendWS({ 'CMD': 'SETCONFIG', ...settings });
}

function isBackupPossible() {
    if (SocketConnected !== 1) {
        setToast('컨트롤러에 연결되어 있지 않습니다');
        return false;
    }
    return backupRequest === null;
}

async function saveBackup() {
    if (!isBackupPossible()) {
        return;
    }

    try {
        const backup = createBackup(await readControllerSettings());
        const link = document.createElement('a');
        link.href = URL.createObjectURL(new Blob([JSON.stringify(backup, null, 1)], { type: 'application/json' }));
        link.download = `tonex-backup-${new Date().toISOString().slice(0, 10)}.json`;
        link.click();
        setTimeout(() => URL.revokeObjectURL(link.href), 1000);
        setToast('백업 파일을 저장했습니다');
    } catch (error) {
        setToast(error.message);
    }
}

async function restoreBackup(input) {
    const file = input.files[0];
    // so that the same file can be chosen again
    input.value = '';

    if (!file || !isBackupPossible()) {
        return;
    }
    if (file.size > BACKUP_MAX_SIZE) {
        setToast('백업 파일이 너무 큽니다');
        return;
    }

    try {
        let backup;
        try {
            backup = JSON.parse(await file.text());
        } catch (error) {
            throw new Error('백업 파일을 읽을 수 없습니다');
        }

        const current = createBackup(await readControllerSettings());
        const problem = findBackupProblem(backup, current);
        if (problem !== null) {
            throw new Error(problem);
        }

        if (confirm(translate('백업한 설정으로 바꿀까요?\n\n지금 설정은 사라지고, 컨트롤러가 다시 시작됩니다.'))) {
            sendBackup(backup, current);
            setToast('설정을 복원했습니다.\n다시 시작합니다');
        }
    } catch (error) {
        setToast(error.message);
    }
}
