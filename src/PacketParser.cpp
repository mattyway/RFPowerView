#include "PacketParser.h"
#include <cstddef>

PacketParser::PacketParser()
{
}

PacketParser::~PacketParser()
{
}

bool PacketParser::parsePacket(const uint8_t *buffer, Packet& packet)
{
    if (buffer[1] < 10 || buffer[1] > 28) {
        packet.type = PacketType::UNKNOWN;
        packet.payload = std::monostate{};
        return false;
    }

    uint8_t length = buffer[1] + 2;
    parseHeader(buffer, packet);

    int dataOffset = parseAddressHeader(buffer, length, packet);
    if (dataOffset < 0) {
        return false;
    }

    if (!parsePayload(buffer, static_cast<uint8_t>(dataOffset), length, packet)) {
        packet.type = PacketType::UNKNOWN;
        packet.payload = std::monostate{};
        return false;
    }

    return true;
}

void PacketParser::parseHeader(const uint8_t *buffer, Packet& packet)
{
    packet.rollingCode1 = buffer[4];
    packet.rollingCode2 = buffer[11];
    packet.senderType = (buffer[2] == 0x10) ? SenderType::SHADE : SenderType::CONTROLLER;
    packet.physicalSource = (uint16_t)(buffer[7] << 8 | buffer[8]);
    packet.repeated = (buffer[9] == 0x85 || buffer[9] == 0x8D);
}

int PacketParser::parseAddressHeader(const uint8_t *buffer, uint8_t length, Packet& packet)
{
    if (buffer[10] == 0x04) {
        if (length < 14) {
            return -1;
        }
        BroadcastHeader header{};
        header.source = (uint16_t)(buffer[12] << 8 | buffer[13]);
        packet.header = header;
        return 14;
    }

    if (buffer[10] == 0x05 || buffer[10] == 0x15) {
        if (length < 16) {
            return -1;
        }
        UnicastHeader header{};
        header.destination = (uint16_t)(buffer[12] << 8 | buffer[13]);
        header.source = (uint16_t)(buffer[14] << 8 | buffer[15]);
        packet.header = header;
        return 16;
    }

    if (buffer[10] == 0x06) {
        GroupsHeader header{};
        size_t i = 12;
        while (i < length) {
            if (buffer[i] == 0x00) {
                if (i + 2 >= length) {
                    return -1;
                }
                header.source = (uint16_t)(buffer[i + 1] << 8 | buffer[i + 2]);
                packet.header = header;
                return static_cast<int>(i + 3);
            }
            header.groups.push_back(buffer[i]);
            i++;
        }
        return -1;
    }

    if (buffer[10] == 0x2C) {
        if (length < 24) {
            return -1;
        }
        BroadcastHeader header{};
        header.source = (uint16_t)(buffer[22] << 8 | buffer[23]);
        packet.header = header;
        return 12;
    }

    return -1;
}

bool PacketParser::parseDiscoveryPayload(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet)
{
    if (dataOffset + 12 > length) {
        return false;
    }

    DiscoveryPayload disc{};
    for (size_t i = 0; i < disc.uid.size(); i++) {
        disc.uid[i] = buffer[dataOffset + i];
    }
    disc.rfID = (uint16_t)(buffer[dataOffset + 8] | (buffer[dataOffset + 9] << 8));
    // Bytes dataOffset + 10..11 hold the logical source address parsed by parseAddressHeader()
    if (dataOffset + 13 <= length) {
        disc.hasShadeType = true;
        disc.shadeType = buffer[dataOffset + 12];
    }

    packet.type = PacketType::DISCOVERY;
    packet.payload = disc;
    return true;
}

