#include <unity.h>
#include <Arduino.h>
#include "../hex_helper.h"
#include "PacketParser.h"

void setUp()
{
}

void tearDown()
{
}

void run_parse_test(const uint8_t *packet_data, Packet &packet)
{
  PacketParser packetParser;

  bool result = packetParser.parsePacket(packet_data, packet);

  TEST_ASSERT_TRUE_MESSAGE(result, "Unable to parse packet_data");
}

void test_parse_stop()
{
  const uint8_t* packet_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E525300");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::STOP);

  delete[] packet_data;
}

void test_parse_close()
{
  const uint8_t* packet_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E524400");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::CLOSE);

  delete[] packet_data;
}

void test_parse_open()
{
  const uint8_t* packet_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E525500");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::OPEN);

  delete[] packet_data;
}

void test_parse_jog()
{
  const uint8_t* packet_data = hex_string_to_array("C0110005BAFFFF00008605D64EF10000636A01FDB8");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::JOG);
  TEST_ASSERT_TRUE(packet.senderType == SenderType::CONTROLLER);
  TEST_ASSERT_TRUE(std::holds_alternative<UnicastHeader>(packet.header));
  auto header = std::get<UnicastHeader>(packet.header);
  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);
  TEST_ASSERT_EQUAL_HEX16(0x4EF1, header.destination);
  TEST_ASSERT_EQUAL_HEX8(0xBA, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0xD6, packet.rollingCode2);

  delete[] packet_data;
}

void test_parse_clear_memory()
{
  const uint8_t* packet_data = hex_string_to_array("C012000531FFFF000086050D8B10000040721001A847");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::CLEAR_MEMORY);
  TEST_ASSERT_TRUE(packet.senderType == SenderType::CONTROLLER);
  TEST_ASSERT_TRUE(std::holds_alternative<UnicastHeader>(packet.header));
  auto header = std::get<UnicastHeader>(packet.header);
  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);
  TEST_ASSERT_EQUAL_HEX16(0x8B10, header.destination);
  TEST_ASSERT_EQUAL_HEX8(0x31, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0x0D, packet.rollingCode2);

  delete[] packet_data;
}

void test_parse_delete_shade()
{
  const uint8_t* packet_data = hex_string_to_array("C012000552FFFF000086052E4EF1000040723001A2DB");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::DELETE_SHADE);
  auto header = std::get<UnicastHeader>(packet.header);
  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);
  TEST_ASSERT_EQUAL_HEX16(0x4EF1, header.destination);
  TEST_ASSERT_EQUAL_HEX8(0x52, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0x2E, packet.rollingCode2);

  delete[] packet_data;
}

void test_parse_calibrate()
{
  const uint8_t* packet_data = hex_string_to_array("C012000564FFFF000086053B4EF10000407200027325");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::CALIBRATE);
  auto header = std::get<UnicastHeader>(packet.header);
  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);
  TEST_ASSERT_EQUAL_HEX16(0x4EF1, header.destination);
  TEST_ASSERT_EQUAL_HEX8(0x64, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0x3B, packet.rollingCode2);

  delete[] packet_data;
}

void test_parse_rolling_codes()
{
  const uint8_t* packet_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E525300");
  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x6C, packet.rollingCode1, "Rolling Code 1");
  TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x3C, packet.rollingCode2, "Rolling Code 2");

  delete[] packet_data;
}

void test_groups_source_address()
{
  const uint8_t* packet_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E525300");

  Packet packet;

  run_parse_test(packet_data, packet);

  auto header = std::get<GroupsHeader>(packet.header);

  TEST_ASSERT_EQUAL_HEX16(0x369E, header.source);

  delete[] packet_data;
}

void test_groups_single_group()
{
  const uint8_t* packet_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E525300");

  Packet packet;

  run_parse_test(packet_data, packet);

  auto header = std::get<GroupsHeader>(packet.header);

  TEST_ASSERT_EQUAL_MESSAGE(1, header.groups.size(), "Group count");
  TEST_ASSERT_EQUAL_INT8_MESSAGE(4, header.groups[0], "Group at offset 0");

  delete[] packet_data;
}

