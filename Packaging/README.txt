EON-Vari mu DSP - Install notes
===============================

English first. 한국어 안내는 아래에 있습니다.

======================================================================
ENGLISH
======================================================================

Supported system: Apple Silicon Macs (arm64)

AUTOMATIC INSTALL (macOS)
-------------------------
1. Double-click "Install EON-Vari mu DSP.command".
2. No administrator password is required.
3. When installation completes, restart or rescan your DAW.

The installer replaces these two bundles without asking:
  ~/Library/Audio/Plug-Ins/Components/EON-Vari mu DSP.component
  ~/Library/Audio/Plug-Ins/VST3/EON-Vari mu DSP.vst3

It does not remove or modify any differently named plug-ins.

If macOS prevents the script from opening, Control-click the installer and
choose Open, or use System Settings > Privacy & Security > Open Anyway.

MANUAL INSTALL (macOS)
----------------------
1. Quit every DAW.
2. Copy "AU/EON-Vari mu DSP.component" and "VST3/EON-Vari mu DSP.vst3" to the
   matching folders below.
3. Choose Replace if Finder asks about an existing EON-Vari mu DSP file.
4. Restart or rescan your DAW.

macOS INSTALL PATHS
-------------------
VST3 (.vst3)
  All users:          /Library/Audio/Plug-Ins/VST3/
  Current user only:  ~/Library/Audio/Plug-Ins/VST3/

Audio Unit / AU (.component) - macOS only
  All users:          /Library/Audio/Plug-Ins/Components/
  Current user only:  ~/Library/Audio/Plug-Ins/Components/

CLAP (.clap) - not included in this ZIP
  All users:          /Library/Audio/Plug-Ins/CLAP/
  Current user only:  ~/Library/Audio/Plug-Ins/CLAP/

Standalone (.app) - not included in this ZIP
  /Applications/

Copy each bundle into ONE of its folders, not both. The /Library folders ask
for an administrator password. To open a folder in Finder, use
Go > Go to Folder... and paste the path. Then restart or rescan your DAW.

IF macOS BLOCKS THE PLUG-IN (GATEKEEPER)
----------------------------------------
Unsigned or ad-hoc signed builds can be blocked. If you trust the download:
  1. Open System Settings > Privacy & Security and click "Open Anyway", or
  2. Run this in Terminal on the installed bundle only:
       xattr -cr <path/to/plugin>
     Example:
       xattr -cr "$HOME/Library/Audio/Plug-Ins/VST3/EON-Vari mu DSP.vst3"
     Add sudo in front for bundles in /Library.
Then restart your DAW or rescan plug-ins.
This removes the macOS download check for that bundle.

Windows INSTALL PATHS
---------------------
This ZIP is for macOS only. The .vst3 bundle inside is built for macOS and does
not run on Windows. Use the folders below for a Windows build.

VST3 (.vst3)
  All users (standard, recommended):  C:\Program Files\Common Files\VST3\
  Current user only:                  %LOCALAPPDATA%\Programs\Common\VST3\

CLAP (.clap) - not included in this ZIP
  All users:                          C:\Program Files\Common Files\CLAP\
  Current user only:                  %LOCALAPPDATA%\Programs\Common\CLAP\

Audio Unit / AU (.component)
  macOS-only format. Ignore .component files on Windows.

Restart or rescan your DAW after copying.

======================================================================
한국어
======================================================================

지원 시스템: Apple Silicon Mac (arm64)

자동 설치 (macOS)
-----------------
1. "Install EON-Vari mu DSP.command"를 더블 클릭합니다.
2. 관리자 암호는 필요하지 않습니다.
3. 설치가 끝나면 DAW를 다시 시작하거나 플러그인을 다시 스캔합니다.

설치 스크립트는 다음 두 번들을 확인 없이 교체합니다.
  ~/Library/Audio/Plug-Ins/Components/EON-Vari mu DSP.component
  ~/Library/Audio/Plug-Ins/VST3/EON-Vari mu DSP.vst3

이름이 다른 플러그인은 삭제하거나 변경하지 않습니다.

macOS가 스크립트 실행을 막으면 설치 파일을 Control-클릭하고 열기를 선택하거나,
시스템 설정 > 개인정보 보호 및 보안 > 그래도 열기를 사용하세요.

수동 설치 (macOS)
-----------------
1. 모든 DAW를 종료합니다.
2. "AU/EON-Vari mu DSP.component"와 "VST3/EON-Vari mu DSP.vst3"를 아래의 해당
   폴더에 복사합니다.
3. 기존 EON-Vari mu DSP 파일이 있다고 Finder가 물으면 대치를 선택합니다.
4. DAW를 다시 시작하거나 플러그인을 다시 스캔합니다.

macOS 설치 경로
---------------
VST3 (.vst3)
  모든 사용자:     /Library/Audio/Plug-Ins/VST3/
  현재 사용자만:   ~/Library/Audio/Plug-Ins/VST3/

Audio Unit / AU (.component) - macOS 전용
  모든 사용자:     /Library/Audio/Plug-Ins/Components/
  현재 사용자만:   ~/Library/Audio/Plug-Ins/Components/

CLAP (.clap) - 이 ZIP에는 없음
  모든 사용자:     /Library/Audio/Plug-Ins/CLAP/
  현재 사용자만:   ~/Library/Audio/Plug-Ins/CLAP/

Standalone (.app) - 이 ZIP에는 없음
  /Applications/

각 번들은 두 폴더 중 한 곳에만 복사하세요. /Library 폴더에 복사할 때는 관리자
암호가 필요합니다. Finder에서 이동 > 폴더로 이동...을 선택하고 경로를 붙여넣으면
폴더가 열립니다. 복사한 뒤 DAW를 다시 시작하거나 플러그인을 다시 스캔하세요.

macOS가 플러그인을 차단할 때 (GATEKEEPER)
-----------------------------------------
서명되지 않았거나 ad-hoc 서명된 빌드는 차단될 수 있습니다. 다운로드한 파일을
신뢰한다면 다음 중 하나를 실행하세요.
  1. 시스템 설정 > 개인정보 보호 및 보안에서 "그래도 열기"를 클릭합니다.
  2. 터미널에서 설치한 번들에만 아래 명령을 실행합니다.
       xattr -cr <path/to/plugin>
     예:
       xattr -cr "$HOME/Library/Audio/Plug-Ins/VST3/EON-Vari mu DSP.vst3"
     /Library에 설치한 번들은 명령 앞에 sudo를 붙입니다.
그런 다음 DAW를 다시 시작하거나 플러그인을 다시 스캔하세요.
이 명령은 해당 번들에 대한 macOS의 다운로드 검사를 해제합니다.

Windows 설치 경로
-----------------
이 ZIP은 macOS 전용입니다. 안에 든 .vst3 번들은 macOS용으로 빌드되어 Windows에서
실행되지 않습니다. 아래 폴더는 Windows용 빌드를 설치할 때 사용하세요.

VST3 (.vst3)
  모든 사용자 (표준, 권장):  C:\Program Files\Common Files\VST3\
  현재 사용자만:             %LOCALAPPDATA%\Programs\Common\VST3\

CLAP (.clap) - 이 ZIP에는 없음
  모든 사용자:               C:\Program Files\Common Files\CLAP\
  현재 사용자만:             %LOCALAPPDATA%\Programs\Common\CLAP\

Audio Unit / AU (.component)
  macOS 전용 형식입니다. Windows에서는 .component 파일을 무시하세요.

복사한 뒤 DAW를 다시 시작하거나 플러그인을 다시 스캔하세요.
