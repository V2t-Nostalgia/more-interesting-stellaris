// SPDX-License-Identifier: MIT
#pragma once
#include <windows.h>
#include <filesystem>
#include <string>
#include <fstream>
#include <stdexcept>
#include <vector>
inline int runGame(const std::filesystem::path& exe,std::wstring& cmd,const std::filesystem::path& game,
                   STARTUPINFOW si,std::ofstream& log){
    auto require=[](bool yes,const char* msg){if(!yes)throw std::runtime_error(msg);};
    struct Owned { HANDLE h; ~Owned(){if(h)CloseHandle(h);} };
    Owned job{CreateJobObjectW(nullptr,nullptr)};
    require(job.h!=nullptr,"Cannot create game job");
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
    info.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE|JOB_OBJECT_LIMIT_ACTIVE_PROCESS;
    info.BasicLimitInformation.ActiveProcessLimit=1;
    require(SetInformationJobObject(job.h,JobObjectExtendedLimitInformation,&info,sizeof info),"Game job limits");
    SIZE_T size{};
    InitializeProcThreadAttributeList(nullptr,1,0,&size);
    std::vector<BYTE> storage(size);
    STARTUPINFOEXW sx{};sx.StartupInfo=si;sx.StartupInfo.cb=sizeof sx;
    sx.lpAttributeList=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
    require(InitializeProcThreadAttributeList(sx.lpAttributeList,1,0,&size),"Game job attributes");
    struct DeleteList { LPPROC_THREAD_ATTRIBUTE_LIST list;~DeleteList(){DeleteProcThreadAttributeList(list);} } attributes{sx.lpAttributeList};
    require(UpdateProcThreadAttribute(sx.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_JOB_LIST,&job.h,sizeof(HANDLE),nullptr,nullptr),"Game job attachment");
    PROCESS_INFORMATION pi{};
    require(CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,EXTENDED_STARTUPINFO_PRESENT|CREATE_SUSPENDED,
                           nullptr,game.c_str(),&sx.StartupInfo,&pi),"Cannot start game");
    Owned process{pi.hProcess},thread{pi.hThread};
    try {
        BOOL inJob=FALSE;
        require(IsProcessInJob(process.h,job.h,&inJob)&&inJob,"Game job membership");
        log<<"game "<<pi.dwProcessId<<" "<<pi.dwThreadId<<std::endl;
        require(ResumeThread(thread.h)==1,"Cannot resume game");
        require(WaitForSingleObject(process.h,INFINITE)==WAIT_OBJECT_0,"Cannot wait for game");
    }catch(...){
        TerminateJobObject(job.h,1);WaitForSingleObject(process.h,INFINITE);throw;
    }
    DWORD code{};require(GetExitCodeProcess(process.h,&code),"Game exit");
    log<<"exit "<<code<<std::endl;
    return int(code);
}
