// Sends a new firmware to the controller

const FIRMWARE_MAGIC = 0xE9;
const BOARD_OFFSET = 288;
const BOARD_MAGIC = 0x4B4E5854;
const BOARD_NAME_LENGTH = 28;
const RESTART_WAIT_MS = 5000;
const RESTART_CHECKS = 30;

let isUpdating = false;

function showUpdateStatus(text) {
    document.getElementById('update_status').textContent = translate(text);
}

async function readFirmwareInfo() {
    const response = await fetch('/update', { cache: 'no-store' });
    if (!response.ok) {
        throw new Error('WiFi 업데이트 미지원 컨트롤러');
    }
    return response.json();
}

// The board that a firmware file is for, or null when it isn't one of ours. "start" is an ArrayBuffer
function readFirmwareBoard(start) {
    const view = new DataView(start);
    if (view.byteLength < BOARD_OFFSET + 4 + BOARD_NAME_LENGTH || view.getUint8(0) !== FIRMWARE_MAGIC
        || view.getUint32(BOARD_OFFSET, true) !== BOARD_MAGIC) {
        return null;
    }
    const name = new Uint8Array(start, BOARD_OFFSET + 4, BOARD_NAME_LENGTH);
    return String.fromCharCode(...name).split('\0')[0];
}

function findFirmwareProblem(size, board, info) {
    if (board === null) {
        return '이 컨트롤러의 펌웨어 파일이 아닙니다. TonexController.bin을 선택하세요';
    }
    if (board !== info.board) {
        return translate('다른 보드용 펌웨어 ({0})', board);
    }
    return size > info.max_size ? '파일 크기 초과' : null;
}

function sendFirmware(file) {
    return new Promise((resolve, reject) => {
        const request = new XMLHttpRequest();
        request.open('POST', '/update');
        request.setRequestHeader('X-Tonex-Update', '1');
        request.upload.onprogress = event => showUpdateStatus(translate('전송 중 {0}%', Math.floor(event.loaded * 100 / event.total)));
        request.onload = () => (request.status === 200 ? resolve() : reject(new Error(request.responseText || '업데이트 실패')));
        request.onerror = () => reject(new Error('연결 끊김. 기존 펌웨어는 유지됩니다'));
        request.send(file);
    });
}

async function waitForRestart() {
    for (let check = 0; check < RESTART_CHECKS; check++) {
        await new Promise(resolve => setTimeout(resolve, RESTART_WAIT_MS));
        try {
            await readFirmwareInfo();
            location.reload();
            return;
        } catch (error) {
            // still restarting
        }
    }
    showUpdateStatus('컨트롤러 검색 실패. WiFi 연결 확인 후 새로고침하세요');
}

async function updateFirmware(input) {
    const file = input.files[0];
    // so that the same file can be chosen again
    input.value = '';
    if (!file || isUpdating) {
        return;
    }

    isUpdating = true;
    try {
        const info = await readFirmwareInfo();
        const board = readFirmwareBoard(await file.slice(0, BOARD_OFFSET + 4 + BOARD_NAME_LENGTH).arrayBuffer());
        const problem = findFirmwareProblem(file.size, board, info);
        if (problem) {
            throw new Error(problem);
        }
        if (!confirm(translate('펌웨어를 업데이트할까요? 완료될 때까지 전원을 유지하세요. 설정과 톤은 유지됩니다.'))) {
            return;
        }
        await sendFirmware(file);
        showUpdateStatus('완료. 재시작 중...');
        await waitForRestart();
    } catch (error) {
        showUpdateStatus(error.message);
    } finally {
        isUpdating = false;
    }
}

readFirmwareInfo()
    .then(info => { document.getElementById('update_version').textContent = info.version; })
    .catch(() => showUpdateStatus('WiFi 업데이트 미지원 컨트롤러'));
