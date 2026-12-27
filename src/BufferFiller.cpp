#include "BufferFiller.h"

BufferFiller::BufferFiller(uint16_t rfID) :
    packetCRC(rfID)
{
}

BufferFiller::~BufferFiller()
{
}

bool BufferFiller::fill(uint8_t *buffer, const Packet* packet) {
  setConstants(buffer);
  setSenderType(buffer, packet->senderType);

  int dataOffset = setAddressHeader(buffer, packet);
  if (dataOffset < 0) {
    return false;
  }

  if (!setPayload(buffer, dataOffset, packet)) {
    return false;
  }

  setRepeatFlag(buffer, packet->repeated, isManagementFrame(packet));
  setRollingCodes(buffer, packet->rollingCode1, packet->rollingCode2);
  calculateCRC(buffer);

  return true;
}

bool BufferFiller::setPayload(uint8_t *buffer, uint8_t dataOffset, const Packet* packet) {
  switch (packet->type) {
    case PacketType::STOP:
      return setSimpleCommand(buffer, dataOffset, 0x53);
    case PacketType::CLOSE:
      return setSimpleCommand(buffer, dataOffset, 0x44);
    case PacketType::OPEN:
      return setSimpleCommand(buffer, dataOffset, 0x55);
    case PacketType::CLOSE_SLOW:
      return setSimpleCommand(buffer, dataOffset, 0x4C);
    case PacketType::OPEN_SLOW:
      return setSimpleCommand(buffer, dataOffset, 0x52);
    case PacketType::MOVE_TO_SAVED_POSITION:
      return setSimpleCommand(buffer, dataOffset, 0x48);
    case PacketType::JOG:
      return setJogCommand(buffer, dataOffset);
    case PacketType::CLEAR_MEMORY:
      return setResetCommand(buffer, dataOffset, 0x10, 0x01);
    case PacketType::DELETE_SHADE:
      return setResetCommand(buffer, dataOffset, 0x30, 0x01);
    case PacketType::CALIBRATE:
      return setResetCommand(buffer, dataOffset, 0x00, 0x02);
    case PacketType::DISCOVERY:
      if (!std::holds_alternative<DiscoveryPayload>(packet->payload)) {
        return false;
      }
      return setDiscoveryData(buffer, dataOffset, std::get<DiscoveryPayload>(packet->payload));
    case PacketType::CONFIRM_DISCOVERY:
      return setConfirmDiscoveryCommand(buffer, dataOffset);
    case PacketType::IDENTIFY_REPEATER:
      return setIdentifyRepeaterCommand(buffer, dataOffset);
    case PacketType::REPEATER_COMMAND:
      if (!std::holds_alternative<RepeaterCommandPayload>(packet->payload)) {
        return false;
      }
      return setRepeaterCommand(buffer, dataOffset, std::get<RepeaterCommandPayload>(packet->payload));
    case PacketType::REPORT_PROPERTIES:
      if (!std::holds_alternative<PropertiesPayload>(packet->payload)) {
        return false;
      }
      return setPropertiesPacket(buffer, dataOffset, 0x21, std::get<PropertiesPayload>(packet->payload));
    case PacketType::GET_PROPERTIES:
    case PacketType::SET_PROPERTIES:
      if (!std::holds_alternative<PropertiesPayload>(packet->payload)) {
        return false;
      }
      return setPropertiesPacket(buffer, dataOffset, 0x3F, std::get<PropertiesPayload>(packet->payload));
    case PacketType::ACTIVATE_SCENE:
      if (!std::holds_alternative<ScenePayload>(packet->payload)) {
        return false;
      }
      return setSceneCommand(buffer, dataOffset, 0x47, std::get<ScenePayload>(packet->payload));
    case PacketType::STORE_SCENE:
      if (!std::holds_alternative<ScenePayload>(packet->payload)) {
        return false;
      }
      return setSceneCommand(buffer, dataOffset, 0x43, std::get<ScenePayload>(packet->payload));
    case PacketType::DELETE_SCENE:
      if (!std::holds_alternative<ScenePayload>(packet->payload)) {
        return false;
      }
      return setSceneCommand(buffer, dataOffset, 0x44, std::get<ScenePayload>(packet->payload));
    case PacketType::SET_GROUP:
      if (!std::holds_alternative<GroupPayload>(packet->payload)) {
        return false;
      }
      return setGroupAssignment(buffer, dataOffset, std::get<GroupPayload>(packet->payload));
    case PacketType::GET_FIRMWARE:
      if (!std::holds_alternative<FirmwarePayload>(packet->payload)) {
        return false;
      }
      return setFirmwareQuery(buffer, dataOffset, std::get<FirmwarePayload>(packet->payload));
    case PacketType::REPORT_FIRMWARE:
      if (!std::holds_alternative<FirmwarePayload>(packet->payload)) {
        return false;
      }
      return setFirmwareReport(buffer, dataOffset, std::get<FirmwarePayload>(packet->payload));
    default:
      return false;
  }
}