void test_groups_multiple_groups()
{
  const uint8_t* packet_data = hex_string_to_array("C01300056CFFFF369E86063C03040500369E525300");

  Packet packet;

  run_parse_test(packet_data, packet);

  auto header = std::get<GroupsHeader>(packet.header);

  TEST_ASSERT_EQUAL_MESSAGE(3, header.groups.size(), "Group count");
  TEST_ASSERT_EQUAL_INT8_MESSAGE(3, header.groups[0], "Group at offset 0");
  TEST_ASSERT_EQUAL_INT8_MESSAGE(4, header.groups[1], "Group at offset 1");
  TEST_ASSERT_EQUAL_INT8_MESSAGE(5, header.groups[2], "Group at offset 2");

  delete[] packet_data;
}

void test_unicast_source_address()
{
  const uint8_t* packet_data = hex_string_to_array("C019000592FFFF72CB85054E4EF100003F5A023F50023F4D023F54");

  Packet packet;

  run_parse_test(packet_data, packet);

  auto header = std::get<UnicastHeader>(packet.header);

  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);

  delete[] packet_data;
}

void test_unicast_destination_address()
{
  const uint8_t* packet_data = hex_string_to_array("C019000592FFFF72CB85054E4EF100003F5A023F50023F4D023F54");

  Packet packet;

  run_parse_test(packet_data, packet);

  auto header = std::get<UnicastHeader>(packet.header);

  TEST_ASSERT_EQUAL_HEX16(0x4EF1, header.destination);

  delete[] packet_data;
}

void test_broadcast_source_address()
{
  const uint8_t* packet_data = hex_string_to_array("C00F0005A1FFFF00008604FF000053471B446B");

  Packet packet;

  run_parse_test(packet_data, packet);

  auto header = std::get<BroadcastHeader>(packet.header);

  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);

  delete[] packet_data;
}

void test_parse_activate_scene()
{
  const uint8_t* packet_data = hex_string_to_array("C00F0005A1FFFF00008604FF000053471B446B");

  Packet packet;

  run_parse_test(packet_data, packet);

  auto parameters = std::get<ActivateScenePayload>(packet.payload);

  TEST_ASSERT_EQUAL_HEX8(0x1B, parameters.sceneID);

  delete[] packet_data;
}

void test_parse_store_scene()
{
  const uint8_t* packet_data = hex_string_to_array("C011000529FFFF00008605B94EF1000053431B");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::STORE_SCENE);

  auto parameters = std::get<StoreScenePayload>(packet.payload);

  TEST_ASSERT_EQUAL_HEX8(0x1B, parameters.sceneID);

  delete[] packet_data;
}

void test_parse_delete_scene()
{
  const uint8_t* packet_data = hex_string_to_array("C0110005C8FFFF00008605E44EF10000534403E0C8");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::DELETE_SCENE);

  auto header = std::get<UnicastHeader>(packet.header);
  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);
  TEST_ASSERT_EQUAL_HEX16(0x4EF1, header.destination);
  TEST_ASSERT_EQUAL_HEX8(0xC8, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0xE4, packet.rollingCode2);

  auto parameters = std::get<DeleteScenePayload>(packet.payload);
  TEST_ASSERT_EQUAL_HEX8(0x03, parameters.sceneID);

  delete[] packet_data;
}

void test_parse_properties()
{
  const uint8_t* packet_data = hex_string_to_array("C019000592FFFF72CB85054E4EF100003F5A023F50023F4D023F54C9F3");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::GET_PROPERTIES);

  auto parameters = std::get<PropertiesPayload>(packet.payload);

  TEST_ASSERT_EQUAL_INT(3, parameters.properties.size());

  TEST_ASSERT_EQUAL_HEX8(0x50, parameters.properties[0].identifier);
  TEST_ASSERT_FALSE_MESSAGE(parameters.properties[0].hasValue, "Property 0 should not have a value.");

  TEST_ASSERT_EQUAL_HEX8(0x4D, parameters.properties[1].identifier);
  TEST_ASSERT_FALSE_MESSAGE(parameters.properties[1].hasValue, "Property 1 should not have a value.");

  TEST_ASSERT_EQUAL_HEX8(0x54, parameters.properties[2].identifier);
  TEST_ASSERT_FALSE_MESSAGE(parameters.properties[2].hasValue, "Property 2 should not have a value.");

  delete[] packet_data;
}

void test_parse_properties_data_uint16()
{
  const uint8_t* packet_data = hex_string_to_array("C0151005E0FFFF4EF186051A00004EF1215A04215040016670");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::REPORT_PROPERTIES);

  auto parameters = std::get<PropertiesPayload>(packet.payload);

  TEST_ASSERT_EQUAL_INT(1, parameters.properties.size());

  TEST_ASSERT_EQUAL_HEX8(0x50, parameters.properties[0].identifier);
  TEST_ASSERT_TRUE_MESSAGE(parameters.properties[0].hasValue, "Property 0 should have a value.");
  TEST_ASSERT_EQUAL_HEX16(0x0140, std::get<uint16_t>(parameters.properties[0].value));

  delete[] packet_data;
}

