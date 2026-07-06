#include "Includes.hpp"

#include "log.hpp"
#include "time.hpp"
#include "nccDebugPrint.hpp"

// Embedded replacement for the mininet-v2 LOG: no filesystem, so every write goes to
// NccDebugPrint() (ITM/SWO) instead of an ofstream. m_filePath/m_fileName are kept
// as plain strings (no directory is ever created) purely so GetFilePath()/
// GetFileName() keep returning something meaningful to callers that build
// statistic-file *names* from them (e.g. BeamScheduler's per-UT DAMA log tag).

namespace tron
{

LOG::LOG(){}

LOG::LOG(std::string filePath, std::string name, bool logEnabled):
m_filePath(filePath),
m_fileName(name),
m_logEnabled(logEnabled)
{
}

void
LOG::CheckFileExist(std::string /*filePath*/, std::string /*name*/, bool /*erase*/)
{
}

void
LOG::WriteToFile(std::string oss)
{
    if(!m_logEnabled) return;

    std::string time = Time::Print(Time::Now());

    std::lock_guard<NccMutex> lock(m_writeMutex);
    NccDebugPrint("[" + time + "] [" + m_fileName + "] " + oss);
}

void
LOG::WriteToFileWithoutTime(std::string oss)
{
    if(!m_logEnabled) return;

    std::lock_guard<NccMutex> lock(m_writeMutex);
    NccDebugPrint(oss);
}

void
LOG::CleanAndWrite(std::string oss)
{
    WriteToFile(oss);
}

void
LOG::WriteToFile(std::string oss, std::string fpath, std::string name) // with file context
{
    if(!m_logEnabled) return;

    std::lock_guard<NccMutex> lock(m_writeMutex);
    NccDebugPrint("[" + fpath + name + "] " + oss);
}

void
LOG::CleanAndWrite(std::string oss, std::string fpath, std::string name) // with file context
{
    WriteToFile(oss, fpath, name);
}

}
