#ifndef PACKET_TYPES_H
#define PACKET_TYPES_H

#include <array>
#include <stdint.h>
#include <variant>
#include <vector>

// Define packet types
enum class PacketType {
  OPEN,
  CLOSE,
  STOP,
  OPEN_SLOW,
  CLOSE_SLOW,
  MOVE_TO_SAVED_POSITION,
  JOG,
  CLEAR_MEMORY,
  DELETE_SHADE,
  CALIBRATE,
  REPORT_PROPERTIES,
  GET_PROPERTIES,
  SET_PROPERTIES,
  ACTIVATE_SCENE,
  STORE_SCENE,
  DELETE_SCENE,
  SET_GROUP,
  GET_FIRMWARE,
  REPORT_FIRMWARE,
  DISCOVERY,
  CONFIRM_DISCOVERY,
  IDENTIFY_REPEATER,
  REPEATER_COMMAND,
  UNKNOWN
};

enum class FirmwareTarget : uint8_t {
  BLIND_CONTROLLER = 0x4E, // ASCII 'N' (Main controller firmware)
  MOTOR_CONTROLLER = 0x43  // ASCII 'C' (Motor controller firmware)
};

struct FirmwarePayload {
  FirmwareTarget target{FirmwareTarget::BLIND_CONTROLLER};
  uint8_t major{0};
  uint8_t minor{0};
  uint16_t build{0};

  bool operator==(const FirmwarePayload& o) const {
    return target == o.target && major == o.major && minor == o.minor && build == o.build;
  }
  bool operator!=(const FirmwarePayload& o) const { return !(*this == o); }

  void getAscii(char dest[5]) const {
    dest[0] = static_cast<char>(build & 0xFF);
    dest[1] = static_cast<char>((build >> 8) & 0xFF);
    dest[2] = static_cast<char>(minor);
    dest[3] = static_cast<char>(major);
    dest[4] = '\0';
  }

  void setAscii(const char src[4]) {
    build = static_cast<uint16_t>(static_cast<uint8_t>(src[0]) | (static_cast<uint8_t>(src[1]) << 8));
    minor = static_cast<uint8_t>(src[2]);
    major = static_cast<uint8_t>(src[3]);
  }
};

enum class PropertyType {
  VALUE,
  SET,
  FETCH,
  SCENE,
  UNKNOWN
};

struct ScenePropertyValue {
  uint8_t sceneID{0};
  uint16_t value{0};

  bool operator==(const ScenePropertyValue& o) const {
    return sceneID == o.sceneID && value == o.value;
  }
  bool operator!=(const ScenePropertyValue& o) const { return !(*this == o); }
};

enum class SenderType : uint8_t {
  CONTROLLER = 0x00,
  SHADE = 0x10,
};

struct Property {
  uint8_t identifier;
  PropertyType type;
  bool hasValue;
  std::variant<std::monostate, uint8_t, uint16_t, ScenePropertyValue> value;

  bool operator==(const Property& o) const {
    return identifier == o.identifier &&
           type == o.type &&
           hasValue == o.hasValue &&
           value == o.value;
  }
  bool operator!=(const Property& o) const { return !(*this == o); }
};

struct PropertiesPayload {
  std::vector<Property> properties;

  bool operator==(const PropertiesPayload& o) const { return properties == o.properties; }
  bool operator!=(const PropertiesPayload& o) const { return !(*this == o); }
};

struct ScenePayload {
  uint8_t sceneID;

  bool operator==(const ScenePayload& o) const { return sceneID == o.sceneID; }
  bool operator!=(const ScenePayload& o) const { return !(*this == o); }
};

using ActivateScenePayload = ScenePayload;
using StoreScenePayload = ScenePayload;
using DeleteScenePayload = ScenePayload;

struct GroupPayload {
  uint8_t groupID{0};

  bool operator==(const GroupPayload& o) const { return groupID == o.groupID; }
  bool operator!=(const GroupPayload& o) const { return !(*this == o); }
};

struct DiscoveryPayload {
  std::array<uint8_t, 8> uid{};
  uint16_t rfID{0};
  bool hasShadeType{false};
  uint8_t shadeType{0};

  bool operator==(const DiscoveryPayload& o) const {
    return uid == o.uid && rfID == o.rfID &&
           hasShadeType == o.hasShadeType && shadeType == o.shadeType;
  }
  bool operator!=(const DiscoveryPayload& o) const { return !(*this == o); }
};

enum class RepeaterCommandId : uint16_t {
  SET_LED_COLOR = 0x0084,
  QUERY_SIGNAL_STRENGTH = 0x5101,
};

struct RepeaterCommandPayload {
  uint16_t commandId{0};
  std::vector<uint8_t> data;

  bool operator==(const RepeaterCommandPayload& o) const {
    return commandId == o.commandId && data == o.data;
  }
  bool operator!=(const RepeaterCommandPayload& o) const { return !(*this == o); }
};

using PacketPayload = std::variant<std::monostate, PropertiesPayload, ScenePayload, GroupPayload, FirmwarePayload, DiscoveryPayload, RepeaterCommandPayload>;

struct BroadcastHeader {
  uint16_t source;

  bool operator==(const BroadcastHeader& o) const { return source == o.source; }
  bool operator!=(const BroadcastHeader& o) const { return !(*this == o); }
};

struct UnicastHeader {
  uint16_t source;
  uint16_t destination;

  bool operator==(const UnicastHeader& o) const {
    return source == o.source && destination == o.destination;
  }
  bool operator!=(const UnicastHeader& o) const { return !(*this == o); }
};

struct GroupsHeader {
  uint16_t source;
  std::vector<uint8_t> groups;

  bool operator==(const GroupsHeader& o) const {
    return source == o.source && groups == o.groups;
  }
  bool operator!=(const GroupsHeader& o) const { return !(*this == o); }
};

using PacketHeader = std::variant<BroadcastHeader, UnicastHeader, GroupsHeader>;

// Define Packet structure
struct Packet {
  PacketHeader header;  
  PacketType type;
  PacketPayload payload;
  uint8_t rollingCode1;
  uint8_t rollingCode2;
  uint16_t physicalSource = 0;
  bool repeated = false;
  SenderType senderType{SenderType::CONTROLLER};

  bool isSameCommand(const Packet& other) const {
    return rollingCode2 == other.rollingCode2 &&
           type == other.type &&
           header == other.header &&
           payload == other.payload;
  }
};


#endif // PACKET_TYPES_H