void test_parse_properties_data_uint8()
{
  const uint8_t* packet_data = hex_string_to_array("C014100558FFFF4EF18605C100004EF1215A0321429DEC23");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::REPORT_PROPERTIES);

  auto parameters = std::get<PropertiesPayload>(packet.payload);

  TEST_ASSERT_EQUAL_INT(1, parameters.properties.size());

  TEST_ASSERT_EQUAL_HEX8(0x42, parameters.properties[0].identifier);
  TEST_ASSERT_TRUE_MESSAGE(parameters.properties[0].hasValue, "Property 0 should have a value.");
  TEST_ASSERT_EQUAL_HEX8(0x9D, std::get<uint8_t>(parameters.properties[0].value));

  delete[] packet_data;
}

void test_parse_properties_multiple_groups()
{
  const uint8_t* packet_data = hex_string_to_array("C01600056CFFFF369E86063C040500369E3F5A04405040012FCC");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::SET_PROPERTIES);

  auto parameters = std::get<PropertiesPayload>(packet.payload);

  TEST_ASSERT_EQUAL_INT(1, parameters.properties.size());

  TEST_ASSERT_EQUAL_HEX8(0x50, parameters.properties[0].identifier);
  TEST_ASSERT_TRUE_MESSAGE(parameters.properties[0].type == PropertyType::SET, "Property 0 should be a set property.");
  TEST_ASSERT_TRUE_MESSAGE(parameters.properties[0].hasValue, "Property 0 should have a value.");
  TEST_ASSERT_EQUAL_HEX16(0x0140, std::get<uint16_t>(parameters.properties[0].value));

  delete[] packet_data;
}

void test_physical_source_from_repeater()
{
  const uint8_t* packet_data = hex_string_to_array("C019000592FFFF72CB85054E4EF100003F5A023F50023F4D023F54C9F3");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_EQUAL_HEX16(0x72CB, packet.physicalSource);
  TEST_ASSERT_TRUE_MESSAGE(packet.repeated, "Packet should be marked as repeated.");

  delete[] packet_data;
}

void test_physical_source_from_hub()
{
  const uint8_t* packet_data = hex_string_to_array("C00F0005A1FFFF00008604FF000053471B446B");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_EQUAL_HEX16(0x0000, packet.physicalSource);
  TEST_ASSERT_FALSE_MESSAGE(packet.repeated, "Packet should not be marked as repeated.");

  delete[] packet_data;
}

void test_physical_source_from_remote()
{
  const uint8_t* packet_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E525300");

  Packet packet;

  run_parse_test(packet_data, packet);

  TEST_ASSERT_EQUAL_HEX16(0x369E, packet.physicalSource);
  TEST_ASSERT_FALSE_MESSAGE(packet.repeated, "Packet should not be marked as repeated.");

  delete[] packet_data;
}

void test_is_same_command_matching_direct_and_repeated()
{
  // Direct packet from remote
  const uint8_t* direct_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E525300");
  // Relayed packet from repeater: different physicalSource (0x72CB), repeated (0x85), different rollingCode1 (0x92)
  const uint8_t* repeated_data = hex_string_to_array("C011000592FFFF72CB85063C0400369E525300");

  Packet direct_packet;
  Packet repeated_packet;

  run_parse_test(direct_data, direct_packet);
  run_parse_test(repeated_data, repeated_packet);

  TEST_ASSERT_TRUE(direct_packet.isSameCommand(repeated_packet));
  TEST_ASSERT_TRUE(repeated_packet.isSameCommand(direct_packet));

  delete[] direct_data;
  delete[] repeated_data;
}

void test_is_same_command_different_rolling_code()
{
  const uint8_t* packet1_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E525300");
  const uint8_t* packet2_data = hex_string_to_array("C01100056CFFFF369E86063D0400369E525300");

  Packet packet1;
  Packet packet2;

  run_parse_test(packet1_data, packet1);
  run_parse_test(packet2_data, packet2);

  TEST_ASSERT_FALSE(packet1.isSameCommand(packet2));

  delete[] packet1_data;
  delete[] packet2_data;
}

