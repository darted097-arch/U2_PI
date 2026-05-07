***
# INTERFACE(GatewayPc) - 소스 파일
## 참고사항
1. 비주얼 스튜디오 2008을 사용하여 코딩
2. 기존 PI프로그램을 FROMPMS로 변경하여 사용하였다.

***

# PMS_INTERFACE - 실행 파일
## 사용방법
1. c:\ 에 폴더를 복사한다
2. 소스파일에서 실행파일을 붙여넣는다
3. 윈도우 서비스에 등록한다 (PmsInterface_SVC.exe --install)
4. 업데이트시 서비스 정지 후 실행파일을 복사하고 다시 서비스 재실행
5. bat파일로 서비스 시작, 정지, 재시작을 할수 있게 만들어둠


***
## update history
### 21년 3분기
- ERDS(RS232) 통신의 한계로 데이터 추가가 어려움
- 시리얼 통신을 랜 통신으로 변경
- 최소한의 수정을 위하여 기존 PI 프로그램을 이용하여 ERDS 프로그램으로 변경 사용
- 현재 프로그램과 TOKINS 프로그램을 shared memory로 연결하여 데이터 전송
- 기존데이터 2~300개 -> 약 2000개(최대 2500개)의 데이터를 전송 가능
- udp데이터 수신 -> shared memory 저장

### 22년 6월 27일
- .cvs저장하는거 주석처리함
- ErdsData.status = 1 만드는 부분 다시봐야함

### 22년 6월 28일
- 빌드시 SHM_TEST 프로젝트로 프로그램 open, CppWindowsService와 SHM_TEST를 각각 빌드한다
- CppWindowsService => 서비스 프로그램
- SHM_TEST => UI 프로그램