# 별빛 회수반 플레이타임

## 측정 조건

Unreal Engine 5.7의 실제 `Lvl_Starlight` 맵에서 [NaturalRun](../Source/TPSProject/Starlight/StarlightNaturalRun.cpp)을 실행했다. 타이틀에서 출발해 보유·누적 에너지가 모두 0인지 검사한다. 자동 플레이어가 정해진 순서로 이동하고 조준하며, 좌클릭 입력으로 결정을 깬다. 조각에 접근해 회수하고 보급기에서 E를 누르며, 연구 메뉴에서 구매할 수 있는 강화만 선택한다. 에너지 지급, 순간이동, 강제 개방은 사용하지 않는다.

시간은 오프닝이 끝나 조작이 가능해진 시점부터 핵이 파괴되는 순간까지의 **게임 내 경과 시간**이다. 연구, 이동, 보급, 장전이 포함된다. 결과 화면까지 기다려 완료 여부를 확인한다. 아래 두 실행은 렌더링과 오디오를 끄고 고정 시간 간격으로 시뮬레이션했다. 실제 사용자의 첫 플레이 시간은 탐색이나 강화 선택에 따라 달라질 수 있다.

| 누적 도달 시점 | 초당 30프레임 | 초당 60프레임 |
| --- | ---: | ---: |
| 첫 구매 · 자력 회수 | 0:12 | 0:12 |
| 정비 광맥 · 40 | 0:52 | 0:51 |
| 온실 개방 시작 · 200 | 3:14 | 3:09 |
| 온실 상층 광맥 · 500 | 4:55 | 4:49 |
| 발전실 개방 시작 · 1,200 | 7:44 | 7:30 |
| 보호막 해제 · 3,000 | 11:07 | 11:03 |
| 핵 파괴 | **11:17** | **11:24** |

두 실행 모두 23종을 합계 44회 강화했다. 시간은 초 단위로 반올림했으며 화면의 초 표시는 버림 처리한다.

| 완료 시점 | 조각 회수량 | 자동 생산량 | 누적 에너지 | 연구 비용 | 잔액 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 30 fps | 1,806 | 1,232 | 3,038 | 2,459 | 579 |
| 60 fps | 1,844 | 1,231 | 3,075 | 2,459 | 616 |

테스트는 각 단계에서 조각 회수량과 자동 생산량의 합, 보유량과 지출의 합이 모두 누적 에너지와 같은지 확인한다. 뿌리 충격, 링 공명 보상, 과충전, 셀 재생, 연구 23종 구매, 문 개방과 엔딩을 확인한다.

## 렌더링을 켠 추가 검증

같은 맵을 1280×720, 고정 24fps로 화면 밖에서 렌더링하며 한 번 더 완주했다. 온실은 193.46초, 발전실은 448.84초에 개방을 시작했다. 642.14초에 보호막이 해제됐고 654.69초에 핵을 파괴했다. 조각 117개에서 1,911을 회수했고 자동 생산으로 1,162를 더 얻었다. 세 실행에서 기록한 평균 완주 시간은 게임 내 시계로 약 11분 12초다.

![핵 결정 회수 완료 화면. 누적 에너지 3,073, 작업 시간 10분 54초](Recovery-End.png)

## 제출 빌드 재검증

소스를 묶어 컴파일한 제출 빌드로 30fps에서 한 번 더 실행했다. 온실 개방 3분 14초, 발전실 개방 7분 38초, 보호막 해제 11분 12초, 핵 파괴 11분 23초를 기록했다. 조각 124개로 1,884를 회수했고 자동 생산량은 1,247이었다. 누적 3,131 중 2,459를 연구에 써서 잔액은 672였다.

최종 밸런스를 적용한 네 번의 완주 시간은 654.69~684.06초이며 평균은 약 **11분 15초**다. 임계 공명과 에너지 복제 확률, 이동 및 회수 시점에 따라 실행마다 결과가 달라진다.

## 재현 방법

Windows에서 에디터 모듈을 빌드한 뒤 프로젝트 루트에서 PowerShell로 실행한다. 엔진 설치 위치에 맞게 첫 줄을 조정한다.

```powershell
$editor = "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$project = (Resolve-Path .\TPSProject.uproject).Path
foreach ($fps in 30, 60) {
    & $editor $project /Game/Starlight/Lvl_Starlight -game -unattended -nop4 -nosplash -nullrhi -nosound -deterministic "-fps=$fps" -NoZenAutoLaunch -ddc=InstalledNoZenLocalFallback "-ExecCmds=Automation RunTests TPSProject.Starlight.NaturalRun" "-TestExit=Automation Test Queue Empty" "-ReportExportPath=$PWD\Saved\Recovery${fps}Report" "-abslog=$PWD\Saved\Logs\Recovery$fps.log"
    $report = Get-Content "$PWD\Saved\Recovery${fps}Report\index.json" -Raw | ConvertFrom-Json
    if ($LASTEXITCODE -ne 0 -or $report.succeeded -ne 1 -or $report.failed -ne 0) { throw "NaturalRun failed at $fps fps" }
    Select-String -Path "Saved\Logs\Recovery$fps.log" -Pattern "LogTemp: Display: RecoveryRun"
}
```

기존 연출·경계값 검사용 `MilestoneFixtures`는 필요한 누적값을 직접 설정하므로 플레이타임 측정에서 제외한다.