int BufferFiller::setAddressHeader(uint8_t *buffer, const Packet* packet) {
  if (std::holds_alternative<BroadcastHeader>(packet->header)) {
    const auto& header = std::get<BroadcastHeader>(packet->header);
    if (packet->type == PacketType::DISCOVERY) {
      setAddressType(buffer, 0x2C);
      setSourceAddress(buffer, 22, header.source, packet->physicalSource);
      return 12;
    }
    setAddressType(buffer, 0x04);
    setSourceAddress(buffer, 12, header.source, packet->physicalSource);
    return 14;
  }

  if (packet->type == PacketType::DISCOVERY) {
    return -1;
  }

  if (std::holds_alternative<UnicastHeader>(packet->header)) {
    setAddressType(buffer, packet->type == PacketType::SET_GROUP ? 0x15 : 0x05);
    const auto& header = std::get<UnicastHeader>(packet->header);
    setDestinationAddress(buffer, 12, header.destination);
    setSourceAddress(buffer, 14, header.source, packet->physicalSource);
    return 16;
  }

  if (std::holds_alternative<GroupsHeader>(packet->header)) {
    const auto& header = std::get<GroupsHeader>(packet->header);
    // Needs groups + 1 terminator + 2 source bytes + CRC within MAX_PACKET_SIZE
    if (12 + header.groups.size() + 3 + CRC_SIZE > MAX_PACKET_SIZE) {
      return -1;
    }
    setAddressType(buffer, 0x06);
    int groupsOffset = 12;
    for (size_t i = 0; i < header.groups.size(); i++) {
      buffer[groupsOffset++] = header.groups[i];
    }
    buffer[groupsOffset] = 0x00;
    setSourceAddress(buffer, groupsOffset + 1, header.source, packet->physicalSource);
    return groupsOffset + 3;
  }

  return -1;
}

bool BufferFiller::setDiscoveryData(uint8_t *buffer, uint8_t dataOffset, const DiscoveryPayload& payload) {
  size_t payloadLen = payload.hasShadeType ? 13 : 12;
  if (!setPacketSize(buffer, dataOffset, payloadLen)) {
    return false;
  }
  for (size_t i = 0; i < payload.uid.size(); i++) {
    buffer[dataOffset + i] = payload.uid[i];
  }
  buffer[dataOffset + 8] = (uint8_t)(payload.rfID & 0x00FF);
  buffer[dataOffset + 9] = (uint8_t)((payload.rfID & 0xFF00) >> 8);
  // Bytes dataOffset + 10..11 hold the logical source address set by setAddressHeader()

  if (payload.hasShadeType) {
    buffer[dataOffset + 12] = payload.shadeType;
  }
  return true;
}

bool BufferFiller::setSimpleCommand(uint8_t *buffer, uint8_t dataOffset, uint8_t command) {
  if (!setPacketSize(buffer, dataOffset, 3)) {
    return false;
  }
  buffer[dataOffset + 0] = 0x52;
  buffer[dataOffset + 1] = command;
  buffer[dataOffset + 2] = 0x00;
  return true;
}

bool BufferFiller::setJogCommand(uint8_t *buffer, uint8_t dataOffset) {
  if (!setPacketSize(buffer, dataOffset, 3)) {
    return false;
  }
  buffer[dataOffset + 0] = 0x63;
  buffer[dataOffset + 1] = 0x6A;
  buffer[dataOffset + 2] = 0x01;
  return true;
}

bool BufferFiller::setResetCommand(uint8_t *buffer, uint8_t dataOffset, uint8_t flagHigh, uint8_t flagLow) {
  if (!setPacketSize(buffer, dataOffset, 4)) {
    return false;
  }
  buffer[dataOffset + 0] = 0x40;
  buffer[dataOffset + 1] = 0x72;
  buffer[dataOffset + 2] = flagHigh;
  buffer[dataOffset + 3] = flagLow;
  return true;
}

bool BufferFiller::setConfirmDiscoveryCommand(uint8_t *buffer, uint8_t dataOffset) {
  if (!setPacketSize(buffer, dataOffset, 2)) {
    return false;
  }
  buffer[dataOffset + 0] = 0x43;
  buffer[dataOffset + 1] = 0x44;
  return true;
}

bool BufferFiller::setIdentifyRepeaterCommand(uint8_t *buffer, uint8_t dataOffset) {
  if (!setPacketSize(buffer, dataOffset, 3)) {
    return false;
  }
  buffer[dataOffset + 0] = 0x70;
  buffer[dataOffset + 1] = 0x03;
  buffer[dataOffset + 2] = 0x01;
  return true;
}

