/****************************** Module Header ******************************\
* Module Name:  SampleService.cpp
* Project:      CppWindowsService
* Copyright (c) Microsoft Corporation.
* 
* Provides a sample service class that derives from the service base class - 
* CServiceBase. The sample service logs the service start and stop 
* information to the Application event log, and shows how to run the main 
* function of the service in a thread pool worker thread.
* 
* This source is subject to the Microsoft Public License.
* See http://www.microsoft.com/en-us/openness/resources/licenses.aspx#MPL.
* All other rights reserved.
* 
* THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF ANY KIND, 
* EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE IMPLIED 
* WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A PARTICULAR PURPOSE.
\***************************************************************************/

#pragma region Includes
#include <afxwin.h>
#include <afxdisp.h>

#include "PItoHostCommType.h"
#include "PItoHostCommSvc.h"
#include "PItoHostCommSysInfo.h"

#include "SampleService.h"
#include "ThreadPool.h"
#include "Util.h"
#include "SHM.h"
#include "MySocket.h"
#include "Data.h"

#include <map>
#include <time.h>
#include <direct.h>
#pragma endregion

using namespace std;

/////////////////////////////////////////////////////////////////////////////
// local functions
bool CommFunc(CMySocket sock);
void CommStatusCheck(int No);

int recvData(CMySocket sock, void *data, unsigned int len);
int recvSvcData(CMySocket Sock, void *data, unsigned int len);

u_short Checksum(u_char *packet, int nSize);
float ntohf(float netfloat);

bool getInitData();
bool WritePIDataFile(char datetime[]);

void DeleteOldFiles();
float RealToFloat(char *chReal);

// ujson add gloval function
void parseTagID(char *buf, int bufLen);
void GetErdsPID();

/////////////////////////////////////////////////////////////////////////////
// define
#define MAXDATA 102400
#define SHMMAX 25000
#define MAXTHREAD 4
// global variable
typedef struct{
	char comm[1];
	char fill1[2];
	char pid[8];
	char fill2[6];
	char fmt[2];
	char fill3[5];
	char descript[30];
	char fill4[26];
}ERDSPID;
ERDSPID ErdsPid;

typedef struct{
	int comm_check;
	int status;
	int length;
	char data[25000];
}ERDSDATA;
ERDSDATA ErdsData, *pErdsData;

CSHM  simple_shm, simple_shm2;
DATA  gData, *ptrSHM;

map<string, int> erdsMap;
map<string, int> ::iterator erds_Pos;
map<string, string> AllMap;
map<string, string> ::iterator map_Pos;
char erdsLen[2500]; // 각 데이터 길이
int erdsMemLen[2500]; // 각 데이터 메모리 위치 저장

bool file_save_flag = false;

extern struct in_addr	g_latest_addr;		// 가장 최근에 수신한 데이터의 주소

// ujson add global variable
bool existTagId = false;
int rcvTagIDOK = 0;  // 0 : no exist tag Id, 1 : reciving tag Id, 2 : exist Tag Id
int rcvTagIDNum = 0;
int totalRcvTagIDNum = 0;
int sendTimer = 30;
bool rcvDataStart = false;
char rcvTotalData[MAXDATA];
char rcvOldTotalData[MAXDATA];
int totalCopyData = 0;
int maxDataRcv = 0;
int curDataRcv = 0;
bool bDataCopyFirst = false;

char eData[MAXDATA];

int nReTry = 0;

/////////////////////////////////////////////////////////////////////////////
CSampleService::CSampleService(PWSTR pszServiceName, 
                               BOOL fCanStop, 
                               BOOL fCanShutdown, 
                               BOOL fCanPauseContinue)
: CServiceBase(pszServiceName, fCanStop, fCanShutdown, fCanPauseContinue)
{
    m_fStopping = FALSE;

    // Create a manual-reset event that is not signaled at first to indicate 
    // the stopped signal of the service.
	for (int i = 0; i < 4; i++) 
	{
		m_hStoppedEvent[i] = CreateEvent(NULL, TRUE, FALSE, NULL);
		if (m_hStoppedEvent[i] == NULL)
		{
			throw GetLastError();
		}
	}
}


CSampleService::~CSampleService(void)
{
	for (int i = 0; i < 4; i++) 
	{
		if (m_hStoppedEvent[i])
		{
			CloseHandle(m_hStoppedEvent[i]);
			m_hStoppedEvent[i] = NULL;
		}
    }
}


//
//   FUNCTION: CSampleService::OnStart(DWORD, LPWSTR *)
//
//   PURPOSE: The function is executed when a Start command is sent to the 
//   service by the SCM or when the operating system starts (for a service 
//   that starts automatically). It specifies actions to take when the 
//   service starts. In this code sample, OnStart logs a service-start 
//   message to the Application log, and queues the main service function for 
//   execution in a thread pool worker thread.
//
//   PARAMETERS:
//   * dwArgc   - number of command line arguments
//   * lpszArgv - array of command line arguments
//
//   NOTE: A service application is designed to be long running. Therefore, 
//   it usually polls or monitors something in the system. The monitoring is 
//   set up in the OnStart method. However, OnStart does not actually do the 
//   monitoring. The OnStart method must return to the operating system after 
//   the service's operation has begun. It must not loop forever or block. To 
//   set up a simple monitoring mechanism, one general solution is to create 
//   a timer in OnStart. The timer would then raise events in your code 
//   periodically, at which time your service could do its monitoring. The 
//   other solution is to spawn a new thread to perform the main service 
//   functions, which is demonstrated in this code sample.
//
void CSampleService::OnStart(DWORD dwArgc, LPWSTR *lpszArgv)
{
	char msg[256];

    // Log a service start message to the Application log.
    WriteEventLogEntry(L"PmsHostDataReceiver in OnStart", 
        EVENTLOG_INFORMATION_TYPE);

	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
	// Shared Memory 초기화
	wchar_t *shm_name = L"Global\\SIMPLEDATA";
	ptrSHM = (DATA *)(simple_shm.Open(shm_name, sizeof(DATA))); 

	wchar_t *shm_name2 = L"Global\\ERDSDATA";
	pErdsData = (ERDSDATA *)simple_shm2.Open(shm_name2, sizeof(ERDSDATA));

	ErdsData.status = 1; // 0이면 TOKINS에서 데이터 송신, 1이면 아무것도 안함
	memset(ErdsData.data, 0x00, sizeof(ErdsData.data));
	ErdsData.length = 0;
	memcpy((char *)pErdsData, (char *)&ErdsData, sizeof(ERDSDATA));

	// Init Data 초기화
	if (false == getInitData()) {
		CUtil::writeLog(0, msg, "getInitData() error... Service error .. exit !!"); 
		CUtil::addmessage(1, msg); CUtil::addmessage(2, msg); CUtil::addmessage(3, msg);
		OnStop();
	}

	GetErdsPID();

	// Init Data SHM에 저장
	ptrSHM->remove_interval = gData.remove_interval;
	ptrSHM->select_timeout = gData.select_timeout;
	ptrSHM->debuglogging_skip = gData.debuglogging_skip;
	strcpy(ptrSHM->pi_filepath, gData.pi_filepath);
	
	strcpy(ptrSHM->hostInfo[0].hostIP, gData.hostInfo[0].hostIP);
	strcpy(ptrSHM->hostInfo[0].hostName, gData.hostInfo[0].hostName);
	ptrSHM->hostInfo[0].hostPortID = gData.hostInfo[0].hostPortID;

	strcpy(ptrSHM->hostInfo[1].hostIP, gData.hostInfo[1].hostIP);
	strcpy(ptrSHM->hostInfo[1].hostName, gData.hostInfo[1].hostName);
	ptrSHM->hostInfo[1].hostPortID = gData.hostInfo[1].hostPortID;

	// 
	ptrSHM->hostInfo[0].CommStatus = false;
	ptrSHM->hostInfo[1].CommStatus = false;
	ptrSHM->filesaveInfo.CommStatus = false;

	sprintf(ptrSHM->hostInfo[0].datetime, "00/00/00 00:00:00");
	sprintf(ptrSHM->hostInfo[1].datetime, "00/00/00 00:00:00");
	sprintf(ptrSHM->filesaveInfo.datetime, "00/00/00 00:00:00");

	// 통신 Thread 초기화
    CThreadPool::QueueUserWorkItem(&CSampleService::PiDataRcv_Thread, this);
    CThreadPool::QueueUserWorkItem(&CSampleService::StatusCheck_Thread, this);
    CThreadPool::QueueUserWorkItem(&CSampleService::FileSave_Thread, this);
	CThreadPool::QueueUserWorkItem(&CSampleService::Timer_Thread, this);
	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
}