bool PacketParser::parsePayload(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet)
{
    if (buffer[10] == 0x2C) {
        return parseDiscoveryPayload(buffer, dataOffset, length, packet);
    }

    if (dataOffset + 2 > length) {
        return false;
    }

    uint8_t b0 = buffer[dataOffset + 0];
    uint8_t b1 = buffer[dataOffset + 1];

    if (b0 == 0x52) {
        return parseSimpleCommand(buffer, dataOffset, packet);
    }

    if (b0 == 0x63 && b1 == 0x6A) {
        packet.type = PacketType::JOG;
        packet.payload = std::monostate{};
        return true;
    }

    if (b0 == 0x40 && b1 == 0x72) {
        return parseResetCommand(buffer, dataOffset, length, packet);
    }

    if (b0 == 0x43 && b1 == 0x44) {
        packet.type = PacketType::CONFIRM_DISCOVERY;
        packet.payload = std::monostate{};
        return true;
    }

    if (b0 == 0x70 && b1 == 0x03) {
        packet.type = PacketType::IDENTIFY_REPEATER;
        packet.payload = std::monostate{};
        return true;
    }

    if (buffer[10] == 0x15 && b0 == 0x08) {
        return parseGroupAssignment(buffer, dataOffset, length, packet);
    }

    if (b0 == 0x40 && b1 == 0x24) {
        return parseRepeaterCommand(buffer, dataOffset, length, packet);
    }

    if ((b0 == 0x3F || b0 == 0x21) && b1 == 0x46) {
        return parseFirmwarePacket(buffer, dataOffset, length, packet);
    }

    if ((b0 == 0x3F || b0 == 0x21) && b1 == 0x5A) {
        return parsePropertiesPacket(buffer, dataOffset, length, packet);
    }

    if (b0 == 0x53) {
        return parseSceneCommand(buffer, dataOffset, length, packet);
    }

    return false;
}

bool PacketParser::parseSimpleCommand(const uint8_t *buffer, uint8_t dataOffset, Packet& packet)
{
    switch (buffer[dataOffset + 1]) {
        case 0x53:
            packet.type = PacketType::STOP;
            break;
        case 0x44:
            packet.type = PacketType::CLOSE;
            break;
        case 0x55:
            packet.type = PacketType::OPEN;
            break;
        case 0x4C:
            packet.type = PacketType::CLOSE_SLOW;
            break;
        case 0x52:
            packet.type = PacketType::OPEN_SLOW;
            break;
        case 0x48:
            packet.type = PacketType::MOVE_TO_SAVED_POSITION;
            break;
        default:
            return false;
    }
    packet.payload = std::monostate{};
    return true;
}

bool PacketParser::parseResetCommand(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet)
{
    if (dataOffset + 4 > length) {
        return false;
    }

    uint8_t flagHigh = buffer[dataOffset + 2];
    uint8_t flagLow = buffer[dataOffset + 3];

    if (flagHigh == 0x10 && flagLow == 0x01) {
        packet.type = PacketType::CLEAR_MEMORY;
    } else if (flagHigh == 0x30 && flagLow == 0x01) {
        packet.type = PacketType::DELETE_SHADE;
    } else if (flagHigh == 0x00 && flagLow == 0x02) {
        packet.type = PacketType::CALIBRATE;
    } else {
        return false;
    }

    packet.payload = std::monostate{};
    return true;
}

bool PacketParser::parseSceneCommand(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet)
{
    if (dataOffset + 3 > length) {
        return false;
    }

    switch (buffer[dataOffset + 1]) {
        case 0x47:
            packet.type = PacketType::ACTIVATE_SCENE;
            break;
        case 0x43:
            packet.type = PacketType::STORE_SCENE;
            break;
        case 0x44:
            packet.type = PacketType::DELETE_SCENE;
            break;
        default:
            return false;
    }

    packet.payload = ScenePayload{buffer[dataOffset + 2]};
    return true;
}

bool PacketParser::parseGroupAssignment(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet)
{
    if (dataOffset + 3 > length || buffer[dataOffset + 2] != 0x01) {
        return false;
    }

    packet.type = PacketType::SET_GROUP;
    packet.payload = GroupPayload{buffer[dataOffset + 1]};
    return true;
}

