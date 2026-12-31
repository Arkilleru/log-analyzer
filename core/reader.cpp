#include "reader.h"

bool Reader::OpenFile(const std::string& path) {
    CloseFile();
    file_.open(path);
    return file_.is_open();
}

bool Reader::ReadLine(std::string& line) {
    return static_cast<bool>(std::getline(file_, line));
}

std::string Reader::ReadLine() {
    std::string line;
    ReadLine(line);
    return line;
}

bool Reader::MoreLines() {
    return file_.is_open() && file_.peek() != std::char_traits<char>::eof();
}

bool Reader::ReadFailed() const {
    return file_.bad() || (file_.fail() && !file_.eof());
}

void Reader::CloseFile() {
    if (file_.is_open()) {
        file_.close();
    }
    file_.clear();
}