//
//   FUNCTION: CSampleService::OnStop(void)
//
//   PURPOSE: The function is executed when a Stop command is sent to the 
//   service by SCM. It specifies actions to take when a service stops 
//   running. In this code sample, OnStop logs a service-stop message to the 
//   Application log, and waits for the finish of the main service function.
//
//   COMMENTS:
//   Be sure to periodically call ReportServiceStatus() with 
//   SERVICE_STOP_PENDING if the procedure is going to take long time. 
//
void CSampleService::OnStop()
{
	char msg[256];

	// Log a service stop message to the Application log.
	WriteEventLogEntry(L"PmsHostDataReceiver in OnStop", 
        EVENTLOG_INFORMATION_TYPE);

    // Indicate that the service is stopping and wait for the finish of the 
    // main service function (ServiceWorkerThread).
    m_fStopping = TRUE;

    //if (WaitForSingleObject(m_hStoppedEvent, INFINITE) != WAIT_OBJECT_0)
    if (WaitForMultipleObjects(4, m_hStoppedEvent, TRUE, INFINITE) != WAIT_OBJECT_0)
    {
        throw GetLastError();
    }

	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
	// Shared Memory Close
	ptrSHM->hostInfo[0].CommStatus = false;
	ptrSHM->hostInfo[1].CommStatus = false;
	ptrSHM->filesaveInfo.CommStatus = false;

	sprintf(ptrSHM->hostInfo[0].datetime, "00/00/00 00:00:00");
	sprintf(ptrSHM->hostInfo[1].datetime, "00/00/00 00:00:00");
	sprintf(ptrSHM->filesaveInfo.datetime, "00/00/00 00:00:00");

	CUtil::writeLog(0, msg, "OnStop()............\n"); 
	CUtil::addmessage(1, msg); CUtil::addmessage(2, msg); CUtil::addmessage(3, msg);
	simple_shm.Close();
	// simple_shm2.Close();
	AllMap.clear();
	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

}

//
//   FUNCTION: CSampleService::ServiceWorkerThread(void)
//
//   PURPOSE: The method performs the main function of the service. It runs 
//   on a thread pool worker thread.
//

void CSampleService::PiDataRcv_Thread(void)
{
	char msg[256];

	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
	CMySocket sock;
	bool sock_enable = false;

	CUtil::writeLog(0, msg, "PiDataRcv_Thread START !!!!!!!"); 
	CUtil::addmessage(1, msg);	CUtil::addmessage(2, msg);

	while (!m_fStopping) {
		if (sock_enable) {
			if (false == CommFunc(sock))
				;//Sleep(1000);
		}
		else {
			sock_enable = sock.Create(UDP_RCV_SOCK, gData.hostInfo[0].hostPortID);
			if (sock_enable == false) {
				CUtil::writeLog(0, msg, "sock Create error [%d]", gData.hostInfo[0].hostPortID); 
				CUtil::addmessage(1, msg);	CUtil::addmessage(2, msg);

				if (!m_fStopping) Sleep(5000);
			}
		}
	}
	if (sock_enable) sock.Close();

   // Signal the stopped event.
	CUtil::writeLog(0, msg, "PiDataRcv_Thread STOP !!!!!!"); 
	CUtil::addmessage(1, msg);	CUtil::addmessage(2, msg);
	SetEvent(m_hStoppedEvent[0]);
	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

}

void CSampleService::StatusCheck_Thread(void)
{
	char msg[256];
	static uint32 count = 0;

	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
	CUtil::writeLog(3, msg, "StatusCheck_Thread START !!!!!!!");  
	CUtil::addmessage(3, msg);
	
	while (!m_fStopping) {
		CommStatusCheck(1);	// host1 Comm Status Check
		CommStatusCheck(2); // host2 Comm Status Check
		CommStatusCheck(3); // file save Status Check

		DeleteOldFiles();	// Delete Old Files
		Sleep(1000);
	}

    // Signal the stopped event.
	CUtil::writeLog(3, msg, "StatusCheck_Thread STOP !!!!!!");  
	CUtil::addmessage(3, msg);

	SetEvent(m_hStoppedEvent[1]);
	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
}

void CSampleService::FileSave_Thread(void)
{
	char msg[256];
	static uint32 count = 0;

	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
	CUtil::writeLog(3, msg, "FileSave_Thread START !!!!!!!");  
	CUtil::addmessage(3, msg);
	
	while (!m_fStopping) {

		if (++count >= 5) {

			if (ptrSHM->hostInfo[0].master == 1 &&
			0 != strcmp(ptrSHM->hostInfo[0].datetime, "00/00/00 00:00:00")) {
					file_save_flag = true;
					count = 0;
			}
			else if (ptrSHM->hostInfo[1].master == 1 &&
			0 != strcmp(ptrSHM->hostInfo[1].datetime, "00/00/00 00:00:00")) {
					file_save_flag = true;
					count = 0;
			}
			else {
				CUtil::writeLog(3, msg, "PI Rcv Data error !!!");  
				CUtil::addmessage(3, msg);
			}

		}

		Sleep(500);
	}

    // Signal the stopped event.
	CUtil::writeLog(3, msg, "FileSave_Thread STOP !!!!!!");  
	CUtil::addmessage(3, msg);

	SetEvent(m_hStoppedEvent[2]);
	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
}