bool PacketParser::parseRepeaterCommand(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet)
{
    if (dataOffset + 5 > length) {
        return false;
    }

    uint16_t cmdId = (uint16_t)(buffer[dataOffset + 2] << 8 | buffer[dataOffset + 3]);
    uint8_t dataLen = buffer[dataOffset + 4];
    if (dataOffset + 5 + dataLen > length) {
        return false;
    }

    RepeaterCommandPayload cmd{};
    cmd.commandId = cmdId;
    cmd.data.assign(buffer + dataOffset + 5, buffer + dataOffset + 5 + dataLen);

    packet.type = PacketType::REPEATER_COMMAND;
    packet.payload = cmd;
    return true;
}

bool PacketParser::parseFirmwarePacket(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet)
{
    if (dataOffset + 3 > length) {
        return false;
    }

    FirmwarePayload fw{};
    fw.target = static_cast<FirmwareTarget>(buffer[dataOffset + 2]);

    if (buffer[dataOffset + 0] == 0x3F) {
        packet.type = PacketType::GET_FIRMWARE;
    } else {
        packet.type = PacketType::REPORT_FIRMWARE;
        if (dataOffset + 7 <= length) {
            uint8_t b0 = buffer[dataOffset + 3];
            uint8_t b1 = buffer[dataOffset + 4];
            uint8_t b2 = buffer[dataOffset + 5];
            uint8_t b3 = buffer[dataOffset + 6];
            fw.build = (uint16_t)(b1 << 8 | b0);
            fw.minor = b2;
            fw.major = b3;
        }
    }

    packet.payload = fw;
    return true;
}

bool PacketParser::parsePropertiesPacket(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet)
{
    std::vector<Property> properties;
    if (!parseProperties(buffer, dataOffset + 2, length, properties)) {
        return false;
    }

    if (buffer[dataOffset + 0] == 0x21) {
        packet.type = PacketType::REPORT_PROPERTIES;
    } else {
        bool hasWrite = false;
        for (const auto& p : properties) {
            if (p.type == PropertyType::SET || p.type == PropertyType::SCENE) {
                hasWrite = true;
                break;
            }
        }
        packet.type = hasWrite ? PacketType::SET_PROPERTIES : PacketType::GET_PROPERTIES;
    }

    packet.payload = PropertiesPayload{properties};
    return true;
}

bool PacketParser::parseProperties(const uint8_t *buffer, uint8_t offset, uint8_t length, std::vector<Property>& properties)
{
    while (offset < length) {
        uint8_t propertyLength = buffer[offset];
        if (propertyLength < 2 || offset + propertyLength >= length) {
            // Malformed or truncated property entry
            return false;
        }
        PropertyType type;
        switch (buffer[offset + 1]) {
            case 0x40:
                type = PropertyType::SET;
                break;
            case 0x3F:
                type = PropertyType::FETCH;
                break;
            case 0x21:
                type = PropertyType::VALUE;
                break;
            case 0x53:
                type = PropertyType::SCENE;
                break;
            default:
                type = PropertyType::UNKNOWN;
                break;
        }
        uint8_t identifier = buffer[offset + 2];
        if (propertyLength == 2) {
            properties.push_back(Property{identifier, type, false, std::monostate{}});
        } else if (propertyLength == 3) {
            uint8_t value = buffer[offset + 3];
            properties.push_back(Property{identifier, type, true, value});
        } else if (propertyLength == 4) {
            uint16_t value = (uint16_t)(buffer[offset + 3] | buffer[offset + 4] << 8);
            properties.push_back(Property{identifier, type, true, value});
        } else if (propertyLength == 5 && type == PropertyType::SCENE) {
            uint8_t sceneID = buffer[offset + 3];
            uint16_t value = (uint16_t)(buffer[offset + 4] | buffer[offset + 5] << 8);
            properties.push_back(Property{identifier, type, true, ScenePropertyValue{sceneID, value}});
        }
        offset += propertyLength + 1;
    }
    return true;
}
