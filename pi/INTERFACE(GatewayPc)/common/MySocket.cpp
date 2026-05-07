#include <winsock2.h>
#include <ws2tcpip.h>
#include "MySocket.h"
#include "Data.h"
#include "Util.h"

//#pragma comment (lib, "ws2_32.lib")

WSADATA		wsaData;
bool		fSocketInit	= false;
struct in_addr	g_latest_addr;		// 가장 최근에 수신한 데이터의 근원지 주소

CMySocket::CMySocket ()
{
//	if (false == fSocketInit) {
//		WSAStartup (MAKEWORD(2,2), &wsaData);
//		fSocketInit = true;
//	}
}

CMySocket::~CMySocket ()
{
	//WSACleanup();
}

bool CMySocket::Create (int Mode, UINT unPort)
{
	if (false == fSocketInit) {
		WSAStartup (MAKEWORD(2,2), &wsaData);
		fSocketInit = true;
	}

	if (0 > (m_hSocket = socket (AF_INET, SOCK_DGRAM, IPPROTO_UDP))) {
		CUtil::writeLog(0, NULL, "sockt() error");
		return (false);
	}
	
	memset((char *)&comm, 0, sizeof(sockaddr_in));
	comm.sin_family	= AF_INET;
	comm.sin_port = htons(unPort);
	if (Mode = UDP_RCV_SOCK) 
		comm.sin_addr.s_addr = htonl(INADDR_ANY);
	else if (Mode = UDP_BROADCAST_SOCK) 
		comm.sin_addr.s_addr = htonl(INADDR_BROADCAST);
	else 
		comm.sin_addr.s_addr = inet_addr("127.0.0.1");

	if (Mode == UDP_RCV_SOCK) {
		if (SOCKET_ERROR == bind(m_hSocket, (struct sockaddr*)&comm, sizeof(comm))) {
			CUtil::writeLog(0, NULL, "bind() error");
			return (false);
		}
	}

	int	nSendBufSize	= SOCK_BUFF_SIZE;
	int nRecvBufSize	= SOCK_BUFF_SIZE;
	int size_nSendBufSize = sizeof(nSendBufSize);
	int size_nRecvBufSize = sizeof(nRecvBufSize);

	if (0 > setsockopt (m_hSocket, SOL_SOCKET, SO_SNDBUF, (const char *)&nSendBufSize, sizeof(nSendBufSize))) {
		CUtil::writeLog(0, NULL, "setsockopt() SO_SNDBUF error");
		return (false);
	}
	if (0 > getsockopt (m_hSocket, SOL_SOCKET, SO_SNDBUF, (char *)&nSendBufSize, &size_nSendBufSize)) {
		CUtil::writeLog(0, NULL, "getsockopt() SO_SNDBUF error");
		return (false);
	}
	CUtil::writeLog(0, NULL, "getsockopt() SO_SNDBUF =(%d)", nSendBufSize);

	if (0 > setsockopt (m_hSocket, SOL_SOCKET, SO_RCVBUF, (const char *)&nRecvBufSize, sizeof(nRecvBufSize))) {
		CUtil::writeLog(0, NULL, "setsockopt() SO_RCVBUF error");
		return (false);
	}
	if (0 > getsockopt (m_hSocket, SOL_SOCKET, SO_RCVBUF, (char *)&nRecvBufSize, &size_nRecvBufSize)) {
		CUtil::writeLog(0, NULL, "getsockopt() SO_RCVBUF error");
		return (false);
	}
	CUtil::writeLog(0, NULL, "getsockopt() SO_RCVBUF =(%d)", nRecvBufSize);

	int nTimeout = 1;
	if (0 > setsockopt (m_hSocket, SOL_SOCKET, SO_RCVTIMEO, (const char *)&nTimeout, sizeof(nTimeout))) {
		CUtil::writeLog(0, NULL, "setsockopt() SO_RCVTIMEO error");
		return (false);
	}
	if (0 > setsockopt (m_hSocket, SOL_SOCKET, SO_SNDTIMEO, (const char *)&nTimeout, sizeof(nTimeout))) {
		CUtil::writeLog(0, NULL, "setsockopt() SO_SNDTIMEO error");
		return (false);
	}

	if (Mode = UDP_BROADCAST_SOCK) {
		int nBroadcast = 1;
		if (0 > setsockopt (m_hSocket, SOL_SOCKET, SO_BROADCAST, (const char *)&nBroadcast, sizeof(nBroadcast))) {
			CUtil::writeLog(0, NULL, "setsockopt() SO_BROADCAST error");
			return (false);
		}
	}

	return (true);
}

bool CMySocket::Close ()
{
	if (SOCKET_ERROR == closesocket(m_hSocket)) {
		return (false);
	}
	else {
		return (true);
	}
}

int CMySocket::RcvUDP (void *buf, int len)
{
	struct sockaddr_in src_addr;
	int src_len = sizeof(src_addr);
	int nread = 0;

	nread = recvfrom (m_hSocket, (char *)buf, len, 0, (struct sockaddr *)&src_addr, &src_len);

//	CUtil::writeLog(0, NULL, "recvfrom() = [%d] len=[%d]", nread, len);
//	CUtil::writeLog(0, NULL, "recvfrom() = [%s] ", buf);
//	CUtil::writeLog(0, NULL, "16 recvfrom() = [%x] ", buf);

	g_latest_addr = src_addr.sin_addr;

	return nread;
}

int CMySocket::SndUDP (char *ip, void *buf, int len, int port)
{

	int nsend = 0;

	struct sockaddr_in new_sockaddr;

	memset((char *)&new_sockaddr, 0, sizeof(sockaddr_in));
	new_sockaddr.sin_family = AF_INET;
	new_sockaddr.sin_port = htons(port);
	new_sockaddr.sin_addr.s_addr = inet_addr(ip);

	nsend = sendto (m_hSocket, (char *)buf, len, 0, (struct sockaddr *)&new_sockaddr, sizeof(sockaddr_in));
	CUtil::writeLog(0, NULL, "sendto() = [%d] len=[%d] port=[%d]", nsend, len, port);

	return nsend;
}
