if not "%1"=="am_admin" (powershell start -verb runas '%0' am_admin & exit /b)
net stop PmsHostDataReceiver
copy D:\_code\PI\INTERFACE(GatewayPc)\CppWindowsService\Release\PmsInterface_SVC.exe C:\PMS_INTERFACE\
net start PmsHostDataReceiver
