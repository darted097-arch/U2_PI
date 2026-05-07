
// SHM_TESTDlg.cpp : 구현 파일
//

#include "stdafx.h"

#include "PItoHostCommType.h"
#include "PItoHostCommSvc.h"
#include "PItoHostCommSysInfo.h"


#include "SHM.h"
#include "Util.h"
#include "Data.h"
#include "SHM_TEST.h"
#include "SHM_TESTDlg.h"
#include "MySocket.h"
#include "afxocc.h"
#include "afxwin.h"
#include "afxcmn.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#define _CRTDBG_MAP_ALLOC
#include <stdlib.h>
#include <crtdbg.h>

/////////////////////////////////////////////////////////////////////////////
// LMB 2013.10.23
CSHM  simple_shm;
DATA  gData, *ptrSHM;
/////////////////////////////////////////////////////////////////////////////

// 응용 프로그램 정보에 사용되는 CAboutDlg 대화 상자입니다.

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// 대화 상자 데이터입니다.
	enum { IDD = IDD_ABOUTBOX };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 지원입니다.

// 구현입니다.
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()


// CSHM_TESTDlg 대화 상자




CSHM_TESTDlg::CSHM_TESTDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CSHM_TESTDlg::IDD, pParent)
	, m_Host1_IP(_T(""))
	, m_host1_port(_T(""))
	, m_host1_server(_T(""))
	, m_host1_db(_T(""))
	, m_host1_epoch(_T(""))
	, m_host2_ip(_T(""))
	, m_host2_port(_T(""))
	, m_host2_server(_T(""))
	, m_host2_db(_T(""))
	, m_host2_epoch(_T(""))
	, m_kins_ip(_T(""))
	, m_kins_port(_T(""))
	, m_kins_epoch(_T(""))
	, m_host1_ip(_T(""))
//	, m_editlog(_T(""))
	, m_edit_host2(_T(""))
	, m_edit_kins(_T(""))
	, bStatus1(false)
	, bStatus2(false)
	, bStatus3(false)
	, bLedStatus1(false)
	, bLedStatus2(false)
	, bLedStatus3(false)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CSHM_TESTDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);

	// TEST
	DDX_Text(pDX, IDC_EDIT1, mEdit1);
	DDX_Text(pDX, IDC_EDIT2, mEdit2);
	DDX_Text(pDX, IDC_EDIT3, mEdit3);
	DDX_Text(pDX, IDC_EDIT4, mEdit4);
	DDX_Text(pDX, IDC_EDIT5, mEdit5);
	//	DDX_Text(pDX, IDC_STATIC1_IP, m_Host1_IP);
	DDX_Text(pDX, IDC_HOST1_PORT, m_host1_port);
	DDX_Text(pDX, IDC_HOST1_SERVER, m_host1_server);
//	DDX_Text(pDX, IDC_HOST1_DB, m_host1_db);
	DDX_Text(pDX, IDC_HOST1_EPOCH, m_host1_epoch);
	DDX_Text(pDX, IDC_HOST2_IP, m_host2_ip);
	DDX_Text(pDX, IDC_HOST2_PORT, m_host2_port);
	DDX_Text(pDX, IDC_HOST2_SERVER, m_host2_server);
//	DDX_Text(pDX, IDC_HOST2_DB, m_host2_db);
	DDX_Text(pDX, IDC_HOST2_EPOCH, m_host2_epoch);
//	DDX_Text(pDX, IDC_KINS_IP, m_kins_ip);
//	DDX_Text(pDX, IDC_KINS_PORT, m_kins_port);
	DDX_Text(pDX, IDC_KINS_EPOCH, m_kins_epoch);
	DDX_Text(pDX, IDC_HOST1_IP, m_host1_ip);
//	DDX_Text(pDX, IDC_EDIT6, m_editlog);
//	DDX_Text(pDX, IDC_EDIT7, m_edit_host2);
//	DDX_Text(pDX, IDC_EDIT8, m_edit_kins);
}

BEGIN_MESSAGE_MAP(CSHM_TESTDlg, CDialog)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	//}}AFX_MSG_MAP
	ON_WM_TIMER()
	ON_BN_CLICKED(IDOK, &CSHM_TESTDlg::OnBnClickedOk)
	ON_BN_CLICKED(IDC_BUTTON1, &CSHM_TESTDlg::OnBnClickedButton1)
