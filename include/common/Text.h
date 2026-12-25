#pragma once
#include <string>
#include <vector>

// Reading text. The parse functions throw std::runtime_error if the text is not valid.

std::string trim(const std::string &s);
std::string stripComment(const std::string &line); // everything from the first # that is not inside quotes
std::string collapseSpaces(const std::string &s);
std::vector<std::string> splitList(std::string s); // items separated by commas or spaces

std::string parseString(const std::string &s); // in quotes, with \n, \t, \0, \" and \\ replaced
int parseInt(const std::string &s);            // decimal or 0x hexadecimal, up to 32 bits
float parseFloat(const std::string &s);        // such as 1.5, -2e-3, inf or nan