void test_is_same_command_different_command()
{
  // STOP command
  const uint8_t* stop_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E525300");
  // CLOSE command
  const uint8_t* close_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E524400");

  Packet stop_packet;
  Packet close_packet;

  run_parse_test(stop_data, stop_packet);
  run_parse_test(close_data, close_packet);

  TEST_ASSERT_FALSE(stop_packet.isSameCommand(close_packet));

  delete[] stop_data;
  delete[] close_data;
}

void test_is_same_command_different_destination()
{
  // Group 4
  const uint8_t* group4_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E525300");
  // Group 5
  const uint8_t* group5_data = hex_string_to_array("C01100056CFFFF369E86063C0500369E525300");

  Packet group4_packet;
  Packet group5_packet;

  run_parse_test(group4_data, group4_packet);
  run_parse_test(group5_data, group5_packet);

  TEST_ASSERT_FALSE(group4_packet.isSameCommand(group5_packet));

  delete[] group4_data;
  delete[] group5_data;
}

void test_parse_sender_type()
{
  const uint8_t* remote_packet = hex_string_to_array("C01100056CFFFF369E86063C0400369E525300");
  const uint8_t* blind_packet = hex_string_to_array("C0151005E0FFFF4EF186051A00004EF1215A04215040016670");

  Packet packet;
  run_parse_test(remote_packet, packet);
  TEST_ASSERT_TRUE(packet.senderType == SenderType::CONTROLLER);

  run_parse_test(blind_packet, packet);
  TEST_ASSERT_TRUE(packet.senderType == SenderType::SHADE);

  delete[] remote_packet;
  delete[] blind_packet;
}

void test_parse_blind_firmware_query()
{
  // Live packet #51: Hub queries Blind Controller Firmware
  const uint8_t* packet_data = hex_string_to_array("C0110005C1FFFF000086056A4EF100003F464EBA02");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::GET_FIRMWARE);
  TEST_ASSERT_TRUE(std::holds_alternative<UnicastHeader>(packet.header));
  auto header = std::get<UnicastHeader>(packet.header);
  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);
  TEST_ASSERT_EQUAL_HEX16(0x4EF1, header.destination);
  TEST_ASSERT_EQUAL_HEX8(0xC1, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0x6A, packet.rollingCode2);

  TEST_ASSERT_TRUE(std::holds_alternative<FirmwarePayload>(packet.payload));
  auto fw = std::get<FirmwarePayload>(packet.payload);
  TEST_ASSERT_TRUE(fw.target == FirmwareTarget::BLIND_CONTROLLER);

  delete[] packet_data;
}

void test_parse_blind_firmware_report()
{
  // Live packet #182: Blind reports Controller Firmware 1.8.1944
  const uint8_t* packet_data = hex_string_to_array("C015100594FFFF4EF18605AB00004EF121464E980708018DE7");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::REPORT_FIRMWARE);
  TEST_ASSERT_TRUE(packet.senderType == SenderType::SHADE);
  TEST_ASSERT_TRUE(std::holds_alternative<UnicastHeader>(packet.header));
  auto header = std::get<UnicastHeader>(packet.header);
  TEST_ASSERT_EQUAL_HEX16(0x4EF1, header.source);
  TEST_ASSERT_EQUAL_HEX16(0x0000, header.destination);
  TEST_ASSERT_EQUAL_HEX16(0x4EF1, packet.physicalSource);
  TEST_ASSERT_EQUAL_HEX8(0x94, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0xAB, packet.rollingCode2);

  TEST_ASSERT_TRUE(std::holds_alternative<FirmwarePayload>(packet.payload));
  auto fw = std::get<FirmwarePayload>(packet.payload);
  TEST_ASSERT_TRUE(fw.target == FirmwareTarget::BLIND_CONTROLLER);
  TEST_ASSERT_EQUAL_UINT8(1, fw.major);
  TEST_ASSERT_EQUAL_UINT8(8, fw.minor);
  TEST_ASSERT_EQUAL_UINT16(1944, fw.build);

  delete[] packet_data;
}

void test_parse_motor_firmware_query()
{
  // Live packet #228: Hub queries Motor Firmware
  const uint8_t* packet_data = hex_string_to_array("C0110005C7FFFF00008605704EF100003F4643E8E2");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::GET_FIRMWARE);
  TEST_ASSERT_TRUE(std::holds_alternative<FirmwarePayload>(packet.payload));
  auto fw = std::get<FirmwarePayload>(packet.payload);
  TEST_ASSERT_TRUE(fw.target == FirmwareTarget::MOTOR_CONTROLLER);

  delete[] packet_data;
}