//	ON_ACN_START(IDC_ANIMATE1, &CSHM_TESTDlg::OnAcnStartAnimate1)
//ON_STN_CLICKED(IDC_STATIC1_IP, &CSHM_TESTDlg::OnStnClickedStatic1Ip)
//ON_BN_CLICKED(IDC_BUTTON2, &CSHM_TESTDlg::OnBnClickedButton2)
ON_BN_CLICKED(IDC_BUTTON3, &CSHM_TESTDlg::OnBnClickedButton3)
ON_WM_CTLCOLOR()
END_MESSAGE_MAP()


// CSHM_TESTDlg 메시지 처리기
BOOL CSHM_TESTDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// 시스템 메뉴에 "정보..." 메뉴 항목을 추가합니다.

	// IDM_ABOUTBOX는 시스템 명령 범위에 있어야 합니다.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// 이 대화 상자의 아이콘을 설정합니다. 응용 프로그램의 주 창이 대화 상자가 아닐 경우에는
	//  프레임워크가 이 작업을 자동으로 수행합니다.
	SetIcon(m_hIcon, TRUE);			// 큰 아이콘을 설정합니다.
	SetIcon(m_hIcon, FALSE);		// 작은 아이콘을 설정합니다.

	// TODO: 여기에 추가 초기화 작업을 추가합니다.
	///////////////////////////////////////////////////////////////////////////////
	// LMB 2013.10.23
	char msg1[256], msg2[256];

	CUtil::writeLog(0, msg1, "[TESTUI] UI START !!!!!!!");
	//////////////////////////////////////////////////////////////////////////
	// for TEST TEST TEST
	/*--------------------------
	CUtil::writeLog(0, msg1, "[TESTUI] for TEST TEST TEST");

	time_t _datetime1;
	time(&_datetime1);
	
	struct tm tms, tm2;
	tms = *(localtime (&_datetime1));

	strftime(msg2, 256, "%d-%B-%Y %H:%M:%S", &tms);
	CUtil::writeLog(0, msg1, msg2);

	CUtil::writeLog(0, msg1, "%04d/%02d/%02d (%d)", tms.tm_year+1900, tms.tm_mon+1, tms.tm_mday, _datetime1);
	CUtil::writeLog(0, msg1, "%02d:%02d:%02d (%d)", tms.tm_hour, tms.tm_min, tms.tm_sec, _datetime1);
	
	tm2.tm_year = 2014 - 1900;
	tm2.tm_mon = 5 - 1;
	tm2.tm_mday = 25;
	tm2.tm_hour = tms.tm_hour;
	tm2.tm_min = tms.tm_min;
	tm2.tm_sec = tms.tm_sec;

	strftime(msg2, 256, "%d-%B-%Y %H:%M:%S", &tms);
	CUtil::writeLog(0, msg1, msg2);

	bool result = CUtil::CvtDateForm(msg2, "05/03/14");
	CUtil::writeLog(0, msg1, msg2);

	result = CUtil::CvtDateForm(msg2, "11/01/15");
	CUtil::writeLog(0, msg1, msg2);

	result = CUtil::CvtDateForm(msg2, "01/01/16");
	CUtil::writeLog(0, msg1, msg2);

	result = CUtil::CvtDateForm(msg2, "02/02/17");
	CUtil::writeLog(0, msg1, msg2);
	--------------------------------*/
	//////////////////////////////////////////////////////////////////////////

	// Shared Memory 초기화, Data를 먼저 Shared Memory에서 읽는다.
	wchar_t *shm_name = L"Global\\SIMPLEDATA";
	ptrData = (DATA *)(simple_shm.Open(shm_name, sizeof(DATA))); 

	gData = *ptrData;
	char host_info[256],TimeString[128];

	//HOST1 IP 및 포트 정보 설정
	sprintf(host_info, "%s", gData.hostInfo[0].hostIP);
	m_host1_ip = host_info;
	sprintf(host_info, "%d", gData.hostInfo[0].hostPortID);
	m_host1_port = host_info;
	if(gData.hostInfo[0].master == 0){
		sprintf(host_info, "%s", "SLAVE");
		m_host1_server = host_info;
	}
	else{
		sprintf(host_info, "%s", "MASTER");
		m_host1_server = host_info;
	}
