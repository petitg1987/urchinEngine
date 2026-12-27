#pragma once

#include <string>
#include <cstdint>

namespace urchin {

    class SystemInfo {
        public:
            enum KeyboardLayout {
                DEFAULT,
                AZERTY
            };

            SystemInfo() = delete;

            static std::string retrieveOsInfo();
            static unsigned int retrieveCpuCores();
            static uint64_t retrieveTotalMemory();
            static uint64_t retrieveUsedMemory();
            static std::string retrieveGraphicsCardNames();
            static std::string retrieveLibcVersion();

            static std::string homeDirectory();
            static std::string userDataDirectory();
            static std::string executableDirectory();

            static KeyboardLayout keyboardLayout();
            static std::string userLanguage();

        private:
            static std::string getEnvVariable(const std::string&);
            static std::string extractPropertyValue(const std::string&, const std::string&);
    };

}
