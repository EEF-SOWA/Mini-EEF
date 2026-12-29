# Mini-EEF

**한국어** | [English](README.en.md)

Mini-EEF는 EON Audio가 JUCE로 개발한 폴리포닉 버추얼 아날로그(VA) 신시사이저입니다. 대역 제한(band-limited) 오실레이터 4개, 보이스당 최대 8유니즌 레이어, 전용 엔벨로프를 갖춘 멀티모드 필터, 4슬롯 모듈레이션 매트릭스, 그리고 딜레이·코러스·리버브를 한 화면에 담았습니다.

![Mini-EEF 리디자인 패널](docs/mini-eef-ui.png)

2026년 12월 리디자인: 라이트 알루미늄 섀시와 다크 리세스 베이, OSC 1 히어로 노브, 헤더 아래 SIGNAL SPINE으로 신호 경로와 오실레이터 상태를 한눈에 확인합니다.

## 다운로드

**[최신 릴리스 다운로드](https://github.com/EEF-SOWA/Mini-EEF/releases/latest)**

| 플랫폼 | 파일 | 포맷 |
| --- | --- | --- |
| macOS (Apple silicon, macOS 15 이상) | `Mini-EEF-macOS.zip` | VST3, AU, Standalone |
| Windows x64 | `Mini-EEF-Windows-x64.zip` | VST3, Standalone |

설치 방법은 ZIP에 들어 있는 `INSTALL.txt`를 참고하세요. macOS 빌드는 ad-hoc 서명만 되어 있고 공증되지 않아 처음 실행할 때 차단될 수 있습니다. Windows 빌드는 GitHub Actions에서 자동으로 빌드하며, DAW에서 테스트하지 않았습니다.

현재 호스트에서는 `EEF-JP8000`이라는 이름으로 표시됩니다.

## 포맷 및 요구 사항

- macOS(주요 플랫폼), Windows x64(테스트하지 않음)
- VST3, AU, Standalone
- CMake 3.22 이상 및 C++20 컴파일러(Xcode Command Line Tools)
- JUCE 8.0.14(로컬 경로를 지정하지 않으면 CMake가 자동 다운로드)
- Python 3(선택 사항, 수치 DSP 테스트 실행용)

기본 빌드는 현재 빌드 머신의 아키텍처와 macOS 버전을 대상으로 합니다. 다른 대상을 빌드하려면 `CMAKE_OSX_ARCHITECTURES`와 `CMAKE_OSX_DEPLOYMENT_TARGET`을 지정하세요.

## 컨트롤

| 섹션 | 컨트롤 |
| --- | --- |
| Oscillator 1 | Wave, Level, Coarse(±24 st), Fine(±100 ct), Phase, Pan, Pulse Width |
| OSC 2, 3, 4 | 컴팩트 행으로 배치된 동일 컨트롤. 오실레이터 레벨이 0보다 크면 SIGNAL SPINE의 OSC 1–4 핍이 점등됩니다 |
| Voice, Unison, Mix | Poly/Mono, 유니즌 1~8레이어, Detune, Spread, Phase, Drift, Voice Variance, Noise, Sub, Sync, AM Depth |
| Amp Envelope, Filter Envelope | 각 Attack, Decay, Sustain, Release, Amp Curve, 바이폴라 Filter Amount |
| Filter, Output | LPF, HPF, BPF 또는 LPF24, Cutoff, Resonance, Filter Drive, Drive 커브 및 양, Amp Saturation, Output |
| Modulation | LFO 파형, Rate, Cutoff/Pitch 깊이, Velocity, 매트릭스 Amount 4개 |
| Global FX | Wet, Delay Time/Feedback/Width, Chorus Depth/Rate/Mix, Reverb Mix/Modulation |
| Header | 실시간 값 리드아웃, 오버샘플링 품질(1x, 2x, 4x, 8x), 팩토리 패치, INIT, SAVE, LOAD, 피크 홀드·클립 래치 출력 미터 |

헤더 아래 SIGNAL SPINE은 `OSC 1–4 → FILTER → AMP → FX → DRIVE → OUT` 신호 경로와 오실레이터 레벨 > 0 상태를 보여줍니다. 출력 미터를 클릭하면 클립 래치가 해제됩니다.

다이얼에 포인터를 올리면 상단 헤더에 값이 표시됩니다. 드래그하는 동안에는 다이얼 자체의 캡션에도 값이 표시됩니다. 다이얼을 더블 클릭하면 기본값으로 초기화됩니다.

## 아키텍처

| 구성 요소 | 구현 |
| --- | --- |
| 보이스 | 16보이스, 샘플 오프셋 노트 온/오프, 피치 벤드(±2 st), CC64 서스테인 지원 |
| 오실레이터 | Saw, Square, Triangle, Sine, Analog. Saw와 Square 에지는 BLEP 스텝 잔차 테이블로 대역 제한 |
| 필터 | 입력 드라이브를 포함한 보이스별 TPT 상태 변수 필터(SVF) |
| 모듈레이션 매트릭스 | 소스: LFO, Amp Envelope, Velocity, Oscillator 1, Filter Envelope. 대상: Pitch, Cutoff, Amp, Oscillator 2 FM, PWM |
| 신호 경로 | Oscillators > Filter > Amp > Chorus, Delay, Reverb > Drive > Amp Saturation > Soft Limiter |
| 오버샘플링 | Drive, Saturation, Limiter 단에 적용 |
| 오디오 스레드 | `processBlock` 내 힙 할당·락·파일 접근·UI 호출 없음 |

전체 설계 문서는 [`DESIGN.md`](DESIGN.md)(한국어)에 있습니다.

## 프리셋

PATCH 메뉴에는 Init을 포함해 34개의 팩토리 프리셋이 들어 있습니다. 동일한 프리셋이 `Presets/` 디렉터리에 `.eonpreset` 파일로 저장되어 있으며, SAVE와 LOAD도 같은 포맷을 사용합니다. Init은 모든 파라미터를 기본값으로 되돌립니다.

팩토리 프리셋을 수정한 뒤에는 다음 명령으로 파일을 다시 내보내세요:

```sh
cmake --build Build --target EonMiniEEF_FactoryPresetExport
Build/EonMiniEEF_FactoryPresetExport
```

## 빌드 및 테스트

```sh
cmake -B Build -DCMAKE_BUILD_TYPE=Release
cmake --build Build --parallel 4
ctest --test-dir Build --output-on-failure
```

오프라인으로 빌드하려면 첫 번째 명령에 `-DJUCE_SOURCE_DIR=/path/to/JUCE`를 추가하세요. 빌드된 플러그인은 `Build/EonMiniEEF_artefacts/Release/`에 생성되며 자동으로 설치되지 않습니다. 필요한 번들을 복사해 설치하세요:

```sh
cp -R Build/EonMiniEEF_artefacts/Release/VST3/EEF-JP8000.vst3 ~/Library/Audio/Plug-Ins/VST3/
cp -R Build/EonMiniEEF_artefacts/Release/AU/EEF-JP8000.component ~/Library/Audio/Plug-Ins/Components/
```

포맷 검증 명령입니다. `auval`은 먼저 AU 번들이 설치되어 있어야 합니다:

```sh
pluginval --strictness-level 10 --validate Build/EonMiniEEF_artefacts/Release/VST3/EEF-JP8000.vst3
auval -v aumu MnEf EEFL
```

지원되는 임의 크기로 패널 이미지를 렌더링하려면:

```sh
Build/EonMiniEEF_UISnapshotAt 1320 860 panel.png
```

## 검증 결과

2026-12-27 기준, macOS 15.8(Apple M1 Pro, `arm64`) 로컬 Release 빌드에서 확인했습니다:

| 항목 | 결과 |
| --- | --- |
| CTest: 프리셋 상태 및 오디오, 실시간 계약, 수치 DSP, 파형 배음, MIDI, 에디터 레이아웃 | 6 / 6 통과 |
| `pluginval` 1.0.4, strictness 10, VST3 | 통과 |
| `pluginval` 1.0.4, strictness 10, AU | 통과 |
| `auval -v aumu MnEf EEFL` | 통과 |

위 검증에는 실제 DAW 세션 테스트와 청음 테스트는 포함되어 있지 않습니다.

## 라이선스

Mini-EEF는 GNU General Public License v3.0에 따라 배포되는 자유 소프트웨어입니다. 자세한 내용은 [`LICENSE`](LICENSE)를 참고하세요. JUCE 8은 이 저장소에 포함되어 있지 않으며 CMake가 내려받아 AGPLv3 옵션으로 사용합니다. UI에는 IBM Plex Sans가 SIL OFL 1.1에 따라 포함되어 있으며, 라이선스 전문은 패키지와 `Assets/Fonts/OFL.txt`에 들어 있습니다.

## 알려진 제한 사항

- 배포 빌드는 Apple Developer ID로 서명되지 않았으며 공증(notarization)도 받지 않았습니다.
- 매트릭스 소스/대상, LFO 싱크 및 박자 분할, 필터 키 트래킹은 패널 컨트롤이 없습니다. 호스트 오토메이션이나 프리셋으로 설정할 수 있습니다.
- 세션에서 다른 사운드를 복원하더라도 에디터를 처음 열 때 PATCH 메뉴는 Init을 표시합니다.
- 애프터터치, MIDI Learn 및 기타 MIDI CC 매핑은 지원하지 않습니다.
- Windows 및 Linux 빌드는 검증되지 않았으며 AAX는 포함되지 않습니다.