void test_parse_motor_firmware_report()
{
  // Live packet #231: Blind reports Motor Firmware 48.48.11826 ("2.00")
  const uint8_t* packet_data = hex_string_to_array("C0151005A0FFFF4EF18605B700004EF1214643322E3030EF05");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::REPORT_FIRMWARE);
  TEST_ASSERT_TRUE(std::holds_alternative<FirmwarePayload>(packet.payload));
  auto fw = std::get<FirmwarePayload>(packet.payload);
  TEST_ASSERT_TRUE(fw.target == FirmwareTarget::MOTOR_CONTROLLER);
  char ascii[5];
  fw.getAscii(ascii);
  TEST_ASSERT_EQUAL_STRING("2.00", ascii);
  TEST_ASSERT_EQUAL_UINT8(48, fw.major);
  TEST_ASSERT_EQUAL_UINT8(48, fw.minor);
  TEST_ASSERT_EQUAL_UINT16(11826, fw.build);

  delete[] packet_data;
}

void test_parse_compound_query_with_shade_type()
{
  // Live packet #55: Compound Query (Position + Tilt + Shade Type)
  const uint8_t* packet_data = hex_string_to_array("C0190005BAFFFF00008605634EF100003F5A023F50023F4D023F546F81");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::GET_PROPERTIES);
  TEST_ASSERT_TRUE(std::holds_alternative<PropertiesPayload>(packet.payload));
  auto params = std::get<PropertiesPayload>(packet.payload);
  TEST_ASSERT_EQUAL_UINT32(3, params.properties.size());

  TEST_ASSERT_EQUAL_HEX8(0x50, params.properties[0].identifier);
  TEST_ASSERT_TRUE(params.properties[0].type == PropertyType::FETCH);

  TEST_ASSERT_EQUAL_HEX8(0x4D, params.properties[1].identifier);
  TEST_ASSERT_TRUE(params.properties[1].type == PropertyType::FETCH);

  TEST_ASSERT_EQUAL_HEX8(0x54, params.properties[2].identifier);
  TEST_ASSERT_TRUE(params.properties[2].type == PropertyType::FETCH);

  delete[] packet_data;
}

void test_parse_discovery_hub()
{
  const uint8_t* packet_data = hex_string_to_array("C0160005CAFFFF00008E2CE5CFB3A32E60B4B903C82E0000DEF6");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::DISCOVERY);
  TEST_ASSERT_TRUE(packet.senderType == SenderType::CONTROLLER);
  TEST_ASSERT_TRUE(std::holds_alternative<BroadcastHeader>(packet.header));
  TEST_ASSERT_EQUAL_HEX16(0x0000, std::get<BroadcastHeader>(packet.header).source);
  TEST_ASSERT_EQUAL_HEX16(0x0000, packet.physicalSource);
  TEST_ASSERT_EQUAL_HEX8(0xCA, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0xE5, packet.rollingCode2);

  TEST_ASSERT_TRUE(std::holds_alternative<DiscoveryPayload>(packet.payload));
  auto disc = std::get<DiscoveryPayload>(packet.payload);
  const uint8_t expected_uid[8] = {0xCF, 0xB3, 0xA3, 0x2E, 0x60, 0xB4, 0xB9, 0x03};
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_uid, disc.uid.data(), 8);
  TEST_ASSERT_EQUAL_HEX16(0x2EC8, disc.rfID);
  TEST_ASSERT_FALSE(disc.hasShadeType);

  delete[] packet_data;
}

void test_parse_discovery_shade()
{
  const uint8_t* packet_data = hex_string_to_array("C0171005A9FFFF7687862C073C9E588263B33D3CC82E76872A45AA");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::DISCOVERY);
  TEST_ASSERT_TRUE(packet.senderType == SenderType::SHADE);
  TEST_ASSERT_TRUE(std::holds_alternative<BroadcastHeader>(packet.header));
  TEST_ASSERT_EQUAL_HEX16(0x7687, std::get<BroadcastHeader>(packet.header).source);
  TEST_ASSERT_EQUAL_HEX16(0x7687, packet.physicalSource);
  TEST_ASSERT_EQUAL_HEX8(0xA9, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0x07, packet.rollingCode2);

  TEST_ASSERT_TRUE(std::holds_alternative<DiscoveryPayload>(packet.payload));
  auto disc = std::get<DiscoveryPayload>(packet.payload);
  const uint8_t expected_uid[8] = {0x3C, 0x9E, 0x58, 0x82, 0x63, 0xB3, 0x3D, 0x3C};
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_uid, disc.uid.data(), 8);
  TEST_ASSERT_EQUAL_HEX16(0x2EC8, disc.rfID);
  TEST_ASSERT_TRUE(disc.hasShadeType);
  TEST_ASSERT_EQUAL_HEX8(0x2A, disc.shadeType);

  delete[] packet_data;
}

