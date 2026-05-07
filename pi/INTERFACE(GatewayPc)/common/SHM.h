#include	<iostream>
#include	<cstring>
#include	<string>

#pragma once

class CSHM
{
private:
	HANDLE	hMapFile;
	LPTSTR  pBuf;

public:
	CSHM();
	~CSHM(void);
	LPTSTR Open(wchar_t *shmName_new, int size);
	void Close();
	bool GetSecurityDescriptor(SECURITY_DESCRIPTOR& sd, SECURITY_ATTRIBUTES& sa);

};