//	sprintf(host_info, "%d", gData.sysInfo[0].dbRevNo);
//	m_host1_db = host_info;
//	if(gData.hostInfo[0].epochSeconds == 0){
//		sprintf(TimeString, "00:00:00");
//	}
//	else{
//		CUtil::getTimeString(TimeString,gData.hostInfo[0].epochSeconds);
//	}
	sprintf(TimeString, gData.hostInfo[0].datetime);
	m_host1_epoch = TimeString;

	//HOST2 IP 및 포트 정보 설정
	sprintf(host_info, "%s", gData.hostInfo[1].hostIP);
	m_host2_ip = host_info;
	sprintf(host_info, "%d", gData.hostInfo[1].hostPortID);
	m_host2_port = host_info;
	if(gData.hostInfo[1].master == 0){
		sprintf(host_info, "%s", "SLAVE");
		m_host2_server = host_info;
	}
	else{
		sprintf(host_info, "%s", "MASTER");
		m_host2_server = host_info;
	}
//	sprintf(host_info, "%d", gData.sysInfo[1].dbRevNo);
//	m_host2_db = host_info;
//	if(gData.hostInfo[1].epochSeconds == 0){
//		sprintf(TimeString, "00:00:00");
//	}
//	else{
//	CUtil::getTimeString(TimeString,gData.hostInfo[1].epochSeconds);
//	}
	sprintf(TimeString, gData.hostInfo[1].datetime);
	m_host2_epoch = TimeString;

	//KINS IP 및 포트 정보 설정
//	sprintf(host_info, "%s", gData.hostInfo[2].hostIP);
//	m_kins_ip = host_info;
//	sprintf(host_info, "%d", gData.hostInfo[2].hostPortID);
//	m_kins_port = host_info;
//	if(gData.hostInfo[2].epochSeconds == 0){
//		sprintf(TimeString, "00:00:00");
//	}
//	else{
//	CUtil::getTimeString(TimeString,gData.hostInfo[2].epochSeconds);
//	}
	sprintf(TimeString, gData.filesaveInfo.datetime);
	m_kins_epoch = TimeString;

	pHost1Edit = (CEdit*)GetDlgItem(IDC_EDIT6);
	pHost2Edit = (CEdit*)GetDlgItem(IDC_EDIT7);
	pKinsEdit = (CEdit*)GetDlgItem(IDC_EDIT8);
	pListHost1 = (CListBox*)GetDlgItem(IDC_LIST_host1);
	pListHost2 = (CListBox*)GetDlgItem(IDC_LIST_host2);
	pListKins = (CListBox*)GetDlgItem(IDC_LIST_kins);

	CUtil::writeLog(0, msg1, "[TESTUI] OK !!!!!!!");
	
	UpdateData(FALSE);

	//memcpy((char*)&Data, (char *)ptrData, sizeof(DATA));
	//Data = *ptrData;

	/*--------------------
	if (true == sock1.Create(UDP_SND_SOCK, 30000))
		CUtil::writeLog(0, msg1, "[TESTUI] PORT1 CREATE OK !!!!!!!");
	else
		CUtil::writeLog(0, msg1, "[TESTUI] PORT1 CREATE FAIL !!!!!!!");
	if (true == sock2.Create(UDP_SND_SOCK, 30001))
		CUtil::writeLog(0, msg1, "[TESTUI] PORT2 CREATE OK !!!!!!!");
	else
		CUtil::writeLog(0, msg1, "[TESTUI] PORT2 CREATE FAIL !!!!!!!");
	if (true == sock3.Create(UDP_BROADCAST_SOCK, 3558))
		CUtil::writeLog(0, msg1, "[TESTUI] PORT3 CREATE OK !!!!!!!");
	else
		CUtil::writeLog(0, msg1, "[TESTUI] PORT3 CREATE FAIL !!!!!!!");
	--------------------*/

	//SetTimer(1, 1, NULL);
	SetTimer(1, 500, NULL);
	CUtil::writeLog(0, msg1, "[TESTUI] SetTimer !!!!!!!");

	///////////////////////////////////////////////////////////////////////////////
	//
	return TRUE;  // 포커스를 컨트롤에 설정하지 않으면 TRUE를 반환합니다.
}

void CSHM_TESTDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}

// 대화 상자에 최소화 단추를 추가할 경우 아이콘을 그리려면
//  아래 코드가 필요합니다. 문서/뷰 모델을 사용하는 MFC 응용 프로그램의 경우에는
//  프레임워크에서 이 작업을 자동으로 수행합니다.