void test_parse_confirm_discovery()
{
  const uint8_t* packet_data = hex_string_to_array("C0100005CDFFFF00008605E77687000043440436");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::CONFIRM_DISCOVERY);
  TEST_ASSERT_TRUE(packet.senderType == SenderType::CONTROLLER);
  TEST_ASSERT_TRUE(std::holds_alternative<UnicastHeader>(packet.header));
  auto header = std::get<UnicastHeader>(packet.header);
  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);
  TEST_ASSERT_EQUAL_HEX16(0x7687, header.destination);
  TEST_ASSERT_EQUAL_HEX8(0xCD, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0xE7, packet.rollingCode2);

  delete[] packet_data;
}

void test_parse_identify_repeater()
{
  const uint8_t* packet_data = hex_string_to_array("C0110005F8FFFF00008E050472CB000070030174EA");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::IDENTIFY_REPEATER);
  TEST_ASSERT_TRUE(packet.senderType == SenderType::CONTROLLER);
  TEST_ASSERT_TRUE(std::holds_alternative<UnicastHeader>(packet.header));
  auto header = std::get<UnicastHeader>(packet.header);
  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);
  TEST_ASSERT_EQUAL_HEX16(0x72CB, header.destination);
  TEST_ASSERT_EQUAL_HEX8(0xF8, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0x04, packet.rollingCode2);

  delete[] packet_data;
}

void test_parse_repeater_command_led()
{
  const uint8_t* packet_data = hex_string_to_array("C016000502FFFF00008E050E72CB00004024008403FFBE82EB23");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::REPEATER_COMMAND);
  TEST_ASSERT_TRUE(packet.senderType == SenderType::CONTROLLER);
  TEST_ASSERT_TRUE(std::holds_alternative<UnicastHeader>(packet.header));
  auto header = std::get<UnicastHeader>(packet.header);
  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);
  TEST_ASSERT_EQUAL_HEX16(0x72CB, header.destination);
  TEST_ASSERT_EQUAL_HEX8(0x02, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0x0E, packet.rollingCode2);

  TEST_ASSERT_TRUE(std::holds_alternative<RepeaterCommandPayload>(packet.payload));
  auto cmd = std::get<RepeaterCommandPayload>(packet.payload);
  TEST_ASSERT_EQUAL_HEX16(static_cast<uint16_t>(RepeaterCommandId::SET_LED_COLOR), cmd.commandId);
  TEST_ASSERT_EQUAL_UINT32(3, cmd.data.size());
  TEST_ASSERT_EQUAL_HEX8(0xFF, cmd.data[0]);
  TEST_ASSERT_EQUAL_HEX8(0xBE, cmd.data[1]);
  TEST_ASSERT_EQUAL_HEX8(0x82, cmd.data[2]);

  delete[] packet_data;
}

void test_parse_repeater_command_signal_strength()
{
  const uint8_t* packet_data = hex_string_to_array("C01500051EFFFF00008E05FA72CB000040245101028B108A7B");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::REPEATER_COMMAND);
  TEST_ASSERT_TRUE(std::holds_alternative<UnicastHeader>(packet.header));
  auto header = std::get<UnicastHeader>(packet.header);
  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);
  TEST_ASSERT_EQUAL_HEX16(0x72CB, header.destination);
  TEST_ASSERT_EQUAL_HEX8(0x1E, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0xFA, packet.rollingCode2);

  TEST_ASSERT_TRUE(std::holds_alternative<RepeaterCommandPayload>(packet.payload));
  auto cmd = std::get<RepeaterCommandPayload>(packet.payload);
  TEST_ASSERT_EQUAL_HEX16(static_cast<uint16_t>(RepeaterCommandId::QUERY_SIGNAL_STRENGTH), cmd.commandId);
  TEST_ASSERT_EQUAL_UINT32(2, cmd.data.size());
  TEST_ASSERT_EQUAL_HEX8(0x8B, cmd.data[0]);
  TEST_ASSERT_EQUAL_HEX8(0x10, cmd.data[1]);

  delete[] packet_data;
}