// TOKINS 데이터 전송 status 변경 타이머 쓰레드
void CSampleService::Timer_Thread(void)
{
	char msg[256];
	static uint32 count = 0;
	static int tm = 0;
	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
	CUtil::writeLog(3, msg, "Timer_Thread START !!!!!!!");  
	CUtil::addmessage(3, msg);
	
	while (!m_fStopping) {
		tm++;
		// sendTimer은 PmsHostDataReceiver.ini파일에서 PI_SEND_TIMER을 변경해 준다
		// 세팅이 안되어 있을경우 기본 30초로 고정되어 있다
		//CUtil::writeLog(4, msg, "tm set %d status %d %d", sendTimer, ErdsData.status, pErdsData->status);
		if(tm >= sendTimer){ // sendTimer은
			tm = 0;
			CUtil::writeLog(4, msg, "Timer set %d", sendTimer);
			// shared memory SEND 
			// TOKINS에서 ErdsData.status가 0일경우 데이터를 송신함
			ErdsData.status = 0;
			memcpy((char *)pErdsData, (char *)&ErdsData, sizeof(ERDSDATA));
			ErdsData.status = 1;	
		}
		
		Sleep(1000); //  1초 슬립
	}

    // Signal the stopped event.
	CUtil::writeLog(4, msg, "Timer_Thread STOP !!!!!!");  
	CUtil::addmessage(4, msg);

	SetEvent(m_hStoppedEvent[3]);
	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
}