void CSHM_TESTDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 그리기를 위한 디바이스 컨텍스트

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 클라이언트 사각형에서 아이콘을 가운데에 맞춥니다.
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 아이콘을 그립니다.
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
/*		CPaintDC dc(this);
		CBrush newBrush, *oldBrush, RedBrush, GreenBrush;
		if(gData.hostInfo[0].CommStatus){
			newBrush.CreateSolidBrush(RGB(0,255,0));
		}
		else{
			newBrush.CreateSolidBrush(RGB(255,0,0));
		}
		oldBrush = dc.SelectObject(&newBrush);
		Ellipse(dc,215,130,235,150);

		if(gData.hostInfo[1].CommStatus){
			newBrush.CreateSolidBrush(RGB(0,255,0));
		}
		else{
			newBrush.CreateSolidBrush(RGB(255,0,0));
		}
		oldBrush = dc.SelectObject(&newBrush);
		Ellipse(dc,470,130,490,150);

		if(gData.hostInfo[2].CommStatus){
			newBrush.CreateSolidBrush(RGB(0,255,0));
		}
		else{
			newBrush.CreateSolidBrush(RGB(255,0,0));;
		}
		oldBrush = dc.SelectObject(&newBrush);
		Ellipse(dc,715,83,735,103);
		SelectObject(dc,oldBrush);
		DeleteObject(newBrush);*/
		CDialog::OnPaint();
	}
}

// 사용자가 최소화된 창을 끄는 동안에 커서가 표시되도록 시스템에서
//  이 함수를 호출합니다.
HCURSOR CSHM_TESTDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


void CSHM_TESTDlg::OnBnClickedOk()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	OnOK();
}

void CSHM_TESTDlg::OnBnClickedButton1()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	//////////////////////////////////////////////////////////////////////////////////////////////////////
//	char msg1[1024], msg2[1024], msg3[1024];
	char msg1[1024];

	CUtil::writeLog(0, msg1, "[TESTUI] UI REFRESH !!!!!!!");
	gData = *ptrData;

	// 데이타 표시
//	sprintf(msg1, "... Rcv[1] = [%s]", gData.RcvData[0]);
//	sprintf(msg2, "... Rcv[2] = [%s]", gData.RcvData[1]);
//	sprintf(msg3, "... Rcv[3] = [%s]", gData.RcvData[2]);

//	mEdit1 = msg1;
//	mEdit2 = msg2;
//	mEdit3 = msg3;

	UpdateData(FALSE);
}

