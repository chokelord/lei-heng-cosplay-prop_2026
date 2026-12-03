# 하드웨어–소프트웨어 아키텍처 (2버튼 최종 코드 기준)

```mermaid
stateDiagram-v2
  [*] --> Ready: DFPlayer 초기화 성공
  [*] --> InitFailed: DFPlayer 초기화 실패
  InitFailed --> InitFailed: 스케치 무한 대기
  Ready --> PendingB1: B1 단독 안정 입력
  Ready --> PendingB2: B2 단독 안정 입력
  PendingB1 --> Reload: 90ms 전 조합 입력
  PendingB2 --> Reload: 90ms 전 조합 입력
  PendingB1 --> Ultimate: 90ms 경과
  PendingB2 --> NextSkill: 90ms 경과
  Reload --> WaitRelease: 재장전 1회
  WaitRelease --> Ready: 두 버튼 모두 해제
  Ultimate --> Ready: 재생 요청
  NextSkill --> Ready: 인덱스 갱신
```

위 다이어그램은 **의도된 로직의 개략화**다. 실제 `loop()`의 시간 경계/버튼 연속 조작에서 상태가 정확히 이와 일치하는지는 추가 테스트 필요.

## 데이터 흐름

버튼 풀업 입력(`LOW` = 눌림) → 25ms 디바운스 → 에지 탐지 → 90ms 동시 입력 판정 → 트랙번호 선택 → UART 재생 명령 → DFPlayer 디코딩 → 스피커. `Serial.print`는 디버깅용, 실제 재생 성공 피드백 센서가 아니다.

## 최종 전환으로 인한 범위 축소

3버튼 버전의 B3 선택/복합 재장전은 삭제되었고, 2버튼 코드에서는 B2가 4개 번호 순환, B1+B2가 재장전이다. 과거 코드에는 모듈이 연결되지 않아도 키보드 시뮬레이션을 지속하는 `dfReady` 경로가 있으나 최종 2버튼 코드에는 없다. 혼동해 기재하지 말 것.