void test_parse_relayed_repeater_management()
{
  const uint8_t* fw_data = hex_string_to_array("C011000511FFFF72CB8D059572CB00003F464EAD6C");
  Packet fw_packet;
  run_parse_test(fw_data, fw_packet);
  TEST_ASSERT_TRUE(fw_packet.type == PacketType::GET_FIRMWARE);
  TEST_ASSERT_TRUE(fw_packet.repeated);
  TEST_ASSERT_EQUAL_HEX16(0x72CB, fw_packet.physicalSource);
  TEST_ASSERT_EQUAL_HEX8(0x11, fw_packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0x95, fw_packet.rollingCode2);
  delete[] fw_data;

  const uint8_t* led_data = hex_string_to_array("C016000517FFFF72CB8D059972CB000040240084030000FF236D");
  Packet led_packet;
  run_parse_test(led_data, led_packet);
  TEST_ASSERT_TRUE(led_packet.type == PacketType::REPEATER_COMMAND);
  TEST_ASSERT_TRUE(led_packet.repeated);
  TEST_ASSERT_EQUAL_HEX16(0x72CB, led_packet.physicalSource);
  TEST_ASSERT_EQUAL_HEX8(0x17, led_packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0x99, led_packet.rollingCode2);
  auto cmd = std::get<RepeaterCommandPayload>(led_packet.payload);
  TEST_ASSERT_EQUAL_HEX16(static_cast<uint16_t>(RepeaterCommandId::SET_LED_COLOR), cmd.commandId);
  TEST_ASSERT_EQUAL_UINT32(3, cmd.data.size());
  TEST_ASSERT_EQUAL_HEX8(0xFF, cmd.data[2]);
  delete[] led_data;
}

void test_parse_set_group()
{
  const uint8_t* packet_data = hex_string_to_array("C011000535FFFF00008615114EF10000086701A283");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::SET_GROUP);
  TEST_ASSERT_TRUE(std::holds_alternative<UnicastHeader>(packet.header));
  auto header = std::get<UnicastHeader>(packet.header);
  TEST_ASSERT_EQUAL_HEX16(0x0000, header.source);
  TEST_ASSERT_EQUAL_HEX16(0x4EF1, header.destination);
  TEST_ASSERT_EQUAL_HEX8(0x35, packet.rollingCode1);
  TEST_ASSERT_EQUAL_HEX8(0x11, packet.rollingCode2);

  TEST_ASSERT_TRUE(std::holds_alternative<GroupPayload>(packet.payload));
  TEST_ASSERT_EQUAL_UINT8(103, std::get<GroupPayload>(packet.payload).groupID);

  delete[] packet_data;

  const uint8_t* packet_data2 = hex_string_to_array("C011000561FFFF00008615384EF10000084601F708");
  Packet packet2;
  run_parse_test(packet_data2, packet2);
  TEST_ASSERT_TRUE(packet2.type == PacketType::SET_GROUP);
  TEST_ASSERT_EQUAL_UINT8(70, std::get<GroupPayload>(packet2.payload).groupID);

  delete[] packet_data2;
}

void test_parse_scene_property_set()
{
  const uint8_t* packet_data = hex_string_to_array("C016000536FFFF00008605124EF100003F5A0553501B777C1883");
  Packet packet;
  run_parse_test(packet_data, packet);

  TEST_ASSERT_TRUE(packet.type == PacketType::SET_PROPERTIES);
  TEST_ASSERT_TRUE(std::holds_alternative<PropertiesPayload>(packet.payload));
  auto params = std::get<PropertiesPayload>(packet.payload);
  TEST_ASSERT_EQUAL_UINT32(1, params.properties.size());
  TEST_ASSERT_EQUAL_HEX8(0x50, params.properties[0].identifier);
  TEST_ASSERT_TRUE(params.properties[0].type == PropertyType::SCENE);
  TEST_ASSERT_TRUE(params.properties[0].hasValue);
  TEST_ASSERT_TRUE(std::holds_alternative<ScenePropertyValue>(params.properties[0].value));
  auto sv = std::get<ScenePropertyValue>(params.properties[0].value);
  TEST_ASSERT_EQUAL_HEX8(0x1B, sv.sceneID);
  TEST_ASSERT_EQUAL_HEX16(0x7C77, sv.value);

  delete[] packet_data;
}