bool BufferFiller::setRepeaterCommand(uint8_t *buffer, uint8_t dataOffset, const RepeaterCommandPayload& payload) {
  size_t payloadLen = 5 + payload.data.size();
  if (!setPacketSize(buffer, dataOffset, payloadLen)) {
    return false;
  }
  buffer[dataOffset + 0] = 0x40;
  buffer[dataOffset + 1] = 0x24;
  buffer[dataOffset + 2] = (uint8_t)((payload.commandId & 0xFF00) >> 8);
  buffer[dataOffset + 3] = (uint8_t)(payload.commandId & 0x00FF);
  buffer[dataOffset + 4] = static_cast<uint8_t>(payload.data.size());
  for (size_t i = 0; i < payload.data.size(); i++) {
    buffer[dataOffset + 5 + i] = payload.data[i];
  }
  return true;
}

bool BufferFiller::setPropertiesPacket(uint8_t *buffer, uint8_t dataOffset, uint8_t prefix, const PropertiesPayload& payload) {
  size_t totalSize = calculateTotalPropertiesSize(payload);
  if (!setPacketSize(buffer, dataOffset, totalSize)) {
    return false;
  }
  buffer[dataOffset + 0] = prefix;
  buffer[dataOffset + 1] = 0x5A;
  setPropertiesData(buffer, dataOffset + 2, payload);
  return true;
}

bool BufferFiller::setSceneCommand(uint8_t *buffer, uint8_t dataOffset, uint8_t command, const ScenePayload& payload) {
  if (!setPacketSize(buffer, dataOffset, 3)) {
    return false;
  }
  buffer[dataOffset + 0] = 0x53;
  buffer[dataOffset + 1] = command;
  buffer[dataOffset + 2] = payload.sceneID;
  return true;
}

bool BufferFiller::setGroupAssignment(uint8_t *buffer, uint8_t dataOffset, const GroupPayload& payload) {
  if (!setPacketSize(buffer, dataOffset, 3)) {
    return false;
  }
  buffer[dataOffset + 0] = 0x08;
  buffer[dataOffset + 1] = payload.groupID;
  buffer[dataOffset + 2] = 0x01;
  return true;
}

bool BufferFiller::setFirmwareQuery(uint8_t *buffer, uint8_t dataOffset, const FirmwarePayload& payload) {
  if (!setPacketSize(buffer, dataOffset, 3)) {
    return false;
  }
  buffer[dataOffset + 0] = 0x3F;
  buffer[dataOffset + 1] = 0x46;
  buffer[dataOffset + 2] = static_cast<uint8_t>(payload.target);
  return true;
}

bool BufferFiller::setFirmwareReport(uint8_t *buffer, uint8_t dataOffset, const FirmwarePayload& payload) {
  if (!setPacketSize(buffer, dataOffset, 7)) {
    return false;
  }
  buffer[dataOffset + 0] = 0x21;
  buffer[dataOffset + 1] = 0x46;
  buffer[dataOffset + 2] = static_cast<uint8_t>(payload.target);
  buffer[dataOffset + 3] = (uint8_t)(payload.build & 0x00FF);
  buffer[dataOffset + 4] = (uint8_t)((payload.build & 0xFF00) >> 8);
  buffer[dataOffset + 5] = payload.minor;
  buffer[dataOffset + 6] = payload.major;
  return true;
}

void BufferFiller::setPropertiesData(uint8_t *buffer, uint8_t offset, const PropertiesPayload& payload) {
  for (size_t i = 0; i < payload.properties.size(); i++) {
    Property property = payload.properties[i];
    uint8_t propertySize = calculatePropertySize(property);
    buffer[offset] = propertySize - 1; // Minus 1 because the length byte isn't counted
    switch (property.type) {
      case PropertyType::SET:
        buffer[offset + 1] = 0x40;
        break;
      case PropertyType::FETCH:
        buffer[offset + 1] = 0x3F;
        break;
      case PropertyType::VALUE:
        buffer[offset + 1] = 0x21;
        break;
      case PropertyType::SCENE:
        buffer[offset + 1] = 0x53;
        break;
      default:
        // TODO: Return false?
        break;
    }
    buffer[offset + 2] = property.identifier;
    if (property.hasValue) {
      if (std::holds_alternative<uint8_t>(property.value)) {
        buffer[offset + 3] = std::get<uint8_t>(property.value);
      } else if (std::holds_alternative<uint16_t>(property.value)) {
        uint16_t value = std::get<uint16_t>(property.value);
        buffer[offset + 3] = (uint8_t)(value & 0x00FF);
        buffer[offset + 4] = (uint8_t)((value & 0xFF00) >> 8);
      } else if (std::holds_alternative<ScenePropertyValue>(property.value)) {
        const auto& sv = std::get<ScenePropertyValue>(property.value);
        buffer[offset + 3] = sv.sceneID;
        buffer[offset + 4] = (uint8_t)(sv.value & 0x00FF);
        buffer[offset + 5] = (uint8_t)((sv.value & 0xFF00) >> 8);
      }
    }
    offset += propertySize;
  }
}

