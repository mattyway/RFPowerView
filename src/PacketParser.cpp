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
    packet.rollingCode1 = buffer[4];
    packet.rollingCode2 = buffer[11];
    packet.senderType = (buffer[2] == 0x10) ? SenderType::SHADE : SenderType::CONTROLLER;
    packet.physicalSource = (uint16_t)(buffer[7] << 8 | buffer[8]);
    packet.repeated = (buffer[9] == 0x85 || buffer[9] == 0x8D);

    if (buffer[10] == 0x2C) {
        uint8_t length = buffer[1] + 2;
        if (length < 24) {
            return false;
        }
        BroadcastHeader header{};
        header.source = (uint16_t)(buffer[22] << 8 | buffer[23]);
        packet.header = header;

        DiscoveryPayload disc{};
        for (size_t i = 0; i < disc.uid.size(); i++) {
            disc.uid[i] = buffer[12 + i];
        }
        disc.rfID = (uint16_t)(buffer[20] | (buffer[21] << 8));
        if (length >= 25) {
            disc.hasShadeType = true;
            disc.shadeType = buffer[24];
        }
        packet.type = PacketType::DISCOVERY;
        packet.payload = disc;
        return true;
    }

    int dataOffset = -1;
    if (buffer[10] == 0x04) {
        BroadcastHeader header{};
        header.source = (uint16_t)(buffer[12] << 8 | buffer[13]);
        packet.header = header;
        dataOffset = 14;
    } else if (buffer[10] == 0x05 || buffer[10] == 0x15) {
        UnicastHeader header{};
        header.destination = (uint16_t)(buffer[12] << 8 | buffer[13]);
        header.source = (uint16_t)(buffer[14] << 8 | buffer[15]);
        packet.header = header;
        dataOffset = 16;
    } else if (buffer[10] == 0x06) {
        GroupsHeader header{};
        size_t i = 12;
        uint8_t length = buffer[1] + 2;
        while (i < length) {
            if (buffer[i] == 0x00) {
                dataOffset = i + 3;
                break;
            } else {
                header.groups.push_back(buffer[i]);
            }
            i++;
        }
        if (i == length) {
            return false;
        }
        header.source = (uint16_t)(buffer[i + 1] << 8 | buffer[i + 2]);
        packet.header = header;
    }

    if (dataOffset < 0) {
        return false;
    }

    if (buffer[dataOffset + 0] == 0x52 && buffer[dataOffset + 1] == 0x53) {
        packet.type = PacketType::STOP;
        packet.payload = std::monostate{};
    } else if (buffer[dataOffset + 0] == 0x52 && buffer[dataOffset + 1] == 0x44) {
        packet.type = PacketType::CLOSE;
        packet.payload = std::monostate{};
    } else if (buffer[dataOffset + 0] == 0x52 && buffer[dataOffset + 1] == 0x55) {
        packet.type = PacketType::OPEN;
        packet.payload = std::monostate{};
    } else if (buffer[dataOffset + 0] == 0x52 && buffer[dataOffset + 1] == 0x4C) {
        packet.type = PacketType::CLOSE_SLOW;
        packet.payload = std::monostate{};
    } else if (buffer[dataOffset + 0] == 0x52 && buffer[dataOffset + 1] == 0x52) {
        packet.type = PacketType::OPEN_SLOW;
        packet.payload = std::monostate{};
    } else if (buffer[dataOffset + 0] == 0x52 && buffer[dataOffset + 1] == 0x48) {
        packet.type = PacketType::MOVE_TO_SAVED_POSITION;
        packet.payload = std::monostate{};
    } else if (buffer[dataOffset + 0] == 0x63 && buffer[dataOffset + 1] == 0x6A) {
        packet.type = PacketType::JOG;
        packet.payload = std::monostate{};
    } else if (buffer[dataOffset + 0] == 0x40 && buffer[dataOffset + 1] == 0x72 &&
               dataOffset + 4 <= buffer[1] + 2) {
        if (buffer[dataOffset + 2] == 0x10 && buffer[dataOffset + 3] == 0x01) {
            packet.type = PacketType::CLEAR_MEMORY;
            packet.payload = std::monostate{};
        } else if (buffer[dataOffset + 2] == 0x30 && buffer[dataOffset + 3] == 0x01) {
            packet.type = PacketType::DELETE_SHADE;
            packet.payload = std::monostate{};
        } else if (buffer[dataOffset + 2] == 0x00 && buffer[dataOffset + 3] == 0x02) {
            packet.type = PacketType::CALIBRATE;
            packet.payload = std::monostate{};
        } else {
            packet.type = PacketType::UNKNOWN;
            packet.payload = std::monostate{};
            return false;
        }
    } else if (buffer[dataOffset + 0] == 0x43 && buffer[dataOffset + 1] == 0x44) {
        packet.type = PacketType::CONFIRM_DISCOVERY;
        packet.payload = std::monostate{};
    } else if (buffer[dataOffset + 0] == 0x70 && buffer[dataOffset + 1] == 0x03) {
        packet.type = PacketType::IDENTIFY_REPEATER;
        packet.payload = std::monostate{};
    } else if (buffer[10] == 0x15 && buffer[dataOffset + 0] == 0x08 &&
               dataOffset + 3 <= buffer[1] + 2 && buffer[dataOffset + 2] == 0x01) {
        packet.type = PacketType::SET_GROUP;
        packet.payload = GroupPayload{buffer[dataOffset + 1]};
    } else if (buffer[dataOffset + 0] == 0x40 && buffer[dataOffset + 1] == 0x24) {
        uint8_t length = buffer[1] + 2;
        if (dataOffset + 5 > length) {
            return false;
        }
        uint16_t cmdId = (uint16_t)(buffer[dataOffset + 2] << 8 | buffer[dataOffset + 3]);
        uint8_t dataLen = buffer[dataOffset + 4];
        if (dataOffset + 5 + dataLen > length) {
            return false;
        }
        packet.type = PacketType::REPEATER_COMMAND;
        RepeaterCommandPayload cmd{};
        cmd.commandId = cmdId;
        cmd.data.assign(buffer + dataOffset + 5, buffer + dataOffset + 5 + dataLen);
        packet.payload = cmd;
    } else if (buffer[dataOffset + 0] == 0x3F && buffer[dataOffset + 1] == 0x46) {
        packet.type = PacketType::GET_FIRMWARE;
        FirmwarePayload fw{};
        fw.target = static_cast<FirmwareTarget>(buffer[dataOffset + 2]);
        packet.payload = fw;
    } else if (buffer[dataOffset + 0] == 0x21 && buffer[dataOffset + 1] == 0x46) {
        packet.type = PacketType::REPORT_FIRMWARE;
        FirmwarePayload fw{};
        fw.target = static_cast<FirmwareTarget>(buffer[dataOffset + 2]);
        if (buffer[1] >= (dataOffset - 2 + 7)) { // Ensure at least 4 payload data bytes
            uint8_t b0 = buffer[dataOffset + 3];
            uint8_t b1 = buffer[dataOffset + 4];
            uint8_t b2 = buffer[dataOffset + 5];
            uint8_t b3 = buffer[dataOffset + 6];
            fw.build = (uint16_t)(b1 << 8 | b0);
            fw.minor = b2;
            fw.major = b3;
        }
        packet.payload = fw;
    } else if (buffer[dataOffset + 0] == 0x21 && buffer[dataOffset + 1] == 0x5A) { 
        packet.type = PacketType::REPORT_PROPERTIES;
        std::vector<Property> properties;
        parseProperties(buffer, dataOffset + 2, properties);
        packet.payload = PropertiesPayload{properties};
    } else if (buffer[dataOffset + 0] == 0x3F && buffer[dataOffset + 1] == 0x5A) {
        std::vector<Property> properties;
        parseProperties(buffer, dataOffset + 2, properties);
        bool hasWrite = false;
        for (const auto& p : properties) {
            if (p.type == PropertyType::SET || p.type == PropertyType::SCENE) {
                hasWrite = true;
                break;
            }
        }
        packet.type = hasWrite ? PacketType::SET_PROPERTIES : PacketType::GET_PROPERTIES;
        packet.payload = PropertiesPayload{properties};
    } else if (buffer[dataOffset + 0] == 0x53) {
        if (buffer[dataOffset + 1] == 0x47) {
            packet.type = PacketType::ACTIVATE_SCENE;
        } else if (buffer[dataOffset + 1] == 0x43) {
            packet.type = PacketType::STORE_SCENE;
        } else if (buffer[dataOffset + 1] == 0x44) {
            packet.type = PacketType::DELETE_SCENE;
        } else {
            packet.type = PacketType::UNKNOWN;
            packet.payload = std::monostate{};
            return false;
        }
        packet.payload = ScenePayload{buffer[dataOffset + 2]};
    } else {
        packet.type = PacketType::UNKNOWN;
        packet.payload = std::monostate{};
        return false;
    }

    return true;
}

bool PacketParser::parseProperties(const uint8_t *buffer, uint8_t offset, std::vector<Property>& properties) {
    uint8_t length = buffer[1] + 2;

    while (offset < length) {
        uint8_t propertyLength = buffer[offset];
        if (offset + propertyLength >= length) {
            // Not enough space to parse the property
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