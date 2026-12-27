#ifndef PACKET_PARSER_H
#define PACKET_PARSER_H

#include <stdint.h>
#include <vector>
#include "PacketTypes.h"

class PacketParser {
public:
    PacketParser();
    ~PacketParser();

    bool parsePacket(const uint8_t *buffer, Packet& packet);

private:
    // Header & addressing
    void parseHeader(const uint8_t *buffer, Packet& packet);
    int parseAddressHeader(const uint8_t *buffer, uint8_t length, Packet& packet);

    // Shade control & configuration payloads
    bool parsePayload(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet);
    bool parseSimpleCommand(const uint8_t *buffer, uint8_t dataOffset, Packet& packet);
    bool parseResetCommand(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet);
    bool parseSceneCommand(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet);
    bool parseGroupAssignment(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet);

    // Properties payloads
    bool parsePropertiesPacket(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet);
    bool parseProperties(const uint8_t *buffer, uint8_t offset, uint8_t length, std::vector<Property>& properties);

    // Firmware payloads
    bool parseFirmwarePacket(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet);

    // Discovery & repeater payloads
    bool parseDiscoveryPayload(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet);
    bool parseRepeaterCommand(const uint8_t *buffer, uint8_t dataOffset, uint8_t length, Packet& packet);
};

#endif // PACKET_PARSER_H
