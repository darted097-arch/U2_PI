#pragma once

//#define SOCK_BUFF_SIZE	65535
#define SOCK_BUFF_SIZE	65535000

#define UDP_RCV_SOCK		1
#define UDP_SND_SOCK		2
#define UDP_BROADCAST_SOCK	3

class CMySocket {
public :
	unsigned int	m_hSocket;
	//WSADATA			wsaData;

	CMySocket ();
	~CMySocket ();
	bool Create (int Mode=UDP_RCV_SOCK, UINT unPort=0);
	bool Close ();
	bool Connect (char *ip, unsigned int portNo);
	int  RcvUDP (void *buf, int len);
	int  SndUDP (char *ip, void *buf, int len, int port);

public:
	struct sockaddr_in comm;
	//struct in_addr	m_latest_addr;		// 가장 최근에 수신한 데이터의 근원지 주소
};

