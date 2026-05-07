#pragma once


typedef unsigned char		boolean;
typedef unsigned char		ubyte;
typedef unsigned char		uint8;
typedef char				int8;
typedef unsigned short		uint16;
typedef short				int16;
typedef unsigned int		uint32;
typedef int					int32;

typedef unsigned short		u_short;
typedef unsigned char		u_char;

const short  bOOSCAN   = 0x4000;      // out of scan
const short  bOCHEK    = 0x2000;      // out of alarm check
const short  bENVAL    = 0x1000;      // enable inserted value
const short  bUNRELI   = 0x0800;      // unreliable
const short  bQUES     = 0x0400;      // questionable
const short  bALSCAN   = 0x0200;      // alarmed last scan
const short  bFLSCAN   = 0x0100;      // failed last scan
const short  bBLSCAN   = 0x0080;      // bad last scan
const short  bCURSTT   = 0x0040;      // digital state (for xfer)
const short  bNEWSTA   = 0x001F;      // new status mask

const float  BAD_VALUE = -99999.0;

const int AO         =   1;   // analog outputs
const int QA         =   2;   // composed analog
const int XA         =   3;   // calculated analog
const int KO         =   4;   // constant
const int AL         =   5;   // analog link inputs (non-PDAS)
const int AI         =   6;   // analog inputs
const int PI         =   7;   // pulse accumulation input
const int FI         =   8;   // frequency input
const int ROD        =   9;
const int FD         =   10;  // FIDAS input
const int TP1        =   11;  // DALCAL digital loopback test input
const int TP2        =   12;  // DALCAL analog calibration voltage input
const int TP3        =   13;  // DALCAL system monitoring input
const int HJ         =   14;  // HJTC heater power output
const int WD         =   15;  // WatchDog Timer output
               // digital
const int MINDIGTYPE =   16;
const int CI         =   16;   // contact input
const int DI         =   17;   // interrupt input
const int SOE        =   18;   // SOE input
const int BCI        =   19;   // binary coded decimal input
const int DL         =   20;   // digital link inputs (non-PDAS)       
const int QD         =   21;   // composed digital
const int XD         =   22;   // calculated digital
const int CO         =   23;   // contact output
const int BCO        =   24;   // binary coded decimal output

const int NPTYPES    =   24;


