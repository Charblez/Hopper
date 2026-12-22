//---------------------------------------------------------------------------
// Filename: SystemMemory.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "SystemMemory.h"
//---------------------------------------------------------------------------

#include <QtGlobal>

#if defined(Q_OS_WIN)
#include <qt_windows.h>
#elif defined(Q_OS_MACOS)
#include <sys/sysctl.h>
#else
#include <unistd.h>
#endif

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
int SystemMemory::installedMb()
{
    quint64 bytes = 0;

#if defined(Q_OS_WIN)
    MEMORYSTATUSEX status = {};
    status.dwLength = sizeof(status);
    if(GlobalMemoryStatusEx(&status)) bytes = status.ullTotalPhys;
#elif defined(Q_OS_MACOS)
    size_t size = sizeof(bytes);
    if(sysctlbyname("hw.memsize", &bytes, &size, nullptr, 0) != 0) bytes = 0;
#else
    const long pages = sysconf(_SC_PHYS_PAGES);
    const long pageSize = sysconf(_SC_PAGE_SIZE);
    if(pages > 0 && pageSize > 0) bytes = quint64(pages) * quint64(pageSize);
#endif

    return int(bytes / (1024 * 1024));
}
