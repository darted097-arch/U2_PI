#pragma once

#include <fstream>
#include <sys/timeb.h>
#include <time.h>

using namespace std;

class CUtil
{
public:
	CUtil(void);
	~CUtil(void);

static void	writeLog(int No, char *message, const char* format, ...);

static void getCurDateTime4Log(char *buf);
static void getDateTime4Kins(char *buf, unsigned int sec);
static void getCurDateTime4Kins(char *buf);

static void getDateTime(char *buf, unsigned int sec);
static void getCurDateTime(char *buf);
static void getDateTime_NoSpace(char *buf, unsigned int sec);
static void getCurDateTime_NoSpace(char *buf);
static void getCurDate_NoSpace(char *buf);
static void getTimeString(char *buf, unsigned int sec);
static void addmessage (int No, char *message);
static bool CvtDateForm(char *dest, char *src);

static void RightTrim(char *buf, int pos);
};