bool CommFunc(CMySocket sock)
{
	char	msg[256];
	char	hostIp[64];
	char	str[256];
	int		No;

	static uint32 _dbupdate_sec[2] = {0};

	char	rcv_buffer[32] = {0,};
	char	rcv_buffer1[4096] = {0,}; // ujson add
	int		len = 4096, rcvlen = 0;

	char rcvDate[9] = {0,}, rcvTime[9] = {0,};

	//********* recv RECORD 
//	CUtil::writeLog(0, msg, "CommFunc() --> recvData() WSAEINTR");
	rcvlen = recvData (sock, rcv_buffer1, len);

	if (rcvlen <= 0) {
		if (nReTry < 3) {
			Sleep(1500);
			nReTry++;
			return true;
		}
		sprintf(ptrSHM->hostInfo[0].datetime, "00/00/00 00:00:00");
		sprintf(ptrSHM->hostInfo[1].datetime, "00/00/00 00:00:00");

		CUtil::writeLog(0, msg, "recvData() timeout error [%d]", rcvlen); 
		CUtil::addmessage(1, msg);	CUtil::addmessage(2, msg);
		nReTry = 0;
		ErdsData.comm_check++;

		return false;
	}

	ErdsData.comm_check = 0;

//	CUtil::writeLog(0, NULL, "rcv_buffer1() = [%s] ", rcv_buffer1);
//	CUtil::writeLog(0, NULL, "rcv_buffer1() = [%x] ", rcv_buffer1[3]);

	// ujson add tag info recive
//	CUtil::writeLog(0, NULL, "rcvlen = [%d] ", rcvlen);
//	CUtil::writeLog(0, NULL, "rcvTagIDOK() = [%d] ", rcvTagIDOK);
	nReTry = 0;

	// TAG RCV 시작
	if (rcvTagIDOK == 0) {
		if (strncmp(rcv_buffer1,"TT", 2) == 0 && rcv_buffer1[3] == 0x01) {
			parseTagID(rcv_buffer1, rcvlen);
			rcvTagIDOK = 1;
			return true;
		}
		else return false;
	}
	// TAG RCV 진행 & DATA RCV
	// TAG RCV FAIL 시 처리부
	else if (rcvTagIDOK == 1) {
		if (strncmp(rcv_buffer1,"TT", 2) == 0 && rcv_buffer1[3] == 0x01) {
			rcvTagIDNum = 0;
			totalRcvTagIDNum = 0;
			CUtil::writeLog(0, NULL, "delete RCV_TAGID.txt ");
			char cmdstr[64];
			sprintf(cmdstr, "DEL C:\\PMS_INTERFACE\\RCV_TAGID.txt");
			system(cmdstr);
			parseTagID(rcv_buffer1, rcvlen);
			rcvTagIDOK = 1;
			return true;
		}
		if (strncmp(rcv_buffer1,"TT", 2) == 0) {
			//CUtil::writeLog(0, NULL, "NEXT TAG ID ");
			parseTagID(rcv_buffer1, rcvlen);
			return true;
		}
		// TAG RCV END -> DATA RCV 시작
		else if (strncmp(rcv_buffer1,"DD", 2) == 0 && rcv_buffer1[3] != 0x01) {
			rcvTagIDOK = 2;
			rcvDataStart = true;
			memset(rcvTotalData, 0x00, MAXDATA);
			totalCopyData = 0;
			memcpy(&rcvTotalData[totalCopyData], &rcv_buffer1[4], rcvlen-4);
			totalCopyData += rcvlen-4;
			curDataRcv++;

			//CUtil::writeLog(0, NULL, "DD first OK!!!");
			return true;
		}
		else return false;
	}
	else if (rcvTagIDOK == 2) {
		if (rcvDataStart == false) {
			if (strncmp(rcv_buffer1,"TT", 2) == 0 && rcv_buffer1[3] != 0x01) {
				//CUtil::writeLog(0, NULL, "RECV DATA NOT FIRST!!!!!");
				return false;
			}
			if (strncmp(rcv_buffer1,"DD", 2) == 0 && rcv_buffer1[3] != 0x01) {
				//CUtil::writeLog(0, NULL, "RECV DATA NOT FIRST!!!!!");
				return false;
			}
			else {
				rcvTagIDOK = 2;
				rcvDataStart = true;
				memset(rcvTotalData, 0x00, MAXDATA);
				totalCopyData = 0;
				memcpy(&rcvTotalData[totalCopyData], &rcv_buffer1[4], rcvlen-4);
				totalCopyData += rcvlen-4;
				curDataRcv++;

				return true;
			}
		}

		if (strncmp(rcv_buffer1,"DD", 2) == 0) {
			if (curDataRcv < maxDataRcv) {
				memcpy(&rcvTotalData[totalCopyData], &rcv_buffer1[4], rcvlen-4);
				totalCopyData += rcvlen-4;
				curDataRcv++;
				//CUtil::writeLog(0, NULL, "%x%x", rcv_buffer1[rcvlen-17], rcv_buffer1[rcvlen-18]);
				if (rcv_buffer1[rcvlen-17] == 0x45 && rcv_buffer1[rcvlen-18] == 0x45) {
					//CUtil::writeLog(0, NULL, "EEEEEEEE");
					memset(rcvTotalData, 0x00, MAXDATA);
					totalCopyData = 0;
					curDataRcv = 0;
				}
//				CUtil::writeLog(0, NULL, "33 rcv buffer = %x, %x", rcv_buffer1[rcvlen-1], rcv_buffer1[rcvlen-2]);

				//CUtil::writeLog(0, NULL, "RECV DATA totalCopyData=[%d], curDataRcv=[%d] ", totalCopyData, curDataRcv);
				return true;
			}
			else {
				memcpy(&rcvTotalData[totalCopyData], &rcv_buffer1[4], rcvlen-4);
				totalCopyData += rcvlen-4;
				memcpy(rcvDate,   &rcv_buffer1[rcvlen-8], 8);
				memcpy(rcvTime,   &rcv_buffer1[rcvlen-16], 8);

//				CUtil::writeLog(0, NULL, "22 rcv buffer = %x, %x", rcv_buffer1[rcvlen-1], rcv_buffer1[rcvlen-2]);

//				CUtil::writeLog(0, NULL, "RECV DATA END totalCopyData=[%d], curDataRcv=[%d] ", totalCopyData, curDataRcv);
//				CUtil::writeLog(0, NULL, "--> rcvTime = [%s]", rcvTime);
//				CUtil::writeLog(0, NULL, "--> rcvDate = [%s]", rcvDate);
			}
		}
		else return false;
	}

	/////////////////////////////////////////////////////////////
	// set SND IP
	/////////////////////////////////////////////////////////////
	strcpy(hostIp, ptrSHM->hostInfo[0].hostIP);

	if (strcmp(inet_ntoa(g_latest_addr), hostIp) == 0) {
		No = 1;	// Master
		ptrSHM->hostInfo[0].master = 1;

		// Slave set....	
		ptrSHM->hostInfo[1].master = 0;
		sprintf(ptrSHM->hostInfo[1].datetime, "00/00/00 00:00:00");
		_dbupdate_sec[1] = 0;
	}
	else {
		No = 2; // Master
		ptrSHM->hostInfo[1].master = 1;

		// Slave set....
		ptrSHM->hostInfo[0].master = 0;
		sprintf(ptrSHM->hostInfo[0].datetime, "00/00/00 00:00:00");
		_dbupdate_sec[0] = 0;
	}

	/////////////////////////////////////////////////////////////
	// 파일저장 TIME CHECK
	char tmp_datetime[32];
	memset(tmp_datetime, 0, 32);
	sprintf(tmp_datetime, "%s %s", rcvDate, rcvTime);

	if (strcmp(tmp_datetime, ptrSHM->hostInfo[No - 1].datetime) != 0) {
		CUtil::writeLog(No, msg, "new date_time [%s][%s]", tmp_datetime, ptrSHM->hostInfo[No - 1].datetime); 
		CUtil::addmessage(No, msg);
	}



	//********* recv RECORD O.K.

	// 데이터 전송 완료 전체 패킷 후 처리부
	ifstream infile;
	infile.open("C:\\PMS_INTERFACE\\RCV_TAGID.txt", ifstream::_Nocreate);

	//CUtil::writeLog(1, msg, "1"); 
	if (!infile.is_open()) {
		sprintf (str, "RCV_TAGID.txt open error!");
		CUtil::writeLog(0, msg, "%s", str);
		CUtil::addmessage(1, msg); CUtil::addmessage(2, msg); CUtil::addmessage(3, msg);
		return false;
	}

	char	strDataParse[16];
	int		curMemoryLocate = 0;

	int totlen=0;

	memset(eData, 0x01, sizeof(eData));
	//CUtil::writeLog(1, msg, "2"); 
	while(infile) {
		infile.getline(strDataParse, 16);

		if (strlen(strDataParse) < 5) break;

		//sprintf(str, "len(%d) rcvlen(%d) ip(%s) DATA(%s)", len, rcvlen, inet_ntoa(g_latest_addr), rcv_buffer);
		//CUtil::writeLog(No, msg, "%s", str); 
		//CUtil::addmessage(No, msg);

		/////////////////////////////////////////////////////////////
		// 데이터 파싱
		/////////////////////////////////////////////////////////////
		char rcvPid[9] = {0,};
		char rcvType = 0, rcvOmsqs = 0, rcvValue[4] = {0,}, rcvOldValue[4] = {0,};
		char rcvValueDi = 0, rcvOldValueDi = 0;
		bool bcmp = false;


		memcpy(rcvPid,    &strDataParse[0], 8);
		memcpy(&rcvType,  &strDataParse[9], 1);

		if (rcvType == 'A') {
			memcpy(rcvValue,  &rcvTotalData[curMemoryLocate], 4);
			/*
			if (bDataCopyFirst == true) {
				if (memcmp(&rcvOldTotalData[curMemoryLocate], &rcvTotalData[curMemoryLocate], 4) != 0) {
					//CUtil::writeLog(0, NULL, "bcmp = true 4byte"); 
					memcpy(&rcvOldTotalData[curMemoryLocate], &rcvTotalData[curMemoryLocate], 4);
					bcmp = true;
				}
			}
			*/
			curMemoryLocate += 4;
			memcpy(&rcvOmsqs, &rcvTotalData[curMemoryLocate], 1);
			curMemoryLocate += 1;
		}
		else if (rcvType == 'D') {
			//memcpy(&rcvValueDi,  &rcvTotalData[curMemoryLocate], 1);
			//rcvValueDi = rcvTotalData[curMemoryLocate];
			//memcpy(rcvValue,  &rcvTotalData[curMemoryLocate], 4);
			//CUtil::writeLog(0, NULL, "rcvValue = %02x, %02x, %02x, %02x", rcvValue[0], rcvValue[1], rcvValue[2], rcvValue[3]); 


			//memcpy(&rcvValueDi,  &rcvTotalData[curMemoryLocate], 1);

			//memcpy(rcvValue,  &rcvTotalData[curMemoryLocate], 4);
			/*
			if (bDataCopyFirst == true) {
				if (memcmp(&rcvOldTotalData[curMemoryLocate], &rcvTotalData[curMemoryLocate], 1) != 0) {
					memcpy(&rcvOldTotalData[curMemoryLocate], &rcvTotalData[curMemoryLocate], 1);
					bcmp = true;
				}
			}
			*/

			//if (isDisital == false) {
			//	curMemoryLocate -= 3;
			//	isDisital = true;
			//}

			memcpy(&rcvValueDi, &rcvTotalData[curMemoryLocate], 1);
			curMemoryLocate += 1;
			memcpy(&rcvOmsqs, &rcvTotalData[curMemoryLocate], 1);
			curMemoryLocate += 1;

			//CUtil::writeLog(0, NULL, "rcvValueDi = %02x", rcvValueDi); 
			//memcpy(&rcvValueDi,  &rcvTotalData[curMemoryLocate], 1);
			//CUtil::writeLog(0, NULL, "rcvOmsqs = %02x", rcvOmsqs); 
		}
/*
		/////////////////////////////////////////////////////////////
		// 파일저장 TIME CHECK
		char tmp_datetime[32];
		memset(tmp_datetime, 0, 32);
		sprintf(tmp_datetime, "%s %s", rcvDate, rcvTime);

		if (strcmp(tmp_datetime, ptrSHM->hostInfo[No - 1].datetime) != 0) {
			CUtil::writeLog(No, msg, "new date_time [%s][%s]", tmp_datetime, ptrSHM->hostInfo[No - 1].datetime); 
			CUtil::addmessage(No, msg);
			;
		}
*/
		// 데이터 저장
		/////////////////////////////////////////////////////////////
		float Value = 0;
		char saveString[256] = {0,};
		char newDate[32] = {0,};

		if (true == CUtil::CvtDateForm(newDate, rcvDate)) {
			//CUtil::writeLog(No, msg, "CvtDateForm() (%s)(%s)", newDate, rcvDate); 
			//CUtil::addmessage(No, msg);
			;
		}
		else {
			sprintf(newDate, "%s", rcvDate);

			CUtil::writeLog(No, msg, "CvtDateForm() error !!!(%s)", rcvDate); 
			CUtil::addmessage(No, msg);
		}

		// PID right trim
		CUtil::RightTrim(rcvPid, 9);

		if (2 >= strlen(rcvPid)) return false;

		float f_rcvValue = 0.0;
		int16 i_rcvValue = 0, i_rcvValue_new = 0;

		//if (bDataCopyFirst == true && strcmp(rcvValue, rcvOldValue) == 0) {
		//if (bDataCopyFirst == true && bcmp == false) {
			//CUtil::writeLog(0, NULL, "bcmp == false  --> continue"); 
		//	continue;
		//}

		// 데이터 저장 포맷 ............ (확인요!!!)
		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
		if (rcvType == 'A') {	// ANALOG POINTs
			f_rcvValue = RealToFloat(rcvValue);
			sprintf(saveString, "%s,%s %s,%12e", rcvPid, newDate, rcvTime, f_rcvValue);
			
			if((erds_Pos = erdsMap.find(rcvPid)) != erdsMap.end()){ // map에서 PID검색이 성공했을경우
				//CUtil::writeLog(0, msg, "find A %d %d", erdsMemLen[erds_Pos->second], erdsLen[erds_Pos->second]);
				char t[13]; // 임시 저장
				if(rcvOmsqs>=63){
					sprintf(t, " BAD DATA   "); // 12바이트 저장	
				}
				else{
					sprintf(t, "%12.4E", f_rcvValue); // 12바이트 저장
				}
				//erdsMemLen[erds_Pos->second] 메모리 위치
				//erdsLen[erds_Pos->second] 해당 데이터 길이
				memcpy(&eData[erdsMemLen[erds_Pos->second]], t, erdsLen[erds_Pos->second]);
				// erdsMap[rcvPid] = t;
				totlen+=12;
			}
		}
		else if (rcvType == 'D') {	// DIGITAL POINTs
			// if(rcvOmsqs >= 0 && rcvOmsqs < 7) rcvOmsqs = 0;
			bool bad=false;		
			if(rcvOmsqs >=63){
				rcvOmsqs = 25;
				bad = true;
			}
			i_rcvValue_new = (rcvValueDi * 26) + rcvOmsqs;
			sprintf(saveString, "%s,%s %s,%d", rcvPid, newDate, rcvTime, i_rcvValue_new);
			//sprintf(saveString, "%s,%s %s,%d (%d, %d, %d)", rcvPid, newDate, rcvTime, i_rcvValue_new,
			//	rcvValue[3], rcvOmsqs, i_rcvValue_new);

			//CUtil::writeLog(No, msg, "(%s) rcvValueDi=(%d) rcvOmsqs=(%d) i_rcvValue_new=(%d)", 
			//	rcvPid, 
			//	rcvValueDi, 
			//	rcvOmsqs, 
			//	i_rcvValue_new
			//); 
			//CUtil::addmessage(No, msg);

			if((erds_Pos = erdsMap.find(rcvPid)) != erdsMap.end()){ // map에서 PID검색이 성공했을경우
				char *t="0"; // 임시 저장
				//CUtil::writeLog(0, msg, "find D %d %d ", erdsMemLen[erds_Pos->second], erdsLen[erds_Pos->second]);
				if(bad == false){
					if(rcvValueDi == 1){
						t = "T";
					}
					else{
						t = "F";
					}
				}
				else{
					t = "B";
				}
				//erdsMemLen[erds_Pos->second] 메모리 위치
				//erdsLen[erds_Pos->second] 해당 데이터 길이
				memcpy(&eData[erdsMemLen[erds_Pos->second]], t, erdsLen[erds_Pos->second]);
				// erdsMap[rcvPid] = t;
				totlen+=1;
			}
		}
		else 
			return false;

		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@


		// 데이터 임시 저장
		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
		// 임시 저장
		AllMap[rcvPid] = saveString;
		// 데이터 수신시각 저장
		// CUtil::writeLog(0, msg, "not %s %d", rcvPid, strlen(rcvPid));
		sprintf(ptrSHM->hostInfo[No - 1].datetime, "%s %s", rcvDate, rcvTime);

/*
		// 파일 저장
		if (file_save_flag) {
			if (true == WritePIDataFile(ptrSHM->hostInfo[No - 1].datetime)) {
				file_save_flag = false;
				sprintf(ptrSHM->filesaveInfo.datetime, "%s %s", rcvDate, rcvTime);
			}
		}
		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
*/
	}

	infile.close();

	//CUtil::writeLog(1, msg, "share memory save"); 
	// share memory 데이터 변경
	// memcpy((char *)&ErdsData, (char *)pErdsData, sizeof(ERDSDATA)); // 기존 공유 메모리 데이터 가져오기
	// ErdsData.status = 0; // 일단 여기서 안쓰고 타이머에서 1만들어 주기
	ErdsData.length = totlen; // 데이터 총 길이 올리기
	char temp[5];
	// sprintf(temp, "%d%d%d%d", totlen / 1000, totlen % 1000 / 100, totlen % 100 / 10, totlen % 10); // 데이터 총 길이 저장
	sprintf(temp, "%05d", totlen); // 데이터 총 길이 저장
	//CUtil::writeLog(1, msg, "totlen %d %s", totlen, temp);
	strncpy(&ErdsData.data[0], temp, strlen(temp));					  // 길이 복사
	//strncpy(&ErdsData.data[5], &ptrSHM->hostInfo[0].datetime[0], 8);  // 시간 복사
	//strncpy(&ErdsData.data[13], &ptrSHM->hostInfo[0].datetime[9], 8); // 시간 복사

	// 시간 변경 추가
	char erds_datetime[32];
	memset(erds_datetime, 0, 32);
	// sprintf(erds_datetime, "%c%c%c%c%c%c%c%c%s", rcvDate[6],rcvDate[7],rcvDate[5],rcvDate[0],rcvDate[1],rcvDate[2],rcvDate[3],rcvDate[4],rcvTime);
	sprintf(erds_datetime, "%c%c%c%c%c%c%c%c%s", rcvDate[0],rcvDate[1],rcvDate[2],rcvDate[3],rcvDate[4],rcvDate[5],rcvDate[6],rcvDate[7],rcvTime);
	//CUtil::writeLog(No, msg, "present time [%s]", erds_datetime);
	//strncpy(&ErdsData.data[4],erds_datetime,16);
	strncpy(&ErdsData.data[5],erds_datetime,16);
	//

	strncpy(&ErdsData.data[21], eData, totlen);						  // 데이터 복사
	memcpy((char *)pErdsData, (char *)&ErdsData, sizeof(ERDSDATA));	  // 공유 메모리 올리기
	// share memory 데이터 변경

	// 파일 저장
	/*
	if (true == WritePIDataFile(ptrSHM->hostInfo[No - 1].datetime)) {
		file_save_flag = false;
		sprintf(ptrSHM->filesaveInfo.datetime, "%s %s", rcvDate, rcvTime);
	}
	*/

	if (bDataCopyFirst == false) {
		memcpy(&rcvOldTotalData[0], &rcvTotalData[0], totalCopyData);
		bDataCopyFirst = true;
	}

	totalCopyData = 0;
	curDataRcv = 0;
	// ujson add end

	return true;
}

