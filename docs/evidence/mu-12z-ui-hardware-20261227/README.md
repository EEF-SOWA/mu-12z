# MU-12Z — 하드웨어 패널 UI 재설계 증거 (2026-12-27)

어두운 패널을 1950년대 방송 장비풍의 회록색 해머톤 페이스플레이트로 다시
설계한 기록이다. 670 실물 사진은 형태와 질감을 판단하는 시각 참고로만
사용했고, 화면은 EON 고유 코드로 그린다. DSP, 파라미터 ID, 플러그인 코드,
상태 키, 팩토리 프리셋 값은 바꾸지 않았다.

## 1. 환경과 결과

- Ubuntu 24.04 (x86_64), GCC 13.3, Release, JUCE 9.0.2 고정본
- Linux에서 VST3, Standalone, 테스트, 도구가 모두 빌드됐다. 새 소스에서 나온
  컴파일러 경고는 없다. AU는 Linux에서 빌드되지 않는다.
- CTest: **16/16 통과**, 23.98초 (`ctest.log`)

## 2. 바뀐 것

- **구역**: 상단 스트립, 히어로 행(INPUT · THRESHOLD · GR 미터 · TIME CONSTANT ·
  OUTPUT), 컴프레서/튜브 행, 스위치·트림 행, 네임플레이트. 박스를 없애고 각인
  헤어라인과 간격으로만 나눈다.
- **크기 계층**: 노브 몸통 지름이 1.0 : 0.62 : 0.42다. GR 미터가 화면에서 가장
  큰 요소다. 조명은 좌상단 하나이고, 노브는 플루트와 지시선만 돈다.
- **스위치**: 콤보박스 7개를 레버(2단)와 치킨헤드 로터리(3단 이상)로 바꿨다.
  파라미터 6개는 `SliderAttachment`로 붙고, METER는 전처럼 에디터에만 있다.
- **타이포**: Jost Medium/SemiBold를 번들했다. Google Fonts의 가변 폰트에서
  fontTools instancer로 뽑은 정적 인스턴스다. 패널 글자는 모두 12 px 이상이다.
  1180 px 스냅샷의 배경 픽셀로 잰 흰 글자 대비는 중앙값 4.8:1 이상, 해머톤의
  밝은 점(98 백분위)에서도 4.5:1이다.
- **기능**: 프리셋 메뉴(팩토리, 사용자, Save As, Delete, 폴더 열기), 클릭으로
  초기화되는 GR 피크 수치, 활성 슬롯이 보이는 A/B와 COPY TO, 툴팁 창 추가,
  컨트롤별 접근성 이름, 키보드 포커스 링.

## 3. 화면 증거

- `editor-980x738.png` — 최소 크기. 겹치거나 잘린 글자가 없는지 확인.
- `editor-1180x820.png` — 기본 크기.
- `editor-1600x1120.png` — 최대 크기.

SHA-256:

- `editor-1180x820.png`: `419c1e4d2332ef6fcf97a776bc115f9dbb59f989f0e245d888f3e85de5b86ce9`
- `editor-1600x1120.png`: `d7524c9d98bb48bb7114bfb934abea2ba209aa5fdb3209e377f4292c76fd6e2c`
- `editor-980x738.png`: `cad5433cb700a832c96797d8ff90c54debd4c57c171ccb76a7168a4587494e4d`

## 4. 동작 확인

커밋하지 않은 임시 하네스로 Xvfb에서 에디터를 띄워 다음을 확인했다.

- 스위치 클릭(CIRCUIT, TIME CONSTANT, LINK)이 파라미터를 바꾸고, UNDO 세 번으로
  원래 값에 돌아온다. TIME CONSTANT가 C가 아니면 ATTACK이 비활성이 된다.
- A와 B가 서로 다른 RATIO 값을 유지한다.
- 오디오를 넣으면 GR 바늘과 PEAK 수치가 움직인다. BYPASS에서 램프가 꺼진다.
- 프리셋 메뉴에서 Save As로 저장한 프리셋이 목록과 이름에 나타난다.
- 포커스 링이 보이고 방향키로 스위치가 바뀐다.

## 5. 하지 않은 검증

- 실제 DAW에서의 조작, 자동화, 리콜.
- pluginval과 auval. 이 UI로 바뀐 뒤 어느 플랫폼에서도 실행하지 않았다.
- macOS와 Windows의 폰트 렌더링, HiDPI 화면.
- 스크린 리더, 툴팁 표시, 프리셋 삭제·덮어쓰기 확인 창의 실제 조작.

## 6. 재현

    cmake -S . -B build -DJUCE_DIR= -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j 4
    ctest --test-dir build --output-on-failure
    ./build/eonchild_EditorSnapshot docs/evidence/mu-12z-ui-hardware-20261227/editor-980x738.png 980 738
    ./build/eonchild_EditorSnapshot docs/evidence/mu-12z-ui-hardware-20261227/editor-1180x820.png 1180 820
    ./build/eonchild_EditorSnapshot docs/evidence/mu-12z-ui-hardware-20261227/editor-1600x1120.png 1600 1120
