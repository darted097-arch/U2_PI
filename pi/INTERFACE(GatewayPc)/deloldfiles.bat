forfiles /P C:\PMS_INTERFACE /S /M *log*.txt /D -30 /C "cmd /c del @path"
forfiles /P C:\PMS_INTERFACE /S /M data*.csv /D -3 /C "cmd /c del @path"
