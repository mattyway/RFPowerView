#ifndef BUFFERFILLER_H
#define BUFFERFILLER_H

#include <cstddef>
#include <stdint.h>
#include "PacketCRC.h"
#include "PacketTypes.h"

class BufferFiller {
public:
    explicit BufferFiller(uint16_t rfID);
    ~BufferFiller();

    bool fill(uint8_t *buffer, const Packet* packet);

private:
    static constexpr uint8_t MAX_PACKET_SIZE = 32;
    static constexpr uint8_t CRC_SIZE = 2;

    PacketCRC packetCRC;

    // Header & addressing
    void setConstants(uint8_t *buffer);
    bool setPacketSize(uint8_t *buffer, uint8_t dataOffset, size_t dataLength);
    void setSenderType(uint8_t *buffer, SenderType senderType);
    void setRepeatFlag(uint8_t *buffer, bool repeated, bool isManagementFrame = false);
    bool isManagementFrame(const Packet* packet) const;
    void setAddressType(uint8_t *buffer, uint8_t addressType);
    void setRollingCodes(uint8_t *buffer, uint8_t rollingCode1, uint8_t rollingCode2);
    int setAddressHeader(uint8_t *buffer, const Packet* packet);
    void setSourceAddress(uint8_t *buffer, uint8_t offset, uint16_t source, uint16_t physicalSource = 0);
    void setDestinationAddress(uint8_t *buffer, uint8_t offset, uint16_t destination);

    // Shade control & configuration payloads
    bool setPayload(uint8_t *buffer, uint8_t dataOffset, const Packet* packet);
    bool setSimpleCommand(uint8_t *buffer, uint8_t dataOffset, uint8_t command);
    bool setJogCommand(uint8_t *buffer, uint8_t dataOffset);
    bool setResetCommand(uint8_t *buffer, uint8_t dataOffset, uint8_t flagHigh, uint8_t flagLow);
    bool setSceneCommand(uint8_t *buffer, uint8_t dataOffset, uint8_t command, const ScenePayload& payload);
    bool setGroupAssignment(uint8_t *buffer, uint8_t dataOffset, const GroupPayload& payload);

    // Properties payloads
    bool setPropertiesPacket(uint8_t *buffer, uint8_t dataOffset, uint8_t prefix, const PropertiesPayload& payload);
    void setPropertiesData(uint8_t *buffer, uint8_t offset, const PropertiesPayload& payload);
    size_t calculateTotalPropertiesSize(const PropertiesPayload& payload);
    uint8_t calculatePropertySize(const Property& property);

    // Firmware payloads
    bool setFirmwareQuery(uint8_t *buffer, uint8_t dataOffset, const FirmwarePayload& payload);
    bool setFirmwareReport(uint8_t *buffer, uint8_t dataOffset, const FirmwarePayload& payload);

    // Discovery & repeater payloads
    bool setDiscoveryData(uint8_t *buffer, uint8_t dataOffset, const DiscoveryPayload& payload);
    bool setConfirmDiscoveryCommand(uint8_t *buffer, uint8_t dataOffset);
    bool setIdentifyRepeaterCommand(uint8_t *buffer, uint8_t dataOffset);
    bool setRepeaterCommand(uint8_t *buffer, uint8_t dataOffset, const RepeaterCommandPayload& payload);

    // Checksum
    void calculateCRC(uint8_t *buffer);
};

#endif // BUFFERFILLER_H