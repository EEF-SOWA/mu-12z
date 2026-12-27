# MU-12Z

**한국어** | [English](README.en.md)

MU-12Z는 EON Audio에서 개발한 배리어블-뮤(variable-mu) 진공관 컴프레서 플러그인입니다. 로그 도메인 피드백/피드포워드 컴프레서와 샘플 단위 게인 리덕션에 따라 그리드 바이어스가 변하는 WDF(Wave Digital Filter) 12AX7 3극관 스테이지를 결합하고, 선택적 출력 트랜스포머 아이언 스테이지와 선형 위상 FIR 오버샘플링을 더했습니다.

![MU-12Z 페이스플레이트](docs/mu-12z-ui.png)

## 다운로드

**[최신 릴리스 다운로드](https://github.com/EEF-SOWA/mu-12z/releases/latest)**

| 운영체제 | 파일 | 포함 포맷 |
| --- | --- | --- |
| macOS (Apple Silicon) | `MU-12Z-macOS.zip` | VST3, AU, Standalone |
| Windows x64 | `MU-12Z-Windows-x64.zip` | VST3, Standalone |

설치 방법은 각 ZIP에 들어 있는 `INSTALL.txt`([미리 보기](docs/INSTALL.txt))를 참고하세요.

이전 이름인 EON-Vari mu DSP와 플러그인 식별자 및 파라미터 ID가 같아 기존 세션과 호환됩니다. 두 버전이 충돌하지 않도록 MU-12Z를 설치하기 전에 기존 `EON-Vari mu DSP` 파일을 삭제하세요.

## DSP 아키텍처

- **Vari-mu 다이내믹스 (`Source/DSP/Compressor.cpp`)**: 인과적(causal) 피드백 또는 피드포워드 디텍션, 사이드체인 하이패스 필터(20–500 Hz), 예측 룩어헤드(피드포워드 모드 전용, 0–20 ms), Fairchild 스타일 타임 상수 6종 및 커스텀 Attack/Release, 독립 L/R·Linked 스테레오·Lateral/Vertical(M/S) 채널 링크를 지원하는 로그 도메인 소프트-니 컴프레서입니다.
- **진공관 스테이지 (`Source/DSP/TriodeStage.cpp`, `Source/DSP/TubeSaturator.cpp`)**: 물리 모델링 기반 12AX7 공통 캐소드 WDF 3극관(느린 캐소드 새그 바이어스 추적과 샘플 단위 GR-to-grid-bias vari-mu 커플링을 갖춘 Newton-Raphson 기반 Koren 플레이트 모델)과 선택적 ADAA를 지원하는 레벨 매칭 고속 웨이브셰이퍼 중 선택할 수 있습니다.
- **출력 아이언 (`Source/DSP/TransformerStage.h`)**: 오버샘플링 도메인 내부에서 동작하는 선택적 출력 트랜스포머 모델로, 저역대 무게감(150 Hz 로우 셸프), 완만한 홀수 코어 새추레이션, 초고역 권선 롤오프(19 kHz 하이 셸프)를 결합합니다.
- **오버샘플링 및 위상 정렬 (`Source/PluginProcessor.cpp`)**: 1x, 2x, 4x, 8x 등리플(equiripple) 선형 위상 FIR 하프밴드 오버샘플링을 제공하며, 오버샘플링 레이트에서 패딩하여 정확한 정수 기본 샘플 레이턴시로 맞춥니다. 이에 대응하는 드라이 딜레이 라인을 통해 콤 필터링 없는 패럴렐 `Mix`와 레이턴시 보상 `Bypass`를 구현합니다.

## 포맷 및 요구 사항

- macOS (CMake + Xcode Command Line Tools 기반 Apple Silicon / Intel): AU (`aufx / Eonc / EEFL`), VST3, Standalone
- Windows x64 (CMake + Visual Studio): VST3, Standalone
- Mono (`1-1`) 및 Stereo (`2-2`) 버스
- CMake 3.22+ 및 C++20 컴파일러

## 컨트롤

| 섹션 | 컨트롤 | 기능 |
| --- | --- | --- |
| **Hero** | INPUT | 프리 컴프레서 / 진공관 입력 게인 (`-24.0` ~ `+24.0 dB`) |
| | THRESHOLD | 컴프레션 개시 레벨 (`-60.0` ~ `0.0 dB`) |
| | GAIN REDUCTION | 중앙 대형 미터. 항상 전체 게인 리덕션을 표시하며, 아래 PEAK 수치는 클릭하면 초기화 |
| | TIME CONSTANT | `C`(커스텀 어택/릴리스) 또는 Fairchild 프리셋 `1`–`6`, 7단 로터리 |
| | OUTPUT | 최종 메이크업 트림 (`-24.0` ~ `+24.0 dB`) |
| **Compressor** | RATIO | 컴프레션 기울기 (`1.0:1` ~ `20.0:1`) |
| | ATTACK | 엔벨로프 상승 시간 (`0.1` ~ `100.0 ms`, Custom 타임 상수에서 활성) |
| | RELEASE | 엔벨로프 회복 시간 (`10` ~ `1000 ms`, Custom 타임 상수에서 활성) |
| | KNEE | 소프트-니 폭 (`0.0` ~ `24.0 dB`) |
| **Tube Stage** | DRIVE | 진공관 스테이지 그리드 드라이브 (`0.0` ~ `24.0 dB`) |
| | BIAS | 캐소드 정지 동작점 (`0%` cold/odd ~ `100%` hot/even) |
| | HARMONICS | 2차 / 3차 배음 밸런스 (`0%` ~ `100%`) |
| | BRIGHTNESS | 포스트 진공관 스펙트럼 틸트 (`0%` ~ `100%`) |
| | MIX | 레이턴시 정렬 드라이/웻 패럴렐 블렌드 (`0%` ~ `100%`) |
| **하단 스위치** | DETECTOR | `FEEDBACK`(vari-mu) 또는 `FORWARD`(피드포워드) 사이드체인 토폴로지 |
| | CIRCUIT | `TUBE`(WDF 3극관 모델) 또는 `FAST`(웨이브셰이퍼) |
| | IRON | 출력 트랜스포머 스테이지 (`Off` / `On`) |
| | LINK | `L/R`, `LINKED`, `L/V`(Lateral/Vertical, M/S) 디텍터 링크 |
| | O/SAMPLE | 선형 위상 FIR 오버샘플링 배율 (`1x`, `2x`, `4x`, `8x`) |
| | METER | 좌우 VU 미터 쌍의 표시 항목 (`IN`, `OUT`, `GR`) |
| | BYPASS | 레이턴시 보상 하드웨어 바이패스. 레버가 `IN`일 때 램프가 켜짐 |
| **하단 트림** | S-CHAIN HPF | 디텍터 사이드체인 하이패스 컷오프 (`20` ~ `500 Hz`) |
| | LOOK AHEAD | 예측 디텍터 지연 (`0.0` ~ `20.0 ms`, 피드포워드 모드 전용) |
| **Toolbar** | `‹` `›` | 내장 팩토리 프리셋 7종 순차 탐색 |
| | 프리셋 이름 | 클릭하면 프리셋 메뉴: 팩토리/사용자 프리셋, Save As, Delete, 폴더 열기 |
| | UNDO / REDO | 제스처 단위 상태 실행 취소/다시 실행 |
| | A / B / COPY TO | 두 설정 비교. 켜진 버튼이 활성 슬롯이며, COPY TO는 활성 설정을 반대쪽에 복사 |
| | SCALE | 에디터 창 배율 (`90%`, `100%`, `110%`, `125%`) |

노브를 더블클릭하면 기본값으로 초기화되며, `Shift` 키를 누른 채 드래그하면 미세 조정이 가능합니다. 수치 표시부를 클릭해 정확한 값을 직접 입력할 수도 있습니다. 스위치는 클릭하면 전환되고, 로터리 스위치는 원하는 위치의 글자를 클릭하거나 드래그합니다.

사용자 프리셋은 `EON Audio/MU-12Z/Presets/*.xml`에 저장됩니다(macOS `~/Library`, Windows `%APPDATA%` 아래).

## 빌드 및 테스트

로컬 체크아웃을 찾는 대신 고정된 JUCE 9.0.2 릴리스를 CMake가 자동으로 내려받도록 `-DJUCE_DIR=`(빈 값)을 전달합니다.

```sh
cmake -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=
cmake --build build-release --target eonchild_VST3 eonchild_AU eonchild_Standalone --parallel 8
cmake --build build-release --target \
  eonchild_DspTest eonchild_CompressorTest eonchild_CompressorProgramTest \
  eonchild_CompressorFeedbackTest eonchild_TriodeBiasProgramTest eonchild_KorenSlopeTest \
  eonchild_DryDelayLineTest eonchild_SaturatorTest eonchild_ProcessorTest \
  eonchild_TriodePolarityTest eonchild_HostBypassTest eonchild_FeedbackRatioTest \
  eonchild_VariMuThumpTest eonchild_BlockSizeInvarianceTest eonchild_MixAlignmentTest \
  eonchild_PresetManagerTest \
  --parallel 8
ctest --test-dir build-release --output-on-failure
```

오프라인 UI 스냅샷 렌더링(`docs/mu-12z-ui.png` 생성에 사용):

```sh
cmake --build build-release --target eonchild_EditorSnapshot --parallel 8
./build-release/eonchild_EditorSnapshot docs/mu-12z-ui.png 1180 820
```

macOS ZIP 패키징 및 `~/Library/Audio/Plug-Ins` 설치 방법은 [Packaging/README.md](Packaging/README.md)와 `scripts/package_macos.sh`를 참고하시기 바랍니다.

## 검증

`0.1.0`에서 검증된 결과입니다. `ctest`는 하드웨어 패널 UI 빌드(Linux, GCC 13)에서 실행했고, `pluginval`과 `auval`은 이 UI로 바뀐 뒤 아직 다시 실행하지 않았습니다.

- **오프라인 DSP 및 프로세서 테스트 스위트 (`ctest`)**: `16/16` 통과 (WDF 정상성, Koren 기울기, 3극관 극성 및 바이어스 커플링, 컴프레서 피드포워드/피드백 및 레이시오 정확도, 프로그램 타이밍, 드라이 딜레이 라인, 믹스 위상 정렬, 블록 크기 불변성, vari-mu thump, 호스트 바이패스, 레이턴시 보고, VU 캘리브레이션/발리스틱, 사용자 프리셋 저장/불러오기).
- **VST3 (`pluginval --strictness-level 10`)**: 통과.
- **AU (`pluginval --strictness-level 10`)**: 통과.
- **Apple Audio Unit 검증 (`auval -v aufx Eonc EEFL`)**: 이름 변경 전 빌드에서 통과. MU-12Z 빌드로는 아직 다시 실행하지 않았습니다.

이 빌드에 대한 실제 DAW 호스트 로드 및 청음 검증은 라이브 DAW 세션에서 테스트하기 전까지 미검증 상태입니다.

## 라이선스 및 서드파티 의존성

MU-12Z는 GNU Affero General Public License v3.0(AGPLv3) 라이선스 하에 배포됩니다. 자세한 내용은 [LICENSE](LICENSE)를 참고하시기 바랍니다.

CMake로 내려받는 빌드 의존성:

- **JUCE 9.0.2** (`CMakeLists.txt`에 아카이브 고정; GNU AGPLv3 라이선스 하에 사용)
- **`eon-platform` (`v0.1.8`)** (`cmake/Platform.cmake`에 고정)
- **`melatonin_inspector`** (MIT; Debug 빌드에만 링크되며 Release 번들에서는 제외)

번들 글꼴: **Jost** Medium/SemiBold ([SIL Open Font License 1.1](Assets/Fonts/OFL.txt)).

## 알려진 제한 사항

- 현재 `THIRD_PARTY_NOTICES.md` 파일이 없습니다.
- 로컬 빌드는 ad-hoc 서명만 적용되어 있으며 Apple Developer ID 공증은 되어 있지 않습니다.
- `antiAlias` 파라미터(`Fast` 회로 모델의 `Oversampling` / `ADAA` 선택)는 메인 페이스플레이트 대신 DAW 오토메이션 및 프리셋을 통해 노출됩니다.
- 업데이트된 페이스플레이트에 대한 실제 DAW 호스트 로드 및 청음 검증이 남아 있습니다.
- Windows 빌드는 GitHub Actions에서 생성되며, 실제 Windows DAW에서는 아직 검증되지 않았습니다.
- Linux, AAX 패키징은 포함되어 있지 않습니다.