bool BufferFiller::setPacketSize(uint8_t *buffer, uint8_t dataOffset, size_t dataLength) {
  if (dataOffset < 2 || dataLength > MAX_PACKET_SIZE ||
      static_cast<size_t>(dataOffset) + dataLength + CRC_SIZE > MAX_PACKET_SIZE) {
    return false;
  }
  buffer[1] = static_cast<uint8_t>((dataOffset - 2) + dataLength);  // Packet size
  return true;
}

void BufferFiller::setConstants(uint8_t *buffer) {
  buffer[0] = 0xC0;  // Header byte
  buffer[3] = 0x05;  // Constant
  buffer[5] = 0xFF;  // Constant
  buffer[6] = 0xFF;  // Constant
}

void BufferFiller::setSenderType(uint8_t *buffer, SenderType senderType) {
  buffer[2] = static_cast<uint8_t>(senderType);
}

void BufferFiller::setSourceAddress(uint8_t *buffer, uint8_t offset, uint16_t sourceID, uint16_t physicalSource) {
  // Physical source address (could be the address of a repeater)
  uint16_t physicalID = (physicalSource != 0) ? physicalSource : sourceID;
  buffer[7] = (uint8_t)((physicalID & 0xFF00) >> 8);
  buffer[8] = (uint8_t)(physicalID & 0x00FF);

  // Logical source address (usually the same as the physical source address)
  buffer[offset + 0] = (uint8_t)((sourceID & 0xFF00) >> 8);
  buffer[offset + 1] = (uint8_t)(sourceID & 0x00FF);
}

void BufferFiller::setRepeatFlag(uint8_t *buffer, bool repeated, bool isManagementFrame) {
  if (isManagementFrame) {
    buffer[9] = repeated ? 0x8D : 0x8E;
  } else {
    buffer[9] = repeated ? 0x85 : 0x86;
  }
}

bool BufferFiller::isManagementFrame(const Packet* packet) const {
  if (packet->type == PacketType::IDENTIFY_REPEATER || packet->type == PacketType::REPEATER_COMMAND) {
    return true;
  }
  if (packet->type == PacketType::DISCOVERY && std::holds_alternative<DiscoveryPayload>(packet->payload)) {
    const auto& payload = std::get<DiscoveryPayload>(packet->payload);
    return packet->senderType == SenderType::CONTROLLER && !payload.hasShadeType;
  }
  return false;
}

void BufferFiller::setDestinationAddress(uint8_t *buffer, uint8_t offset, uint16_t targetID) {
  // Logical target address
  buffer[offset + 0] = (uint8_t)((targetID & 0xFF00) >> 8);
  buffer[offset + 1] = (uint8_t)(targetID & 0x00FF);
}

void BufferFiller::setRollingCodes(uint8_t *buffer, uint8_t rollingCode1, uint8_t rollingCode2) {
  buffer[4] = rollingCode1;  // Rolling code 1
  buffer[11] = rollingCode2; // Rolling code 2
}

void BufferFiller::setAddressType(uint8_t *buffer, uint8_t addressType) {
  buffer[10] = addressType; // Address type
}

void BufferFiller::calculateCRC(uint8_t *buffer) { // must be called after the buffer has been filled
  uint8_t length = buffer[1];
  uint16_t result = packetCRC.calculate(buffer);

  uint8_t checksum1 = (uint8_t)((result & 0xFF00) >> 8);
  uint8_t checksum2 = (uint8_t)(result & 0x00FF);

  buffer[length + 2] = checksum1; // Checksum
  buffer[length + 3] = checksum2; // Checksum
}

size_t BufferFiller::calculateTotalPropertiesSize(const PropertiesPayload& payload) {
  size_t totalSize = 2;
  for (size_t i = 0; i < payload.properties.size(); i++) {
    Property property = payload.properties[i];
    totalSize += calculatePropertySize(property);
  }
  return totalSize;
}

uint8_t BufferFiller::calculatePropertySize(const Property& property) {
  uint8_t propertySize = 3; // Length byte + property type byte + identifier byte
  if (property.hasValue) {
    if (std::holds_alternative<uint8_t>(property.value)) {
      propertySize += 1;
    } else if (std::holds_alternative<uint16_t>(property.value)) {
      propertySize += 2;
    } else if (std::holds_alternative<ScenePropertyValue>(property.value)) {
      propertySize += 3;
    }
  }
  return propertySize;
}
