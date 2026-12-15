#include "parser.hpp"
#include <Arduino.h>
#include <string.h>

Parser::Parser() {}

CommandType Parser::ParseCommand(const char *input)
{
    if (input == nullptr)
    {
        Serial.println("Null command.");
        return CommandType::Unknown;
    }

    Serial.print("Parsing command: ");
    Serial.println(input);

    // direct matching for now

    // match known commands
    if (strcmp(input, "cm update") == 0)
    {
        Serial.println("Update command received.");
        return CommandType::Update;
    }

    if (strcmp(input, "cm reset") == 0)
    {
        Serial.println("Reset command received.");
        return CommandType::Reset;
    }

    Serial.println("Unknown command.");
    return CommandType::Unknown;
}