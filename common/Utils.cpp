// Utils.cpp
// Small helper functions shared by everyone.

#include "Utils.h"

#include <cctype>
#include <cstdlib>
#include <ctime>
#include <iostream>

// ---------------------------------------------------------------------------
// Time
// ---------------------------------------------------------------------------

long long currentTime()
{
    return (long long)std::time(nullptr);
}

std::string formatTime(long long time)
{
    std::time_t rawTime = (std::time_t)time;
    std::tm parts;
#ifdef _WIN32
    localtime_s(&parts, &rawTime);
#else
    localtime_r(&rawTime, &parts);
#endif
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &parts);
    return std::string(buffer);
}

// ---------------------------------------------------------------------------
// Text
// ---------------------------------------------------------------------------

// Splits "a|b|c" into {"a", "b", "c"}.
std::vector<std::string> splitLine(const std::string& line, char separator)
{
    std::vector<std::string> parts;
    std::string current = "";
    for (int i = 0; i < (int)line.size(); i++)
    {
        char c = line[i];
        if (c == separator)
        {
            parts.push_back(current);
            current = "";
        }
        else if (c != '\r')
        {
            current += c;
        }
    }
    parts.push_back(current);
    return parts;
}

// Removes spaces from the start and the end.
std::string trim(const std::string& text)
{
    int start = 0;
    int end = (int)text.size() - 1;
    while (start <= end && std::isspace((unsigned char)text[start]))
    {
        start++;
    }
    while (end >= start && std::isspace((unsigned char)text[end]))
    {
        end--;
    }
    if (start > end)
    {
        return "";
    }
    return text.substr(start, end - start + 1);
}

std::string toUpperCase(const std::string& text)
{
    std::string result = text;
    for (int i = 0; i < (int)result.size(); i++)
    {
        result[i] = (char)std::toupper((unsigned char)result[i]);
    }
    return result;
}

std::string toLowerCase(const std::string& text)
{
    std::string result = text;
    for (int i = 0; i < (int)result.size(); i++)
    {
        result[i] = (char)std::tolower((unsigned char)result[i]);
    }
    return result;
}

std::string removeBars(const std::string& text)
{
    std::string result = "";
    for (int i = 0; i < (int)text.size(); i++)
    {
        if (text[i] != '|' && text[i] != '\n' && text[i] != '\r')
        {
            result += text[i];
        }
    }
    return trim(result);
}

// Adds spaces after the text so columns line up in tables.
std::string padRight(const std::string& text, int width)
{
    std::string result = text;
    while ((int)result.size() < width)
    {
        result += " ";
    }
    return result + " ";
}

bool startsWith(const std::string& text, const std::string& start)
{
    if (start.size() > text.size())
    {
        return false;
    }
    return text.substr(0, start.size()) == start;
}

int toInt(const std::string& text)
{
    return std::atoi(text.c_str());
}

long long toLongLong(const std::string& text)
{
    return std::atoll(text.c_str());
}

// ---------------------------------------------------------------------------
// Keyboard input
// ---------------------------------------------------------------------------

// Shows the prompt and reads one line.
// All changes are saved straight away, so if the input ends (for example the
// window is closed) we can simply stop the program.
std::string askText(const std::string& prompt)
{
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line))
    {
        std::cout << "\nInput ended. Goodbye.\n";
        std::exit(0);
    }
    return trim(line);
}

// Keeps asking until the user types a whole number between smallest and largest.
int askNumber(const std::string& prompt, int smallest, int largest)
{
    while (true)
    {
        std::string text = askText(prompt);

        bool onlyDigits = !text.empty();
        for (int i = 0; i < (int)text.size(); i++)
        {
            if (!std::isdigit((unsigned char)text[i]))
            {
                onlyDigits = false;
            }
        }

        if (onlyDigits && text.size() < 6)
        {
            int number = toInt(text);
            if (number >= smallest && number <= largest)
            {
                return number;
            }
        }
        std::cout << "  Please enter a number from " << smallest << " to " << largest << ".\n";
    }
}

bool askYesNo(const std::string& prompt)
{
    while (true)
    {
        std::string answer = toLowerCase(askText(prompt + " (y/n): "));
        if (answer == "y" || answer == "yes")
        {
            return true;
        }
        if (answer == "n" || answer == "no")
        {
            return false;
        }
    }
}
