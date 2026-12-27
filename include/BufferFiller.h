#ifndef BUFFERFILLER_H
#define BUFFERFILLER_H

#include <stdint.h>
#include "PacketCRC.h"
#include "PacketTypes.h"

class BufferFiller {
public:
    explicit BufferFiller(uint16_t rfID);
    ~BufferFiller();

    bool fill(uint8_t *buffer, const Packet* packet);

private:
    PacketCRC packetCRC;

    // Header & addressing
    void setConstants(uint8_t *buffer);
    void setPacketSize(uint8_t *buffer, uint8_t dataOffset, uint8_t dataLength);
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
    void setSimpleCommand(uint8_t *buffer, uint8_t dataOffset, uint8_t command);
    void setJogCommand(uint8_t *buffer, uint8_t dataOffset);
    void setResetCommand(uint8_t *buffer, uint8_t dataOffset, uint8_t flagHigh, uint8_t flagLow);
    void setSceneCommand(uint8_t *buffer, uint8_t dataOffset, uint8_t command, const ScenePayload& payload);
    void setGroupAssignment(uint8_t *buffer, uint8_t dataOffset, const GroupPayload& payload);

    // Properties payloads
    void setPropertiesPacket(uint8_t *buffer, uint8_t dataOffset, uint8_t prefix, const PropertiesPayload& payload);
    void setPropertiesData(uint8_t *buffer, uint8_t offset, const PropertiesPayload& payload);
    uint8_t calculateTotalPropertiesSize(const PropertiesPayload& payload);
    uint8_t calculatePropertySize(const Property& property);

    // Firmware payloads
    void setFirmwareQuery(uint8_t *buffer, uint8_t dataOffset, const FirmwarePayload& payload);
    void setFirmwareReport(uint8_t *buffer, uint8_t dataOffset, const FirmwarePayload& payload);

    // Discovery & repeater payloads
    void setDiscoveryData(uint8_t *buffer, uint8_t dataOffset, const DiscoveryPayload& payload);
    void setConfirmDiscoveryCommand(uint8_t *buffer, uint8_t dataOffset);
    void setIdentifyRepeaterCommand(uint8_t *buffer, uint8_t dataOffset);
    bool setRepeaterCommand(uint8_t *buffer, uint8_t dataOffset, const RepeaterCommandPayload& payload);

    // Checksum
    void calculateCRC(uint8_t *buffer);
};

#endif // BUFFERFILLER_H