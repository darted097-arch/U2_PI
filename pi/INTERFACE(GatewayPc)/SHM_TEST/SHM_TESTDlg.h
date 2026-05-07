
// SHM_TESTDlg.h : 헤더 파일
//
#include "SHM.h"
#include "Data.h"
#include "MySocket.h"

#pragma once


// CSHM_TESTDlg 대화 상자
class CSHM_TESTDlg : public CDialog
{
// 생성입니다.
public:
	CSHM_TESTDlg(CWnd* pParent = NULL);	// 표준 생성자입니다.

// 대화 상자 데이터입니다.
	enum { IDD = IDD_SHM_TEST_DIALOG };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 지원입니다.

	// SHM TEST
	////////////////////////////////////////////////////////////////
	CString mEdit1, mEdit2, mEdit3, mEdit4, mEdit5;
	CMySocket sock1, sock2, sock3, sock4;
	CSHM simple_shm;
	DATA *ptrData;
	////////////////////////////////////////////////////////////////


// 구현입니다.
protected:
	HICON m_hIcon;

	// 생성된 메시지 맵 함수
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnBnClickedOk();
	afx_msg void OnBnClickedButton1();
	afx_msg void OnAcnStartAnimate1();
	afx_msg void OnStnClickedStatic1Ip();
	CString m_Host1_IP;
	CString m_host1_port;
	CString m_host1_server;
	CString m_host1_db;
	CString m_host1_epoch;
	CString m_host2_ip;
	CString m_host2_port;
	CString m_host2_server;
	CString m_host2_db;
	CString m_host2_epoch;
	CString m_kins_ip;
	CString m_kins_port;
	CString m_kins_epoch;
	CString m_host1_ip;
	CEdit m_editlog;
	CString m_edit_host2;
	CString m_edit_kins;
	CEdit *pHost1Edit;
	CEdit *pHost2Edit;
	CEdit *pKinsEdit;
	CListBox *pListHost1;
	CListBox *pListHost2;
	CListBox *pListKins;
	bool bStatus1;
	bool bStatus2;
	bool bStatus3;
	bool bLedStatus1;
	bool bLedStatus2;
	bool bLedStatus3;
	CBrush m_RedBrush;
	CBrush m_GreenBrush;
	afx_msg void OnBnClickedButton2();
	afx_msg void OnBnClickedButton3();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
};