int recvData(CMySocket sock, void *data, unsigned int len)
{
	char msg[256];

	int k;
	struct timeval 	timeout;
	fd_set  readset;
	int m_maxFd = 0, BytesReceived;

	timeout.tv_sec  = (ptrSHM->select_timeout);
	timeout.tv_usec = 0;
	FD_ZERO(&readset);
	FD_SET(sock.m_hSocket, &readset );
	m_maxFd = sock.m_hSocket;

	while(1) {
		k = select(m_maxFd + 1, &readset, NULL, NULL, &timeout);

		// ujson
		if (k == -1) {
			if (WSAEINTR == errno) {
				CUtil::writeLog(0, msg, "recvData() WSAEINTR");
				continue;
			}
			return -1;
		}
		else if (k == 0) {
			return 0;
		}
		if (!FD_ISSET(sock.m_hSocket, (fd_set *)&readset)) {
			CUtil::writeLog(0, msg, "recvData() FD_ISSET error");
			return -2;
		}

		break;
	}

//	CUtil::writeLog(0, msg, "recvData() --> recvSvcData()");
	BytesReceived = recvSvcData(sock, data, len);
//	CUtil::writeLog(0, msg, "recvData() <-- recvSvcData()");
	return (BytesReceived);
}

int recvSvcData (CMySocket Sock, void *data, unsigned int len)
{
// 	char msg[256];

	int nleft, nread, toberead;
    char *ptr;

    nleft = len;
	ptr = (char *)data;


	// ujson add rcv Format
	toberead = (nleft > SOCK_BUFF_SIZE ? SOCK_BUFF_SIZE : nleft);
    nread = Sock.RcvUDP(ptr, toberead);

	return nread;
/*	
	if (rcvTagIDOK == 0) {
		if (strncmp(ptr,"TT") == 0) {
			rcvTagIDOK == 1;
			return nread;
		}
		else return -1;
	}
	else if (rcvTagIDOK == 1) {
		if (strncmp(ptr,"TT") == 0) {
			return nread;
		}
		else if (strncmp(ptr,"VV") == 0) {
			rcvTagIDOK == 1;
			return nread;
		}
	}
	else if (rcvTagIDOK == 2) {
		if (strncmp(ptr,"VV") == 0) {
			return nread;
		}
	}
	else return -1;
*/
	/*
	while( nleft > 0 )
    {		
		toberead = (nleft > SOCK_BUFF_SIZE ? SOCK_BUFF_SIZE : nleft);
        nread = Sock.RcvUDP(ptr, toberead);
		// ujson read data
		if (rcvTagIDOK == false) {
			if (strncmp(ptr,"TT") == 0)
		}

		if (nread <= 0) {
			if (nleft == len) {
				CUtil::writeLog(0, msg, "Receive()  nleft == len error");
				return -1;
			}
			else {
				CUtil::writeLog(0, msg, "Receive()  len(%d)nleft(%d) error", len, nleft);
				return (len - nleft);
			}
		}
        nleft -= nread;
        ptr   += nread;
    }
	*/
	return (len - nleft);
}

