
#include "windows.h"
#include "Util.h"
#include "Data.h"
#include "atltime.h"


CUtil::CUtil(void)
{
}

CUtil::~CUtil(void)
{
}

void CUtil::getCurDateTime4Log(char *buf)
{
	if (buf == NULL) return;

	struct tm tms;
	struct _timeb time;

	_ftime (&time);
	tms = *localtime (&time.time);

	sprintf (buf, "%02d/%02d %02d:%02d:%02d.%03d", tms.tm_mon+1, tms.tm_mday, tms.tm_hour, tms.tm_min, tms.tm_sec, time.millitm);
}
void  CUtil::getDateTime4Kins(char *buf, unsigned int sec)
{
	if (buf == NULL) return;

	struct tm tms;

	tms = *(localtime ((time_t *) &sec));
	tms.tm_year += 1900;
	tms.tm_mon += 1;

	sprintf(buf, "%02d/%02d/%02d %02d:%02d:%02d", tms.tm_mon, tms.tm_mday, (tms.tm_year)-2000, tms.tm_hour, tms.tm_min, tms.tm_sec);
}

void  CUtil::getTimeString(char *buf, unsigned int sec)
{
	if (buf == NULL) return;

	struct tm tms;

	tms = *(localtime ((time_t *) &sec));
	tms.tm_year += 1900;
	tms.tm_mon += 1;

	sprintf(buf, "%02d:%02d:%02d(%d)", tms.tm_hour, tms.tm_min, tms.tm_sec,sec);
}

void  CUtil::getCurDateTime4Kins(char *buf)
{
	if (buf == NULL) return;

	struct tm tms;
	struct _timeb time;

	_ftime(&time);
	tms = *localtime (&time.time);

	tms.tm_year += 1900;
	tms.tm_mon += 1;

	sprintf(buf, "%02d/%02d/%2d%02d:%02d:%02d", tms.tm_mon, tms.tm_mday, tms.tm_year, tms.tm_hour, tms.tm_min, tms.tm_sec);
}
void  CUtil::getDateTime(char *buf, unsigned int sec)
{
	if (buf == NULL) return;

	struct tm tms;

	tms = *(localtime ((time_t *) &sec));
	tms.tm_year += 1900;
	tms.tm_mon += 1;

	CTime time(tms.tm_year, tms.tm_mon, tms.tm_mday, tms.tm_hour, tms.tm_min, tms.tm_sec);
	CString s = time.Format(_T("%b"));
	USES_CONVERSION;
	char *ss = T2A(s);
	

	sprintf(buf, "%02d-%s-%04d %02d:%02d:%02d", tms.tm_mday, ss, tms.tm_year, tms.tm_hour, tms.tm_min, tms.tm_sec);
}
void  CUtil::getDateTime_NoSpace(char *buf, unsigned int sec)
{
	if (buf == NULL) return;

	struct tm tms;

	tms = *(localtime ((time_t *) &sec));
	tms.tm_year += 1900;
	tms.tm_mon += 1;

	sprintf(buf, "%04d%02d%02d%02d%02d%02d", tms.tm_year, tms.tm_mon, tms.tm_mday, tms.tm_hour, tms.tm_min, tms.tm_sec);
}
void  CUtil::getCurDateTime(char *buf)
{
	if (buf == NULL) return;

	struct tm tms;
	struct _timeb time;

	_ftime(&time);
	tms = *localtime (&time.time);

	tms.tm_year += 1900;
	tms.tm_mon += 1;

	sprintf(buf, "%04d/%02d/%02d %02d:%02d:%02d", tms.tm_year, tms.tm_mon, tms.tm_mday, tms.tm_hour, tms.tm_min, tms.tm_sec);
}
void CUtil::getCurDateTime_NoSpace(char *buf)
{
	if (buf == NULL) return;

	struct tm tms;
	struct _timeb time;

	_ftime(&time);
	tms = *localtime (&time.time);

	tms.tm_year += 1900;
	tms.tm_mon += 1;

	sprintf(buf, "%04d%02d%02d%02d%02d%02d", tms.tm_year, tms.tm_mon, tms.tm_mday, tms.tm_hour, tms.tm_min, tms.tm_sec);
}
void CUtil::getCurDate_NoSpace(char *buf)
{
	if (buf == NULL) return;

	struct tm tms;
	struct _timeb time;

	_ftime(&time);
	tms = *localtime (&time.time);

	tms.tm_year += 1900;
	tms.tm_mon += 1;

	sprintf(buf, "%04d%02d%02d%", tms.tm_year, tms.tm_mon, tms.tm_mday);
}
////////////////////////////////////////////////////////////////////////////////////////////
extern DATA gData, *ptrSHM;
////////////////////////////////////////////////////////////////////////////////////////////

void CUtil::writeLog(int No, char *message, const char* format, ...)
{
	char		fName[50], date[64];
	char		msg[1024], datetime[64];
	ofstream	eventFile;


	getCurDate_NoSpace(date);
	sprintf(fName, "C:\\PMS_INTERFACE\\PROGLOG\\proglog%s.txt", date);
	eventFile.open (fName, ios::out|ios::app);

	if (! eventFile.is_open()) {
		eventFile.open (fName);
		if (! eventFile.is_open()) return;
	}	
	va_list argptr;
	va_start(argptr, format);
	vsprintf(msg, format, argptr);
	va_end(argptr);

	memset(datetime, 0, 64);
	getCurDateTime4Log(datetime);

	if (gData.debuglogging_skip == 0)
		eventFile << "[" << datetime << "] ([" << dec << No << "]) " << msg << endl;
	eventFile.close();

	if (message != NULL) sprintf(message, "[%s] %s", datetime, msg);
	
	return;
}


void CUtil::RightTrim(char *buf, int pos)
{
	if (buf == NULL) return;

	for (int i = (pos-1); i >= 0; i--) {
		if (*(buf+i) == ' ' || *(buf+i) == 0) *(buf+i) = 0;
		else break;
	}
}

void CUtil::addmessage (int No, char *message)
{
	char msg[256];;
	if (No != 1 && No != 2 && No != 3) {
		CUtil::writeLog(0, msg, "%s No(%d) error", __FUNCTION__, No);  
	}

	if (message == NULL) return;
	if (strlen(message) > (MESSAGE_LEN-1)) return;
	if (No < 1 || No > 3) return;

	memset((char *)(ptrSHM->curmsg[No-1]), 0, MESSAGE_LEN);
	strcpy((char *)(ptrSHM->curmsg[No-1]), message);
	ptrSHM->curmsg_flag[No-1] = 1;
}

// 2014/05/30 -> 30-May-2014
bool CUtil::CvtDateForm(char *dest, char *src)
{
	if (dest == NULL || src == NULL) return false;
	if (8 != strlen(src)) return false;
	for (int i = 0; i < 8; i++) {
		if (i == 2 || i == 5) continue;
		if (src[i] >= '0' && src[i] <= '9') continue;
		else return false;
	}

	int _year, _mon, _mday;
	sscanf(src, "%d/%d/%d", &_mon, &_mday, &_year);

	struct tm tms;
	time_t _datetime1;

	time(&_datetime1);
	tms = *(localtime (&_datetime1));

	tms.tm_year = _year + 100;
	tms.tm_mon = _mon - 1;
	tms.tm_mday = _mday;

	strftime(dest, 256, "%d-%b-%Y", &tms);	

	return true;
}


