#pragma once

#include "PItoHostCommType.h"
#include "PItoHostCommSvc.h"
#include "PItoHostCommSysInfo.h"

#define MESSAGE_LEN	256

typedef struct {

	int debuglogging_skip;
	int remove_interval;
	int select_timeout;
//	char almsoe_filepath[64];
	char pi_filepath[64];
//	char care_filepath[64];
//	char log_pidname[64];
//	int erds_broadcast;

	char curmsg[3][MESSAGE_LEN];
	int	 curmsg_flag[3];

	_hostInfo hostInfo[2];
	_filesaveInfo filesaveInfo;
} DATA;




















