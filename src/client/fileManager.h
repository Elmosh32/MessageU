#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

const std::string SERVER_INFO_FILE_NAME = "server.info";
const std::string USER_DATA_FILE_NAME = "my.info";

class FileManager {
   public:
    FileManager();
    void saveFile(const std::string& a_filename, const std::vector<uint8_t>& a_fileData);
    std::vector<uint8_t> retrieveFile(const std::string& a_filename);
    void deleteFile(const std::string& a_filename);
    std::vector<std::string> listFiles();
    bool isRegistered();
    std::pair<std::string, std::string> get_server_info();

   private:
    bool fileExists(const std::string& a_filename);

    std::string m_directory;
    std::string m_fileExtension;
    std::string m_fileList;
    std::string m_filePath;
    std::string m_fileName;
    std::string m_fileData;
    std::ifstream m_file;
    std::ofstream m_outputFile;
    std::vector<std::string> m_files;
    std::vector<uint8_t> m_data;
};