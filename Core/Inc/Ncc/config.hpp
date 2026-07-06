#pragma once
#include "Includes.hpp"

namespace tron
{

class Config
{
    public:

        // Returns the singleton instance so the same config store is shared across the whole process.
        static Config& GetInstance()
        {
            static Config instance;
            return instance;
        }

        // Deleted to prevent copying the singleton.
        Config(const Config&) = delete;
        // Deleted to prevent copy-assignment of the singleton.
        Config& operator=(const Config&) = delete;

        // Parses a key=value config file from disk and populates the internal store.
        bool LoadFromFile(const std::string& path);

        // Inserts or overwrites a single config entry at runtime without touching the file.
        void SetValue(const std::string& key, const std::string& value);

        // Looks up and returns the string value associated with key.
        std::string GetValue(const std::string& key);

        // Dumps the current config store to a file for reproducibility / debugging.
        void OutputConfigFile(const std::string& folder, const std::string& filename);

    private:

        // Private constructor enforces singleton access via GetInstance().
        Config() {}
        // Stores all key-value pairs loaded from file or set at runtime.
        std::unordered_map<std::string, std::string> m_configs;
        // Preserves the original insertion order so the output file mirrors the input file.
        std::vector<std::string> m_order;
};

}
