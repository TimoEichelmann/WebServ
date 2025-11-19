#include "../includes/Tokenizer.hpp"
/*
    Remove comments (#)

    Keep symbols like {, }, and ; as separate tokens

    Allow multi-line statements
    Example output: listen 127.0.0.1:8080;
    → ["listen", "127.0.0.1:8080", ";"]
*/

bool isSpecialChar(char c) {
    return c == '{' || c == '}' || c == ';';
}

std::vector<std::string> tokenize(const std::string &configContent)
{
    std::vector<std::string> tokens;
    std::string token;

    for (size_t i = 0; i < configContent.size(); i++)
    {
        char c = configContent[i];

        //skip comments
        if (c == '#') {
            while ( i < configContent.size() && configContent[i] != '\n')
                i++;
            continue;
        }

        //handle special characters
        if (isSpecialChar(c)) {
            if (!token.empty()) { //If a token is being built and a special char is encountered, the current token must be finalized and added to the tokens vector before processing the special char.
                tokens.push_back(token);
                token.clear(); //After adding the current token to the tokens vector, the token string must be reset to start building the next token.
            }
            tokens.push_back(std::string(1, c)); //Add the special char as a separate token
        }
        else if (isspace(c)) {
            if (!token.empty()){
                tokens.push_back(token);
                token.clear();
            }
        }
        else 
            token += c; //Add the character to the current token
    }

    if (!token.empty()) { //If there is a token left at the end of the string, add it to the tokens vector.
        tokens.push_back(token);
    }
    return tokens;
}