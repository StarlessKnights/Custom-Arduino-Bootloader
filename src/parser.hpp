#pragma once

enum class CommandType
{
    Unknown,
    Update,
    Reset
};

class Parser
{
public:
    Parser();

    CommandType ParseCommand(const char *input);
};