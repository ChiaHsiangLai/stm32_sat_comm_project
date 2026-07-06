#pragma once
#include "Includes.hpp"
#include "nccMutex.hpp"

// Embedded replacement for the mininet-v2 LOG class: there is no filesystem, so
// every WriteToFile()/CleanAndWrite() overload is routed to a single debug-print
// sink (see log.cpp) instead of per-path files. The public API is unchanged so the
// many `m_log->WriteToFile(...)` call sites throughout the ported model files
// (frame.cpp, superframe.cpp, beamScheduler.cpp, Dama, ...) need no edits.
// m_filePath/m_fileName are kept only because BeamScheduler/NccMac read them back
// via GetFilePath()/GetFileName() to build per-UT statistic-file *names*, which are
// now just prepended to the printed line rather than used as an actual path.

namespace tron
{

class LOG
{

    public:

        // Default constructor; creates a disabled/uninitialized logger.
        LOG();

        // Constructs a logger bound to a specific file; logEnabled gates all write calls.
        LOG(std::string filePath, std::string name, bool logEnabled = true);

        // No-op in the embedded build (no filesystem to check/create/erase).
        void CheckFileExist(std::string filePath, std::string name, bool erase);

        // Prints a timestamped line to the debug sink.
        void WriteToFile(std::string oss);

        // Prints a timestamped line to the debug sink, tagged with an explicit path/name.
        void WriteToFile(std::string oss, std::string fpath, std::string name);

        // Prints a line to the debug sink without prepending a timestamp.
        void WriteToFileWithoutTime(std::string oss);

        // Embedded build: identical to WriteToFile (nothing to "overwrite" without a file).
        void CleanAndWrite(std::string oss);

        // Embedded build: identical to WriteToFile (nothing to "overwrite" without a file).
        void CleanAndWrite(std::string oss, std::string fpath, std::string name);

        // Returns the directory path component recorded at construction time.
        std::string GetFilePath()
        {
            return m_filePath;
        }

        // Returns the base filename recorded at construction time.
        std::string GetFileName()
        {
            return m_fileName;
        }

        // Resets both the string buffer and the error-state flags of an ostringstream for reuse.
        inline void ClearOss(std::ostringstream& oss)
        {
            oss.str("");    // clear the buffer
            oss.clear();    // reset state flags (goodbit)
        }

    private:

        // Directory component of the log file path (kept only for GetFilePath()).
        std::string m_filePath;
        // Filename component of the log file path (kept only for GetFileName()).
        std::string m_fileName;
        // Serializes debug-sink writes across FreeRTOS tasks.
        NccMutex m_writeMutex;
        // When false, all write operations are silently skipped.
        bool m_logEnabled;

};

}
