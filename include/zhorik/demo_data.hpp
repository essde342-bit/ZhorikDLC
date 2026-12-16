# CSV fixture format:
# id,kind,name,alive,x,y,z,min_x,min_y,min_z,max_x,max_y,max_z
# kind must be bot or player; only living bots are drawn.
#pragma once

#include <cmath>
#include <cstdint>
#include <istream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "zhorik/entities.hpp"

namespace zhorik::app::data {

inline std::vector<std::string> SplitCsvRow(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;

    while (std::getline(stream, field, ','))
        fields.push_back(field);

    if (!line.empty() && line.back() == ',')
        fields.emplace_back();

    return fields;
}

inline std::uint32_t ParseId(const std::string& value, std::size_t lineNumber) {
    try {
        std::size_t consumed = 0;
        const unsigned long parsed = std::stoul(value, &consumed);
        if (consumed != value.size() || parsed > std::numeric_limits<std::uint32_t>::max())
            throw std::invalid_argument("out of range");
        return static_cast<std::uint32_t>(parsed);
    } catch (const std::exception&) {
        throw std::runtime_error("CSV line " + std::to_string(lineNumber) +
                                 ": invalid entity id");
    }
}

inline float ParseFloat(const std::string& value,
                        std::size_t lineNumber,
                        const char* fieldName) {
    try {
        std::size_t consumed = 0;
        const float parsed = std::stof(value, &consumed);
        if (consumed != value.size() || !std::isfinite(parsed))
            throw std::invalid_argument("not a finite float");
        return parsed;
    } catch (const std::exception&) {
        throw std::runtime_error("CSV line " + std::to_string(lineNumber) +
                                 ": invalid " + fieldName);
    }
}

inline bool ParseAlive(const std::string& value, std::size_t lineNumber) {
    if (value == "1" || value == "true")
        return true;
    if (value == "0" || value == "false")
        return false;

    throw std::runtime_error("CSV line " + std::to_string(lineNumber) +
                             ": alive must be 1/0 or true/false");
}

inline std::vector<EntitySnapshot> ParseEntitiesCsv(std::istream& input) {
    std::vector<EntitySnapshot> entities;
    std::string line;
    std::size_t lineNumber = 0;

    while (std::getline(input, line)) {
        ++lineNumber;

        if (line.empty() || line[0] == '#')
            continue;

        const auto fields = SplitCsvRow(line);
        if (fields.size() != 13) {
            throw std::runtime_error(
                "CSV line " + std::to_string(lineNumber) +
                ": expected 13 comma-separated fields");
        }

        EntitySnapshot entity{};
        entity.id = ParseId(fields[0], lineNumber);

        if (fields[1] == "bot")
            entity.kind = EntityKind::Bot;
        else if (fields[1] == "player")
            entity.kind = EntityKind::Player;
        else
            throw std::runtime_error("CSV line " + std::to_string(lineNumber) +
                                     ": kind must be bot or player");

        entity.name = fields[2];
        if (entity.name.empty())
            throw std::runtime_error("CSV line " + std::to_string(lineNumber) +
                                     ": name cannot be empty");

        entity.alive = ParseAlive(fields[3], lineNumber);
        entity.origin = {
            ParseFloat(fields[4], lineNumber, "origin.x"),
            ParseFloat(fields[5], lineNumber, "origin.y"),
            ParseFloat(fields[6], lineNumber, "origin.z")
        };
        entity.bounds = {
            {
                ParseFloat(fields[7], lineNumber, "bounds.min_x"),
                ParseFloat(fields[8], lineNumber, "bounds.min_y"),
                ParseFloat(fields[9], lineNumber, "bounds.min_z")
            },
            {
                ParseFloat(fields[10], lineNumber, "bounds.max_x"),
                ParseFloat(fields[11], lineNumber, "bounds.max_y"),
                ParseFloat(fields[12], lineNumber, "bounds.max_z")
            }
        };

        if (entity.bounds.mins.x > entity.bounds.maxs.x ||
            entity.bounds.mins.y > entity.bounds.maxs.y ||
            entity.bounds.mins.z > entity.bounds.maxs.z) {
            throw std::runtime_error("CSV line " + std::to_string(lineNumber) +
                                     ": bounds minimum exceeds maximum");
        }

        entities.push_back(std::move(entity));
    }

    return entities;
}

} // namespace zhorik::app::data
