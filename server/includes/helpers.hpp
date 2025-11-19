#ifndef HELPERS_HPP
# define HELPERS_HPP

#include "Common.hpp"

std::vector<char>::iterator find_delimiter(std::vector<char> &request);
bool methods_allowed(const LocationConfig &location, const std::string method);


#endif