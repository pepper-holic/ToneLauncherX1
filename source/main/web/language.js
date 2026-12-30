// English for the page, which is written in Korean. The browser decides, the button at the top changes it
const LANGUAGE_KEY = 'language';

const ENGLISH = {
    '톤발사대X1': 'Tone Launcher X1',
    '설정': 'Settings',
    '연결하는 중': 'Connecting',
    '연결됨': 'Connected',
    '페달을 기다리는 중': 'Waiting for the pedal',
    '연결 끊김': 'Not connected',
    '저장': 'Save',
    '복원': 'Restore',
    '초기화': 'Reset',
    '기본값으로': 'Defaults',
    '저장하고 다시 시작': 'Save and restart',

    // MIDI, Bluetooth and footswitches
    '유선 MIDI는 단자와 변환 보드를 달았을 때만 켜세요.': 'Only switch on wired MIDI if you added the socket and its converter board.',
    '유선 MIDI': 'Wired MIDI',
    'MIDI 피드백': 'MIDI feedback',
    'MIDI 채널': 'MIDI channel',
    'PC 맵': 'PC map',
    'MIDI PC 번호를 받으면 옆에 고른 프리셋으로 바꾸거나 기능을 실행합니다. 초콜릿의 A~D 버튼도 PC를 보냅니다.': 'A MIDI program change with this number selects the preset or does the function next to it. Buttons A to D of a Chocolate send program changes too.',
    '프리셋': 'Presets',
    '기능': 'Functions',
    '다음 프리셋': 'Next preset',
    '이전 프리셋': 'Previous preset',
    'Boost 켜고 끄기': 'Boost on/off',
    'Bypass 켜고 끄기': 'Bypass on/off',
    'Gate 켜고 끄기': 'Gate on/off',
    'Comp 켜고 끄기': 'Comp on/off',
    'Mod 켜고 끄기': 'Mod on/off',
    'Delay 켜고 끄기': 'Delay on/off',
    'Reverb 켜고 끄기': 'Reverb on/off',
    '블루투스': 'Bluetooth',
    '모드': 'Mode',
    '사용 안 함': 'Off',
    '센트럴 (MIDI 기기에 연결)': 'Central (connects to MIDI devices)',
    '주변기기 (폰·PC와 연결)': 'Peripheral (for phones and computers)',
    'M-Vave 초콜릿 시리즈': 'M-Vave Chocolate series',
    '직접 입력한 기기': 'Custom device',
    '직접 입력한 기기 이름': 'Name of the custom device',
    '주변기기 모드 이름': 'Name in peripheral mode',
    '블루투스로 MIDI CC 받기': 'Receive MIDI CC over Bluetooth',
    '풋스위치': 'Footswitches',
    '보드 단자에 직접 연결한 스위치입니다.': 'Switches connected to the terminals of the board.',
    '프리셋 스위치 배치': 'Layout of the preset switches',
    '1x2 다음/이전': '1x2 next/previous',
    '1x4 이진': '1x4 binary',
    '이펙트 스위치': 'Effect switches',
    '외부 풋스위치': 'External footswitches',
    'SX1509 보드에 연결한 스위치와, CC 105를 보내는 MIDI 풋스위치에 적용됩니다.': 'For switches on an SX1509 board, and for MIDI footswitches that send CC 105.',
    'SX1509 I2C 주소': 'SX1509 I2C address',
    '0x71 (기본값)': '0x71 (default)',
    '{0}번 스위치': 'Switch {0}',
    '풋스위치 번호': 'Footswitch number',
    'MIDI CC 기능': 'MIDI CC function',
    '값 1': 'Value 1',
    '값 2': 'Value 2',
    '켜기 / 끄기': 'On / off',

    // presets, WiFi and device
    '프리셋 순서': 'Preset order',
    '메모': 'Notes',
    '메인 화면의 프리셋 이름 아래에 보입니다. 한글은 21자, 영문은 63자까지 적을 수 있습니다.': 'Shown below the preset name on the main screen. A note can have 63 characters.',
    '메모가 너무 깁니다: {0}\n(한글은 21자까지)': 'This note is too long: {0}',
    '메모를 저장했습니다': 'Notes saved',
    '위로': 'Up',
    '아래로': 'Down',
    '공유기에 연결하면 mDNS 이름 뒤에 .local을 붙인 주소로 접속합니다.': 'Connected to your router, the address is the mDNS name followed by .local.',
    '자체 WiFi (켠 뒤 잠시만)': 'Own WiFi (shortly after power on)',
    '공유기에 연결': 'Connect to a router',
    '자체 WiFi (항상 켜짐)': 'Own WiFi (always on)',
    '송신 세기': 'Transmit power',
    '이름 (SSID)': 'Name (SSID)',
    '비밀번호': 'Password',
    '바꿀 때만 입력': 'Only to change it',
    'mDNS 이름': 'mDNS name',
    '기기': 'Device',
    '화면 회전': 'Screen rotation',
    '0도': '0 degrees',
    '180도': '180 degrees',
    '프리셋을 바꿀 때 저장할 슬롯': 'Slot used when changing presets',
    '현재 슬롯': 'Current slot',
    '슬롯 A (듀얼 모드)': 'Slot A (dual mode)',
    '슬롯 B (듀얼 모드)': 'Slot B (dual mode)',
    '슬롯 C (스톰프 모드)': 'Slot C (stomp mode)',
    '끝에서 처음으로 이어서 넘기기': 'Continue at the first preset after the last',
    '같은 프리셋을 다시 고르면 바이패스': 'Bypass when the same preset is selected again',
    '터치 감도 높이기': 'Higher touch sensitivity',
    'BPM 깜박임 끄기': 'No blinking BPM',
    'LCD 픽셀 클록': 'LCD pixel clock',
    'LCD 포치': 'LCD porch',

    // backup and reset
    '백업/초기화': 'Backup and reset',
    '백업 파일': 'Backup file',
    '설정, 프리셋 순서, 메모, 즐겨찾기, 세트리스트': 'Settings, preset order, notes, favorites, setlist',
    'WiFi 설정과 톤은 들어가지 않습니다': 'Without the WiFi settings and the tones',
    '모드, 연결 장치, 이름, 페어링': 'Mode, devices, names, pairings',
    '유선 MIDI, 채널, 피드백': 'Wired MIDI, channel, feedback',
    '배치와 이펙트 스위치': 'Layout and effect switches',
    '이름, 비밀번호, 모드, 출력': 'Name, password, mode, power',
    '프리셋 순서와 PC 맵': 'Preset order and PC map',
    '화면, 터치, 저장 슬롯': 'Screen, touch, slot',
    '메모와 목록': 'Notes and lists',
    '메모, 즐겨찾기, 세트리스트': 'Notes, favorites, setlist',
    '모든 설정': 'Everything',
    '모든': 'all',
    '페달에 저장된 톤은 바뀌지 않습니다': 'The tones in the pedal stay',
    '전체 초기화': 'Reset all',
    '{0} 설정을 초기화할까요?\n\n되돌릴 수 없고, 컨트롤러가 다시 시작됩니다.': "Reset {0} settings?\n\nThis can't be undone, and the controller restarts.",
    '\nWiFi도 초기화되어 TonexConfig (비밀번호 12345678)로 다시 접속해야 합니다.': '\nWiFi is reset too: connect to TonexConfig (password 12345678) afterwards.',
    '{0} 초기화 요청을 보냈습니다.\n다시 시작합니다': 'Resetting {0} settings.\nThe controller restarts',
    '백업한 설정으로 바꿀까요?\n\n지금 설정은 사라지고, 컨트롤러가 다시 시작됩니다.': 'Replace the settings by those of the backup?\n\nThe current ones are lost, and the controller restarts.',

    // firmware
    '펌웨어/정보': 'Firmware and about',
    '펌웨어 버전': 'Firmware version',
    '펌웨어 업데이트': 'Firmware update',
    '받은 파일의 update.bin(직접 빌드했으면 TonexController.bin)을 고르세요. 새 펌웨어가 시작하지 못하면 기존 펌웨어로 돌아갑니다': "Choose update.bin of the download (TonexController.bin if you built it yourself). If the new firmware can't start, the old one comes back",
    '파일 선택': 'Choose file',
    '정보': 'About',
    '에서 포크한 비공식 버전입니다. (Apache License 2.0)': ' is what this unofficial version was forked from. (Apache License 2.0)',
    'TONEX는 IK Multimedia Production Srl의 등록 상표입니다.': 'TONEX is a registered trademark of IK Multimedia Production Srl.',
    '보내는 중 {0}%': 'Sending {0}%',
    '펌웨어를 업데이트할까요? 끝날 때까지 전원을 끄지 마세요. 설정과 톤은 그대로입니다.': 'Update the firmware? Keep the power on until it is done. Settings and tones stay.',
    '완료했습니다. 다시 시작하는 중입니다...': 'Done. Restarting...',

    // messages
    '컨트롤러에 연결되어 있지 않습니다': 'Not connected to the controller',
    '컨트롤러가 응답하지 않습니다': "The controller doesn't answer",
    '설정을 저장했습니다.\n다시 시작합니다': 'Settings saved.\nThe controller restarts',
    'WiFi 설정을 보냈습니다.\n다시 시작합니다': 'WiFi settings sent.\nThe controller restarts',
    'WiFi 이름은 1~32바이트여야 합니다.\n(한글은 10자까지)': 'The WiFi name needs 1 to 32 characters',
    'WiFi 비밀번호는\n8~63자로 입력하세요': 'The WiFi password needs\n8 to 63 characters',
    'mDNS 이름에는 영문, 숫자,\n하이픈(-)만 쓸 수 있습니다': 'The mDNS name can only have\nletters, digits and hyphens',
    '블루투스 이름이 너무 깁니다.\n(한글은 8자까지)': 'The Bluetooth name is too long',
    '프리셋 순서를 저장했습니다': 'Preset order saved',
    'PC 맵을 저장했습니다': 'PC map saved',
    '백업 파일을 저장했습니다': 'Backup file saved',
    '설정을 복원했습니다.\n다시 시작합니다': 'Settings restored.\nThe controller restarts',
    '백업 파일이 너무 큽니다': 'The backup file is too large',
    '백업 파일을 읽을 수 없습니다': "The backup file can't be read",
    '톤발사대X1 백업 파일이 아닙니다': 'This is no backup file of Tone Launcher X1',
    '지원하지 않는 백업 버전입니다': 'This version of the backup is not supported',
    '프리셋 순서가 현재 페달과 맞지 않습니다': "The preset order doesn't fit this pedal",
    'PC 맵이 올바르지 않습니다': 'The PC map is wrong',
    '스킨이나 즐겨찾기가 올바르지 않습니다': 'The skins or favorites are wrong',
    '세트리스트가 올바르지 않습니다': 'The setlist is wrong',
    '메모가 올바르지 않습니다': 'The notes are wrong',
    '설정값이 없습니다': 'The settings are missing',
    '설정값이 올바르지 않습니다 ({0})': 'A setting is wrong ({0})',
    '이 컨트롤러는 WiFi 업데이트를 지원하지 않습니다': "This controller can't be updated over WiFi",
    '이 컨트롤러의 펌웨어 파일이 아닙니다. TonexController.bin을 고르세요': 'This is no firmware for this controller. Choose TonexController.bin',
    '다른 보드용 펌웨어입니다 ({0})': 'This firmware is for another board ({0})',
    '파일이 너무 큽니다': 'The file is too large',
    '업데이트하지 못했습니다': 'Update failed',
    '연결이 끊겼습니다. 기존 펌웨어는 그대로입니다': 'Connection lost. The old firmware is still there',
    '컨트롤러를 찾지 못했습니다. WiFi 연결을 확인하고 새로고침하세요': 'Controller not found. Check the WiFi connection and reload the page',

    // answers of firmware_update.c
    '전송이 끊겼습니다': 'The transfer was interrupted',
    '이 보드용 펌웨어 파일이 아닙니다': 'This is no firmware for this board',
    '지금은 업데이트할 수 없습니다. 20초 뒤에 다시 해 보세요': "Can't update right now. Try again in 20 seconds",
    '저장하지 못했습니다': "Couldn't be saved",
    '파일이 손상되었습니다': 'The file is damaged',
    '웹 설정 화면에서만 할 수 있습니다': 'Only possible from the settings page',
    '파일 크기가 맞지 않습니다': 'The size of the file is wrong',
    '메모리가 부족합니다': 'Not enough memory',

    // tones that differ, and the log
    '컨트롤러 없이 톤이 바뀌었을 때': 'When a tone was changed without the controller',
    '물어보기': 'Ask',
    '페달 톤 쓰기': 'Use the pedal tone',
    '컨트롤러 톤 쓰기': 'Use the controller tone',
    '마지막으로 켜진 이유': 'Reason of the last start',
    '정상': 'Normal',
    '메모리 여유': 'Free memory',
    '켠 뒤로 가장 적게 남았을 때': 'The least since it was switched on',
    '충분': 'Enough',
    '부족': 'Low',
    '마지막 프로그램 오류': 'Last crash',
    '오류를 알려 주실 때 위의 글을 복사해서 같이 보내 주세요.': 'Please send this text along when you report a crash.',
    '기록': 'Log',
    '톤이 서로 달랐거나, 저장하지 못했거나, 연결이 끊긴 일이 여기 남습니다.': 'Tones that were different, failed saves and lost connections are noted here.',
    '기록이 없습니다': 'Nothing yet',
    '새로고침': 'Refresh',
    '전압이 낮아져 다시 켜짐': 'Restarted: the voltage was too low',
    '프로그램 오류로 다시 켜짐': 'Restarted after an error',
    '저장하지 못함': 'Not saved',
    '프리셋 {0}: 컨트롤러 없이 톤이 바뀜': 'Preset {0}: tone changed without the controller',
    '프리셋 {0}: 다른 프리셋으로 바뀜': 'Preset {0}: another preset is here now',
    '프리셋 {0}: 페달 톤을 씀': 'Preset {0}: pedal tone used',
    '프리셋 {0}: 컨트롤러 톤을 씀': 'Preset {0}: controller tone used',
    '프리셋 {0}: Scene에도 반영함': 'Preset {0}: scenes updated too',
    '프리셋 {0}: Scene을 지움': 'Preset {0}: scenes cleared',
    'Boost가 켜진 채로 꺼졌음': 'Switched off while Boost was on',
    '페달 연결이 끊김': 'Pedal connection lost',
    '블루투스 연결이 끊김': 'Bluetooth connection lost',
    '블루투스 연결에 실패함': 'Bluetooth connection failed',
    '블루투스 장치를 늦게 찾음': 'Bluetooth device found late',
    '찾는 데 {0}초': 'search {0} s',
    '이유 {0}': 'reason {0}',
    '알 수 없음 ({0})': 'Unknown ({0})',
    '이번에 켠 뒤 {0}': '{0} after this start',
    '{0}번 전에 켰을 때': '{0} starts ago,'
};

// The text in the language of the page. {0} is replaced by "value"
function translate(korean, value = '') {
    const text = document.documentElement.lang === 'en' ? ENGLISH[korean] ?? korean : korean;
    return text.replace('{0}', value);
}

function translatePage() {
    const walker = document.createTreeWalker(document.documentElement, NodeFilter.SHOW_TEXT);
    while (walker.nextNode()) {
        const text = walker.currentNode.data.trim();
        if (text in ENGLISH) {
            walker.currentNode.data = walker.currentNode.data.replace(text, translate(text));
        }
    }
    ['placeholder', 'aria-label'].forEach(name => document.querySelectorAll(`[${name}]`).forEach(element => {
        element.setAttribute(name, translate(element.getAttribute(name)));
    }));
}

function switchLanguage() {
    localStorage.setItem(LANGUAGE_KEY, document.documentElement.lang === 'en' ? 'ko' : 'en');
    location.reload();
}

document.documentElement.lang = localStorage.getItem(LANGUAGE_KEY) ?? (navigator.language.startsWith('ko') ? 'ko' : 'en');
translatePage();
document.getElementById('language').textContent = document.documentElement.lang === 'en' ? '한국어' : 'English';
