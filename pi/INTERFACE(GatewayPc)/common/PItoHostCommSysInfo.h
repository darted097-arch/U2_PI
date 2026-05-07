#pragma once

// host information structure
typedef struct
{
	char	hostName[40];	// Host name 
	char	hostIP[20];		// Host IP
	uint16	hostPortID;		// Host port number

	uint16	master;			// Which is master (0/1)

	char 	datetime[32];	// last Rcv/Snd Time
	bool	CommStatus;
} _hostInfo;


typedef struct 
{
	char 	datetime[32];	
	bool	CommStatus;
} _filesaveInfo;


