// Utils.h
// Small helper functions shared by everyone: time, text and keyboard input.

#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>

// ----- time (stored as seconds since 1970) -----
long long currentTime();
std::string formatTime(long long time);      // gives "YYYY-MM-DD HH:MM"

// ----- text -----
std::vector<std::string> splitLine(const std::string& line, char separator);
std::string trim(const std::string& text);
std::string toUpperCase(const std::string& text);
std::string toLowerCase(const std::string& text);
std::string removeBars(const std::string& text);   // removes '|' so text can be saved in our files
std::string padRight(const std::string& text, int width);
bool startsWith(const std::string& text, const std::string& start);
int toInt(const std::string& text);
long long toLongLong(const std::string& text);

// ----- keyboard input -----
std::string askText(const std::string& prompt);
int askNumber(const std::string& prompt, int smallest, int largest);
bool askYesNo(const std::string& prompt);

#endif