bool getInitData()
{
	char str[256], msg[256];
	ifstream infile;
	
	char hostIP[3][20];
	char hostName[3][20];
	UINT hostPortID[3];
	
	// ujson add
	char t_line[200];
	//char t_line[150];

	char *pdest;
	int result;

	// Open ini file from the same directory
	infile.open("C:\\PMS_INTERFACE\\PmsHostDataReceiver.ini", ifstream::_Nocreate);

	if (!infile.is_open()) {
		sprintf (str, "PmsHostDataReceiver.ini open error!");
		CUtil::writeLog(0, msg, "%s", str);
		CUtil::addmessage(1, msg); CUtil::addmessage(2, msg); CUtil::addmessage(3, msg);
		return false;
	}
	else
	{
		// do while end of file or end of test
		while(! infile.eof() )
		{
			memset(t_line, 0, sizeof(t_line));
			infile.getline(t_line, 80);
	
			if( (t_line[0] != '#') & (t_line[0] != 0) )
			{
				sscanf(t_line, "%s", str);
				if (strcmp(str,"PMSSERVER1") == 0)
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%s %s %d", hostName[0], hostIP[0], &hostPortID[0]);

					strcpy(gData.hostInfo[0].hostName, hostName[0]);
					strcpy(gData.hostInfo[0].hostIP, hostIP[0]);
					gData.hostInfo[0].hostPortID = hostPortID[0];
					sprintf (str, "PMSSERVER1 [%s][%s][%d]", 
						gData.hostInfo[0].hostName, gData.hostInfo[0].hostIP, gData.hostInfo[0].hostPortID);
					CUtil::writeLog(0, msg, "%s", str); 
					CUtil::addmessage(1, msg); CUtil::addmessage(2, msg);CUtil:: addmessage(3, msg);
				}
				else if (strcmp(str,"PMSSERVER2") == 0)
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%s %s %d", hostName[1], hostIP[1], &hostPortID[1]);

					strcpy(gData.hostInfo[1].hostName, hostName[1]);
					strcpy(gData.hostInfo[1].hostIP, hostIP[1]);
					gData.hostInfo[1].hostPortID = hostPortID[1];
					sprintf (str, "PMSSERVER2 [%s][%s][%d]", 
						gData.hostInfo[1].hostName, gData.hostInfo[1].hostIP, gData.hostInfo[1].hostPortID);
					CUtil::writeLog(0, msg, "%s", str);  
					CUtil::addmessage(1, msg); CUtil::addmessage(2, msg); CUtil::addmessage(3, msg);
				}
				else if (strcmp(str,"REMOVE_INTERVAL") == 0)
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%d", &(gData.remove_interval));
					CUtil::writeLog(0, msg, "REMOVE_INTERVAL = [%d]", gData.remove_interval);  
					CUtil::addmessage(1, msg); CUtil::addmessage(2, msg); CUtil::addmessage(3, msg);
				}
				else if (strcmp(str,"SELECT_TIMEOUT") == 0)
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%d", &(gData.select_timeout));
					CUtil::writeLog(0, msg, "SELECT_TIMEOUT = [%d]", gData.select_timeout);  
					CUtil::addmessage(1, msg); CUtil::addmessage(2, msg); CUtil::addmessage(3, msg);
				}
				else if (strcmp(str, "PI_FILEPATH") == 0)
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%s", gData.pi_filepath);
					CUtil::writeLog(0, msg, "PI_FILEPATH = [%s]", gData.pi_filepath);  
					CUtil::addmessage(1, msg); CUtil::addmessage(2, msg); CUtil::addmessage(3, msg);
				}
				else if (strcmp(str,"DEBUG_LOGGING_SKIP") == 0)
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%d", &(gData.debuglogging_skip));
					CUtil::writeLog(0, msg, "DEBUG_LOGGING_SKIP = [%d]", gData.debuglogging_skip);  
					CUtil::addmessage(1, msg); CUtil::addmessage(2, msg); CUtil::addmessage(3, msg);
				}
				// ujson add
				else if (strcmp(str,"PI_SEND_PID_COUNT") == 0)
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%d", &(totalRcvTagIDNum));
					CUtil::writeLog(0, NULL, "PI_SEND_PID_COUNT = [%d]", totalRcvTagIDNum);
					//CUtil::addmessage(1, msg); CUtil::addmessage(2, msg); CUtil::addmessage(3, msg);

					if (totalRcvTagIDNum > 0)
						rcvTagIDOK = 2;
				}
				else if (strcmp(str,"SET_TIMER(ms)") == 0)
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%d", &(sendTimer));
					sendTimer /= 1000;
					CUtil::writeLog(0, NULL, "PI_SEND_TIMER = [%d]", sendTimer);
					//CUtil::addmessage(1, msg); CUtil::addmessage(2, msg); CUtil::addmessage(3, msg);
				}
			}
		}
		infile.close();
	}

	// ujson add
	// Open ini file from the same directory
	infile.open("C:\\PMS_INTERFACE\\RCV_TAGID.txt", ifstream::_Nocreate);

	if (!infile.is_open()) {
		rcvTagIDOK = 0;
		rcvTagIDNum = 0;
	}
	else {
		rcvTagIDNum = totalRcvTagIDNum;
		rcvTagIDOK = 2;   
	}

	infile.close();

	maxDataRcv = totalRcvTagIDNum / 100;

	memset(rcvOldTotalData, 0x00, MAXDATA);

	return true;
}