void test_parse_rejects_invalid_length()
{
  PacketParser parser;
  Packet packet;

  uint8_t too_short[32] = {0xC0, 0x05, 0x00, 0x05};
  TEST_ASSERT_FALSE(parser.parsePacket(too_short, packet));

  uint8_t too_long[32] = {0xC0, 0x1D, 0x00, 0x05};
  TEST_ASSERT_FALSE(parser.parsePacket(too_long, packet));

  uint8_t wraparound[32] = {0xC0, 0xFF, 0x00, 0x05};
  TEST_ASSERT_FALSE(parser.parsePacket(wraparound, packet));
}

void test_parse_rejects_malformed_properties()
{
  PacketParser parser;
  Packet packet;

  // Property length = 0 (would read past end)
  const uint8_t* zero_len = hex_string_to_array("C011000536FFFF00008605124EF100003F5A00");
  TEST_ASSERT_FALSE(parser.parsePacket(zero_len, packet));
  delete[] zero_len;

  // Property length = 1 (missing identifier)
  const uint8_t* one_len = hex_string_to_array("C012000536FFFF00008605124EF100003F5A013F");
  TEST_ASSERT_FALSE(parser.parsePacket(one_len, packet));
  delete[] one_len;

  // Truncated property (claims length 4, only 2 bytes follow)
  const uint8_t* truncated = hex_string_to_array("C013000536FFFF00008605124EF100003F5A044050");
  TEST_ASSERT_FALSE(parser.parsePacket(truncated, packet));
  delete[] truncated;
}

int runUnityTests(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_parse_stop);
  RUN_TEST(test_parse_close);
  RUN_TEST(test_parse_open);
  RUN_TEST(test_parse_jog);
  RUN_TEST(test_parse_clear_memory);
  RUN_TEST(test_parse_delete_shade);
  RUN_TEST(test_parse_calibrate);
  RUN_TEST(test_parse_rolling_codes);
  RUN_TEST(test_groups_source_address);
  RUN_TEST(test_groups_single_group);
  RUN_TEST(test_groups_multiple_groups);
  RUN_TEST(test_unicast_source_address);
  RUN_TEST(test_unicast_destination_address);
  RUN_TEST(test_broadcast_source_address);
  RUN_TEST(test_parse_activate_scene);
  RUN_TEST(test_parse_store_scene);
  RUN_TEST(test_parse_delete_scene);
  RUN_TEST(test_parse_properties);
  RUN_TEST(test_parse_properties_data_uint16);
  RUN_TEST(test_parse_properties_data_uint8);
  RUN_TEST(test_parse_properties_multiple_groups);
  RUN_TEST(test_physical_source_from_repeater);
  RUN_TEST(test_physical_source_from_hub);
  RUN_TEST(test_physical_source_from_remote);
  RUN_TEST(test_is_same_command_matching_direct_and_repeated);
  RUN_TEST(test_is_same_command_different_rolling_code);
  RUN_TEST(test_is_same_command_different_command);
  RUN_TEST(test_is_same_command_different_destination);
  RUN_TEST(test_parse_sender_type);
  RUN_TEST(test_parse_blind_firmware_query);
  RUN_TEST(test_parse_blind_firmware_report);
  RUN_TEST(test_parse_motor_firmware_query);
  RUN_TEST(test_parse_motor_firmware_report);
  RUN_TEST(test_parse_compound_query_with_shade_type);
  RUN_TEST(test_parse_discovery_hub);
  RUN_TEST(test_parse_discovery_shade);
  RUN_TEST(test_parse_confirm_discovery);
  RUN_TEST(test_parse_identify_repeater);
  RUN_TEST(test_parse_repeater_command_led);
  RUN_TEST(test_parse_repeater_command_signal_strength);
  RUN_TEST(test_parse_relayed_repeater_management);
  RUN_TEST(test_parse_set_group);
  RUN_TEST(test_parse_scene_property_set);
  RUN_TEST(test_parse_rejects_invalid_length);
  RUN_TEST(test_parse_rejects_malformed_properties);
  return UNITY_END();
}

/**
 * For Arduino framework
 */

void setup()
{
  // Wait ~2 seconds before the Unity test runner
  // establishes connection with a board Serial interface
  delay(2000);

  runUnityTests();
}
void loop() {}

int main(void)
{
  return runUnityTests();
}