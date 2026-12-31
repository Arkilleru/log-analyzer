#pragma once

#include <fstream>
#include <string>

class Reader {
public:
    bool OpenFile(const std::string& path);
    bool ReadLine(std::string& line);
    std::string ReadLine();
    bool MoreLines();
    bool ReadFailed() const;
    void CloseFile();

private:
    std::ifstream file_;
};