bool WritePIDataFile(char datetime[])
{
	char msg[256];

	if (datetime == NULL || 17 > strlen(datetime)) {
		CUtil::writeLog(3, msg, "WritePIDataFile() datetime error");  
		CUtil::addmessage(3, msg);
		return false;
	}
	if (AllMap.empty()) {
		CUtil::writeLog(3, msg, "WritePIDataFile() AllMap.empty() error");  
		CUtil::addmessage(3, msg);
		return false;
	}

	// delete ':', '/'
	int i, j;
	char buff[256], filename[256], new_datetime[32], tmp_datetime[32];

	memset(new_datetime, 0, 32);
	for (i = 0, j = 0; i < (int)strlen(datetime); i++) {
		if (datetime[i] == ':' || datetime[i] == '/' || datetime[i] == ' ') continue;
		else if (datetime[i] == 0) break;
		else {
			new_datetime[j++] = datetime[i];
		}
	}
	memcpy(tmp_datetime, new_datetime, 32);
	new_datetime[0] = tmp_datetime[4];
	new_datetime[1] = tmp_datetime[5];
	new_datetime[2] = tmp_datetime[0];
	new_datetime[3] = tmp_datetime[1];
	new_datetime[4] = tmp_datetime[2];
	new_datetime[5] = tmp_datetime[3];


	ofstream RecvFile;

	sprintf(buff, "%s", gData.pi_filepath);
	_mkdir(buff);

	sprintf(buff, "%s\\data_%s.csv", gData.pi_filepath, new_datetime);
	strcpy(filename, buff);

	//CUtil::writeLog(3, msg, "filename (%s)", filename);  
	//CUtil::addmessage(3, msg);

	RecvFile.open(buff, ios::app);
	if (! RecvFile.is_open()) {
		RecvFile.open (buff);
		if (! RecvFile.is_open()){
			CUtil::writeLog(3, msg, "file (%s) open error !!!", buff);  
			CUtil::addmessage(3, msg);
			return false;
		}
	}	

	string strBuf;					
	int data_count = 0;							

	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	for(map_Pos = AllMap.begin(); map_Pos != AllMap.end(); map_Pos++) {	
		strBuf = map_Pos->second;										
		RecvFile << strBuf << "\n";
		data_count++;
	}

	AllMap.clear();	// 파일저장한 내용 삭제
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

	RecvFile.flush();
	RecvFile.close();

	char cmdstr[64];
	sprintf(cmdstr, "COPY %s C:\\PMS_INTERFACE\\PIDATA.txt",filename);
	system(cmdstr);

	CUtil::writeLog(3, msg, "WritePIDataFile count=(%d) (%s)", data_count, new_datetime);  
	CUtil::addmessage(3, msg);

	return true;
}


u_short Checksum(u_char *packet, int nSize)
{
	u_short checksum = 0;

	for (int i=0; i<nSize; i++)
		checksum += (u_short)packet[i];

	return checksum;
}


void CommStatusCheck(int No)
{
	char msg[256];
	if (No != 1 && No != 2 && No != 3) {
		CUtil::writeLog(0, msg, "%s No(%d) error", __FUNCTION__, No);  
		CUtil::addmessage(1, msg);	CUtil::addmessage(2, msg); CUtil::addmessage(3, msg);
		return;
	}

	static char save_datetime[3][32];
	static uint32 error_count[3]={0};
	uint32 checkinterval;
	static bool first = true;
	if (first) {
		sprintf(save_datetime[0], "00/00/00 00:00:00");
		sprintf(save_datetime[1], "00/00/00 00:00:00");
		sprintf(save_datetime[2], "00/00/00 00:00:00");
		first = false;
	}

	checkinterval = 7;
	char *p_datetime;
	bool *p_commstatus;

	if (No == 1 || No == 2) {
		p_datetime = ptrSHM->hostInfo[No - 1].datetime;
		p_commstatus = &(ptrSHM->hostInfo[No - 1].CommStatus);
	}
	else if (No == 3) {
		p_datetime = ptrSHM->filesaveInfo.datetime;
		p_commstatus = &(ptrSHM->filesaveInfo.CommStatus);
	}
	else return;

	if (0 != strcmp(save_datetime[No-1], (p_datetime))) {

		if (0 != strcmp("00/00/00 00:00:00", (p_datetime))) {
			*p_commstatus = true;
			error_count[No-1] = 0;
		}
		else {
			*p_commstatus = false;
			error_count[No-1] = 0;

			CUtil::writeLog(No, msg, "COMM STOP !!");  
			CUtil::addmessage(No, msg);			
		}
	}
	else {
		error_count[No-1]++;
		if (error_count[No-1] > checkinterval) {
			*p_commstatus = false;
			error_count[No-1] = 0;

			CUtil::writeLog(No, msg, "COMM STOP !!!");  
			CUtil::addmessage(No, msg);	
		}
	}
	sprintf(save_datetime[No-1], "%s", p_datetime);

}