void CSHM_TESTDlg::OnTimer(UINT_PTR nIDEvent)
{
	char host_info[100], TimeString[128];
	//HOST1 IP 및 포트 정보 설정
	UpdateData(TRUE);

	static bool bzero1 = false;
	static bool bzero2 = false;
	static bool bzero3 = false;

	//static int count = 0;
	//count++;
	//if (count > 6) {
	//	Invalidate(FALSE);
	//	count = 0;
	//}
	
	sprintf(host_info, "%s", gData.hostInfo[0].hostIP);
	m_host1_ip = host_info;
	sprintf(host_info, "%d", gData.hostInfo[0].hostPortID);
	m_host1_port = host_info;
	if(gData.hostInfo[0].master == 0){
		sprintf(host_info, "%s", "SLAVE");
		m_host1_server = host_info;
	}
	else{
		sprintf(host_info, "%s", "MASTER");
		m_host1_server = host_info;
	}
//	sprintf(host_info, "%d", gData.sysInfo[0].lastdbRevNo);
//	m_host1_db = host_info;
//	if(gData.hostInfo[0].epochSeconds == 0){
//		if(bzero1)
//			sprintf(TimeString, "00:00:00(0)");
//		else{
//			bzero1 = true;
//			sprintf(TimeString, "00:00:00(0 )");
//		}
//	}
//	else{
//		CUtil::getTimeString(TimeString,gData.hostInfo[0].epochSeconds);
//		bzero1 = false;
//	}
	sprintf(TimeString, gData.hostInfo[0].datetime);
	m_host1_epoch = TimeString;
	
	//HOST2 IP 및 포트 정보 설정
	sprintf(host_info, "%s", gData.hostInfo[1].hostIP);
	m_host2_ip = host_info;
	sprintf(host_info, "%d", gData.hostInfo[1].hostPortID);
	m_host2_port = host_info;
	if(gData.hostInfo[1].master == 0){
		sprintf(host_info, "%s", "SLAVE");
		m_host2_server = host_info;
	}
	else{
		sprintf(host_info, "%s", "MASTER");
		m_host2_server = host_info;
	}
//	sprintf(host_info, "%d", gData.sysInfo[1].lastdbRevNo);
//	m_host2_db = host_info;
//	if(gData.hostInfo[1].epochSeconds == 0){
//		if(bzero2)
//			sprintf(TimeString, "00:00:00(0)");
//		else{
//			bzero2 = true;
//			sprintf(TimeString, "00:00:00(0 )");
//		}
//	}
//	else{
//		CUtil::getTimeString(TimeString,gData.hostInfo[1].epochSeconds);
//		bzero2 = false;
//	}
	sprintf(TimeString, gData.hostInfo[1].datetime);
	m_host2_epoch = TimeString;

	//KINS IP 및 포트 정보 설정
//	sprintf(host_info, "%s", gData.hostInfo[2].hostIP);
//	m_kins_ip = host_info;

//	sprintf(host_info, "%d", gData.hostInfo[2].hostPortID);
//	m_kins_port = host_info;
//	if(gData.hostInfo[2].epochSeconds == 0){
//		if(bzero3)
//			sprintf(TimeString, "00:00:00(0)");
//		else{
//			bzero3 = true;
//			sprintf(TimeString, "00:00:00(0 )");
//		}
//	}
//	else{
//		CUtil::getTimeString(TimeString,gData.hostInfo[2].epochSeconds);
//		bzero3 = false;
//	}
	sprintf(TimeString, gData.filesaveInfo.datetime);
	m_kins_epoch = TimeString;

	gData = *ptrData;
	CString editlog;
	int nlinecount;
	
	editlog = "\r\n";
	editlog += gData.curmsg[0];
	nlinecount = pListHost1->GetCount();
	if(gData.curmsg_flag[0]){
		if(nlinecount>100){
			pListHost1->ResetContent();
		}
		pListHost1->AddString(editlog);
		pListHost1->SetCurSel(pListHost1->GetCount()-1);
		ptrData->curmsg_flag[0] = 0;
	}

	editlog = "\r\n";
	editlog += gData.curmsg[1];
	nlinecount = pListHost2->GetCount();
	if(gData.curmsg_flag[1]){
		if(nlinecount>100){
			pListHost2->ResetContent();
		}
		pListHost2->AddString(editlog);
		pListHost2->SetCurSel(pListHost2->GetCount()-1);
		ptrData->curmsg_flag[1] = 0;
	}

	editlog = "\r\n";
	editlog += gData.curmsg[2];
	nlinecount = pListKins->GetCount();
	if(gData.curmsg_flag[2]){
		if(nlinecount>100){
			pListKins->ResetContent();
		}
		pListKins->AddString(editlog);
		pListKins->SetCurSel(pListKins->GetCount()-1);
		ptrData->curmsg_flag[2] = 0;
	}

	UpdateData(FALSE);

	//static int count = 0;
	//count++;
	//if (count > 5) {
		Invalidate(FALSE);
	//	count = 0;
	//}


	CDialog::OnTimer(nIDEvent);
}

void CSHM_TESTDlg::OnBnClickedButton2()
{
//	WinExec("notepad.exe D:\\U56_INTERFACE\\CAREDATA.txt",SW_SHOW);
}

void CSHM_TESTDlg::OnBnClickedButton3()
{
	WinExec("notepad.exe C:\\PMS_INTERFACE\\PIDATA.txt",SW_SHOW);
}

HBRUSH CSHM_TESTDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
	
	if(pWnd->GetDlgCtrlID() == IDC_HOST1_EPOCH){
		if(ptrData->hostInfo[0].CommStatus){
			pDC->SetBkColor(RGB(0,255,0));
		}
		else{
			pDC->SetBkColor(RGB(255,0,0));
		}
	}
	if(pWnd->GetDlgCtrlID() == IDC_HOST2_EPOCH){
		if(ptrData->hostInfo[1].CommStatus){
			pDC->SetBkColor(RGB(0,255,0));
		}
		else{
			pDC->SetBkColor(RGB(255,0,0));
		}
	}
	if(pWnd->GetDlgCtrlID() == IDC_KINS_EPOCH){
		if(ptrData->filesaveInfo.CommStatus){
			pDC->SetBkColor(RGB(0,255,0));
		}
		else{
			pDC->SetBkColor(RGB(255,0,0));
		}
	}
	return hbr;
}