void DeleteOldFiles()
{
//char str[64];
char msg[256];;
static int count = 0;

	count++;
	if (count < 60) return;

	count = 0;
	CUtil::writeLog(3, msg, "DeleteOldFiles().............");  
	system("deloldfiles");
}

//CCUR의 REAL(실수형)과 C의 float형의 비트별 저장 방식이 달라 데이터 형변환이 필요
float RealToFloat(char *chReal)
{
	float val, tmp[4];
	int S_V, E_V;
	unsigned char S_M = 0x80;
	unsigned char E_M = 0x7f;
	unsigned char cval[4];

	memcpy(cval, chReal, sizeof(cval));

	S_V = cval[0] & S_M;
	E_V = cval[0] & E_M;
	E_V = E_V - 64;

	if(S_V > 0){
		S_V = 1;
	}

	tmp[1] = cval[1];
	tmp[1] = tmp[1] / 256;
	tmp[2] = cval[2];
	tmp[2] = tmp[2] / (256*256);
	tmp[3] = cval[3];
	tmp[3] = tmp[3] / (256*256*256);
	val = tmp[1] + tmp[2] + tmp[3];
	val = (float) (pow(-1., S_V) * val * pow(16., E_V));

	return val;
}

//CCUR의 TT ~ EE로 전달된 TAG ID를 정보를 분리해 파일로 저장한다.
void parseTagID(char *buf, int bufLen)
{
	char		fName[50];
	ofstream	eventFile;
	int			tagHeaderLen = 4;
	int			bufLenCount = 4;
	int			i = 0;
	char		tagID[9] = {0,};
	char	    tagID_AD[2] = {0,};
//	char		tmpBuf[4096];

//	memcpy(tmpBuf, buf, bufLen);
	//CUtil::writeLog(0, NULL, "parseTagID-->");

	sprintf(fName, "C:\\PMS_INTERFACE\\RCV_TAGID.txt");
	eventFile.open (fName, ios::out|ios::app);

	if (! eventFile.is_open()) {
		CUtil::writeLog(0, NULL, "! eventFile.is_open()");
		eventFile.open (fName);
		if (! eventFile.is_open()) return;
	}

	if (rcvTagIDOK == 0 || rcvTagIDOK == 1) {
		/*
		if (strncmp(buf + bufLenCount,"  ", 2)) {
			CUtil::writeLog(0, NULL, "find SPACE !!!");
		}
		else 
		{
		*/
			for (i = 0; i < 100; i++) {
				strncpy(tagID, buf + bufLenCount, 8);
				bufLenCount += 8;
				strncpy(tagID_AD, buf + bufLenCount, 1);
				bufLenCount += 1;

				eventFile << tagID << ":" << tagID_AD << endl;
				rcvTagIDNum ++;
/*
				if (strncmp(buf + bufLenCount,"EE", 2)) {
					CUtil::writeLog(0, NULL, "find EE");
					break;
				}
*/
				//CUtil::writeLog(0, NULL, "find data %x", buf[bufLenCount]);
				if (buf[bufLenCount] == 0x45 && buf[bufLenCount+1] == 0x45 && buf[bufLenCount+2] == 0x20 && buf[bufLenCount+3] == 0x20 && buf[bufLenCount+4] == 0x20 && buf[bufLenCount+5] == 0x20 && buf[bufLenCount+6] == 0x20 && buf[bufLenCount+7] == 0x20) {
					CUtil::writeLog(0, NULL, "find EE");
					break;
				}
				if (bufLenCount + 4 >= bufLen)
					break;

				//CUtil::writeLog(0, NULL, "rcvTagIDNum = %d", rcvTagIDNum);
				if (rcvTagIDNum == totalRcvTagIDNum)
					break;
			}
		//}
	}

	eventFile.close();	

	//CUtil::writeLog(0, NULL, "parseTagID <--");
	
	return;
}

// GetErdsPID 
// erdsMap에 PID를 Key값으로 저장한다
// erdsMap<string, int> => erdsMap<PID, 순서>
void GetErdsPID() 
{
	char t_line[80];
	char PID[9];
	char msg[256];

	int t1=0, t2=0;
	ifstream infile;
	infile.open("C:\\PMS_INTERFACE\\ERDS.ini", ifstream::in);
	if (! infile.is_open())
	{
		// Error on opening file
		CUtil::writeLog(0, msg, "fail ini"); 
		return;
	}
	else
	{
		// do while end of file or end of test
		static int i = 0;
		static int tot = 0;

		//while(! infile.eof() )
		memset(t_line, ' ', sizeof(t_line));
		while(infile.getline(t_line, sizeof(t_line)))
		{
			//memset(t_line, ' ', sizeof(t_line));
			memset((ERDSPID *)&ErdsPid, '\t', sizeof(ERDSPID));
			// read line 
			//infile.getline(t_line, 80);
			//infile.getline(t_line, sizeof(t_line));
			memcpy((ERDSPID *)&ErdsPid, t_line, sizeof(ERDSPID));
			// CUtil::writeLog(0, msg, "@@ line %s", t_line); 
            ErdsPid.fmt[1] = 0x00;
			if(strcmp(&ErdsPid.comm[0], "*") < 0){
				memset(PID, 0, sizeof(PID));
				strncpy(PID, ErdsPid.pid, 8);
				CUtil::RightTrim(PID, 9); // 공백 문자 제거
				// CUtil::writeLog(0, msg, "@@ %d read %s %d", i, PID, strlen(PID)); 
				
				// map 대신 list 사용?
				// erdsMap<string, int>
				// map에서는 자동으로 정렬을 해주기 때문에 ini파일 순서대로 읽어오며
				// PID를 키값(string)으로 저장 순서(int)를 기억해둔다 
				// 순서는 0번부터 저장
				erdsMap[PID] = i;

				if(ErdsPid.fmt[0] == 'E'){ // analog
					erdsLen[i] = 12; // 해당 데이터 길이 기억
					erdsMemLen[i] = tot; // 해당 데이터 메모리 위치 기억
					tot += 12;
					t1++;
				}
				else if(ErdsPid.fmt[0] == 'F'){ // analog
					erdsLen[i] = 12;
					erdsMemLen[i] = tot;
					tot += 12;
					t1++;
				}
				else if(ErdsPid.fmt[0] == 'L'){ // digital
					erdsLen[i] = 1;
					erdsMemLen[i] = tot;
					tot += 1;
					t2++;
				}
				i++;
				if (i>2500) break;
			}
			memset(t_line, ' ', sizeof(t_line));
		}
		// CUtil::writeLog(0, msg, "maxdata ana %d dig %d", t1, t2); 
		// for(int j=0; j<i; j++){
		// 	CUtil::writeLog(0, msg, "len %d %d", erdsLen[j], erdsMemLen[j]+20); 
		// }
	}
	infile.close();

	// for(erds_Pos = erdsMap.begin(); erds_Pos != erdsMap.end(); erds_Pos++) {
	// 	CUtil::writeLog(0, msg, "map %s %d %s %d", (erds_Pos->first).c_str(), erds_Pos->second, erdsLen[erds_Pos->second]==12?"A":"D", erdsMemLen[erds_Pos->second]); 
	// }	
}


