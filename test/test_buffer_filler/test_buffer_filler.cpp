#include <unity.h>
#include <Arduino.h>
#include "../hex_helper.h"
#include "BufferFiller.h"

void setUp()
{
}

void tearDown()
{
}

void run_fill_test(const Packet &packet, uint8_t *packet_data)
{
  BufferFiller bufferFiller(0x2EC8);

  bool result = bufferFiller.fill(packet_data, &packet);

  TEST_ASSERT_TRUE_MESSAGE(result, "Unable to fill packet_data");
}

void test_fill_groups_stop()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = GroupsHeader {};
  header.groups = std::vector<uint8_t>();
  header.groups.push_back(0x04);
  header.source = 0x369E;
  packet.header = header;
  packet.type = PacketType::STOP;
  packet.rollingCode1 = 0x6C;
  packet.rollingCode2 = 0x3C;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E5253003BF8");
  
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 21);
  
  delete[] expected_data;
}

void test_fill_groups_close()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = GroupsHeader {};
  header.groups = std::vector<uint8_t>();
  header.groups.push_back(0x04);
  header.source = 0x369E;
  packet.header = header;
  packet.type = PacketType::CLOSE;
  packet.rollingCode1 = 0x6C;
  packet.rollingCode2 = 0x3C;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E524400E80D");

  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 21);
  
  delete[] expected_data;
}

void test_fill_groups_open()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = GroupsHeader {};
  header.groups = std::vector<uint8_t>();
  header.groups.push_back(0x04);
  header.source = 0x369E;
  packet.header = header;
  packet.type = PacketType::OPEN;
  packet.rollingCode1 = 0x6C;
  packet.rollingCode2 = 0x3C;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C01100056CFFFF369E86063C0400369E525500B988");

  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 21);

  delete[] expected_data;
}

void test_fill_activate_scene()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = BroadcastHeader {};
  header.source = 0x0000;
  packet.header = header;
  packet.type = PacketType::ACTIVATE_SCENE;
  auto parameters = ActivateScenePayload {};
  parameters.sceneID = 0x1B;
  packet.payload = parameters;
  packet.rollingCode1 = 0xA1;
  packet.rollingCode2 = 0xFF;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C00F0005A1FFFF00008604FF000053471B446B");

  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 19);

  delete[] expected_data;
}

void test_fill_store_scene()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = UnicastHeader {};
  header.destination = 0x4EF1;
  header.source = 0x0000;
  packet.header = header;
  packet.type = PacketType::STORE_SCENE;
  auto parameters = StoreScenePayload {};
  parameters.sceneID = 0x1B;
  packet.payload = parameters;
  packet.rollingCode1 = 0x29;
  packet.rollingCode2 = 0xB9;

  run_fill_test(packet, packet_data);

  TEST_ASSERT_EQUAL_HEX8(0xC0, packet_data[0]);
  TEST_ASSERT_EQUAL_HEX8(0x11, packet_data[1]);
  TEST_ASSERT_EQUAL_HEX8(0x53, packet_data[16]);
  TEST_ASSERT_EQUAL_HEX8(0x43, packet_data[17]);
  TEST_ASSERT_EQUAL_HEX8(0x1B, packet_data[18]);
  TEST_ASSERT_TRUE(PacketCRC(0x2EC8).check(packet_data));
}

void test_fill_delete_scene()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x4EF1};
  packet.type = PacketType::DELETE_SCENE;
  packet.payload = DeleteScenePayload{0x03};
  packet.rollingCode1 = 0xC8;
  packet.rollingCode2 = 0xE4;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C0110005C8FFFF00008605E44EF10000534403E0C8");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 21);
  delete[] expected_data;
}

void test_fill_multiple_groups()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = GroupsHeader {};
  header.groups = std::vector<uint8_t>();
  header.groups.push_back(0x01);
  header.groups.push_back(0x02);
  header.groups.push_back(0x03);
  header.groups.push_back(0x05);
  header.source = 0x369E;
  packet.header = header;
  packet.type = PacketType::OPEN;
  packet.rollingCode1 = 0x6C;
  packet.rollingCode2 = 0x3C;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C01400056CFFFF369E86063C0102030500369E525500E050");

  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 24);

  delete[] expected_data;
}

void test_fill_unicast_stop()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = UnicastHeader {};
  header.source = 0x0000;
  header.destination = 0x4EF1;
  packet.header = header;
  packet.type = PacketType::STOP;
  packet.rollingCode1 = 0x4A;
  packet.rollingCode2 = 0xF2;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C01100054AFFFF00008605F24EF100005253003F1F");
  
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 21);
  
  delete[] expected_data;
}

void test_fill_unicast_close()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = UnicastHeader {};
  header.source = 0x0000;
  header.destination = 0x4EF1;
  packet.header = header;
  packet.type = PacketType::CLOSE;
  packet.rollingCode1 = 0x4A;
  packet.rollingCode2 = 0xF2;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C01100054AFFFF00008605F24EF10000524400ECEA");
  
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 21);
  
  delete[] expected_data;
}

void test_fill_unicast_open()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = UnicastHeader {};
  header.source = 0x0000;
  header.destination = 0x4EF1;
  packet.header = header;
  packet.type = PacketType::OPEN;
  packet.rollingCode1 = 0x4A;
  packet.rollingCode2 = 0xF2;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C01100054AFFFF00008605F24EF10000525500BD6F");
  
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 21);
  
  delete[] expected_data;
}

void test_fill_unicast_jog()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x4EF1};
  packet.type = PacketType::JOG;
  packet.rollingCode1 = 0xBA;
  packet.rollingCode2 = 0xD6;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C0110005BAFFFF00008605D64EF10000636A01FDB8");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 21);
  delete[] expected_data;

  packet.header = UnicastHeader{0x0000, 0xB451};
  packet.rollingCode1 = 0xBB;
  packet.rollingCode2 = 0xD7;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data2 = hex_string_to_array("C0110005BBFFFF00008605D7B4510000636A01ACF4");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data2, packet_data, 21);
  delete[] expected_data2;
}

void test_fill_clear_memory()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x8B10};
  packet.type = PacketType::CLEAR_MEMORY;
  packet.rollingCode1 = 0x31;
  packet.rollingCode2 = 0x0D;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C012000531FFFF000086050D8B10000040721001A847");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 22);
  delete[] expected_data;
}

void test_fill_delete_shade()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x4EF1};
  packet.type = PacketType::DELETE_SHADE;
  packet.rollingCode1 = 0x52;
  packet.rollingCode2 = 0x2E;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C012000552FFFF000086052E4EF1000040723001A2DB");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 22);
  delete[] expected_data;
}

void test_fill_calibrate()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x4EF1};
  packet.type = PacketType::CALIBRATE;
  packet.rollingCode1 = 0x64;
  packet.rollingCode2 = 0x3B;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C012000564FFFF000086053B4EF10000407200027325");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 22);
  delete[] expected_data;
}

void test_fill_properties_fetch()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = UnicastHeader {};
  header.source = 0x0000;
  header.destination = 0x4EF1;
  packet.header = header;
  packet.type = PacketType::GET_PROPERTIES;
  auto parameters = PropertiesPayload {};
  auto prop1 = Property {};
  prop1.identifier = 0x50;
  prop1.type = PropertyType::FETCH;
  prop1.hasValue = false;
  parameters.properties.push_back(prop1);
  auto prop2 = Property {};
  prop2.identifier = 0x4D;
  prop2.type = PropertyType::FETCH;
  prop2.hasValue = false;
  parameters.properties.push_back(prop2);
  auto prop3 = Property {};
  prop3.identifier = 0x54;
  prop3.type = PropertyType::FETCH;
  prop3.hasValue = false;
  parameters.properties.push_back(prop3);
  packet.payload = parameters;
  packet.rollingCode1 = 0x92;
  packet.rollingCode2 = 0x4E;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C019000592FFFF000086054E4EF100003F5A023F50023F4D023F549D76");
  
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 29);
  
  delete[] expected_data;
}

void test_fill_properties_set()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = UnicastHeader {};
  header.source = 0x0000;
  header.destination = 0x4EF1;
  packet.header = header;
  packet.type = PacketType::SET_PROPERTIES;
  auto parameters = PropertiesPayload {};
  auto prop1 = Property {};
  prop1.identifier = 0x50;
  prop1.type = PropertyType::SET;
  prop1.hasValue = true;
  prop1.value = (uint16_t)0xFFFF;
  parameters.properties.push_back(prop1);
  packet.payload = parameters;
  packet.rollingCode1 = 0x29;
  packet.rollingCode2 = 0xB9;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C015000529FFFF00008605B94EF100003F5A044050FFFF286B");
  
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 25);
  
  delete[] expected_data;
}

void test_fill_repeated_packet()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = UnicastHeader {};
  header.source = 0x0000;
  header.destination = 0x4EF1;
  packet.header = header;
  packet.type = PacketType::GET_PROPERTIES;
  auto parameters = PropertiesPayload {};
  parameters.properties.push_back(Property{0x50, PropertyType::FETCH, false, std::monostate{}});
  parameters.properties.push_back(Property{0x4D, PropertyType::FETCH, false, std::monostate{}});
  parameters.properties.push_back(Property{0x54, PropertyType::FETCH, false, std::monostate{}});
  packet.payload = parameters;
  packet.rollingCode1 = 0x92;
  packet.rollingCode2 = 0x4E;
  packet.physicalSource = 0x72CB;
  packet.repeated = true;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C019000592FFFF72CB85054E4EF100003F5A023F50023F4D023F54C9F3");

  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 29);

  delete[] expected_data;
}

void test_fill_sender_type()
{
  uint8_t packet_data[32];

  Packet packet;
  auto header = GroupsHeader {};
  header.groups = std::vector<uint8_t>();
  header.groups.push_back(0x04);
  header.source = 0x369E;
  packet.header = header;
  packet.type = PacketType::STOP;
  packet.rollingCode1 = 0x6C;
  packet.rollingCode2 = 0x3C;
  packet.senderType = SenderType::SHADE;

  run_fill_test(packet, packet_data);

  TEST_ASSERT_EQUAL_HEX8(0x10, packet_data[2]);
}

void test_fill_firmware_query()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x4EF1};
  packet.type = PacketType::GET_FIRMWARE;
  packet.payload = FirmwarePayload{FirmwareTarget::BLIND_CONTROLLER};
  packet.rollingCode1 = 0xC1;
  packet.rollingCode2 = 0x6A;
  packet.repeated = false;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C0110005C1FFFF000086056A4EF100003F464EBA02");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 21);
  delete[] expected_data;
}

void test_fill_firmware_report_blind()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x4EF1, 0x0000};
  packet.physicalSource = 0x4EF1;
  packet.senderType = SenderType::SHADE;
  packet.type = PacketType::REPORT_FIRMWARE;
  FirmwarePayload fw;
  fw.target = FirmwareTarget::BLIND_CONTROLLER;
  fw.major = 1;
  fw.minor = 8;
  fw.build = 1944;
  packet.payload = fw;
  packet.rollingCode1 = 0x94;
  packet.rollingCode2 = 0xAB;
  packet.repeated = false;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C015100594FFFF4EF18605AB00004EF121464E980708018DE7");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 25);
  delete[] expected_data;
}

void test_fill_firmware_report_motor()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x4EF1, 0x0000};
  packet.physicalSource = 0x4EF1;
  packet.senderType = SenderType::SHADE;
  packet.type = PacketType::REPORT_FIRMWARE;
  FirmwarePayload fw;
  fw.target = FirmwareTarget::MOTOR_CONTROLLER;
  fw.setAscii("2.00");
  TEST_ASSERT_EQUAL_UINT8(48, fw.major);
  TEST_ASSERT_EQUAL_UINT8(48, fw.minor);
  TEST_ASSERT_EQUAL_UINT16(11826, fw.build);
  packet.payload = fw;
  packet.rollingCode1 = 0xA0;
  packet.rollingCode2 = 0xB7;
  packet.repeated = false;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C0151005A0FFFF4EF18605B700004EF1214643322E3030EF05");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 25);
  delete[] expected_data;
}

void test_fill_compound_query_with_shade_type()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x4EF1};
  packet.type = PacketType::GET_PROPERTIES;
  packet.rollingCode1 = 0xBA;
  packet.rollingCode2 = 0x63;
  PropertiesPayload properties;
  properties.properties.push_back(Property{0x50, PropertyType::FETCH, false, std::monostate{}});
  properties.properties.push_back(Property{0x4D, PropertyType::FETCH, false, std::monostate{}});
  properties.properties.push_back(Property{0x54, PropertyType::FETCH, false, std::monostate{}});
  packet.payload = properties;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C0190005BAFFFF00008605634EF100003F5A023F50023F4D023F546F81");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 29);
  delete[] expected_data;
}

void test_fill_report_properties()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x4EF1, 0x0000};
  packet.physicalSource = 0x4EF1;
  packet.senderType = SenderType::SHADE;
  packet.type = PacketType::REPORT_PROPERTIES;
  PropertiesPayload properties;
  properties.properties.push_back(Property{0x50, PropertyType::VALUE, true, (uint16_t)0x0140});
  packet.payload = properties;
  packet.rollingCode1 = 0xE0;
  packet.rollingCode2 = 0x1A;
  packet.repeated = false;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C0151005E0FFFF4EF186051A00004EF1215A04215040016670");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 25);
  delete[] expected_data;
}

void test_fill_discovery_hub()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = BroadcastHeader{0x0000};
  packet.senderType = SenderType::CONTROLLER;
  packet.type = PacketType::DISCOVERY;
  packet.rollingCode1 = 0xCA;
  packet.rollingCode2 = 0xE5;
  DiscoveryPayload disc;
  disc.uid = {0xCF, 0xB3, 0xA3, 0x2E, 0x60, 0xB4, 0xB9, 0x03};
  disc.rfID = 0x2EC8;
  disc.hasShadeType = false;
  packet.payload = disc;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C0160005CAFFFF00008E2CE5CFB3A32E60B4B903C82E0000DEF6");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 26);
  delete[] expected_data;
}

void test_fill_discovery_shade()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = BroadcastHeader{0x7687};
  packet.physicalSource = 0x7687;
  packet.senderType = SenderType::SHADE;
  packet.type = PacketType::DISCOVERY;
  packet.rollingCode1 = 0xA9;
  packet.rollingCode2 = 0x07;
  DiscoveryPayload disc;
  disc.uid = {0x3C, 0x9E, 0x58, 0x82, 0x63, 0xB3, 0x3D, 0x3C};
  disc.rfID = 0x2EC8;
  disc.hasShadeType = true;
  disc.shadeType = 0x2A;
  packet.payload = disc;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C0171005A9FFFF7687862C073C9E588263B33D3CC82E76872A45AA");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 27);
  delete[] expected_data;
}

void test_fill_confirm_discovery()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x7687};
  packet.type = PacketType::CONFIRM_DISCOVERY;
  packet.rollingCode1 = 0xCD;
  packet.rollingCode2 = 0xE7;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C0100005CDFFFF00008605E77687000043440436");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 20);
  delete[] expected_data;
}

void test_fill_identify_repeater()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x72CB};
  packet.type = PacketType::IDENTIFY_REPEATER;
  packet.rollingCode1 = 0xF8;
  packet.rollingCode2 = 0x04;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C0110005F8FFFF00008E050472CB000070030174EA");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 21);
  delete[] expected_data;
}

void test_fill_repeater_command_led()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x72CB};
  packet.type = PacketType::REPEATER_COMMAND;
  packet.rollingCode1 = 0xFD;
  packet.rollingCode2 = 0x09;
  packet.payload = RepeaterCommandPayload{static_cast<uint16_t>(RepeaterCommandId::SET_LED_COLOR), {0xFF, 0x00, 0x00}};

  run_fill_test(packet, packet_data);

  const uint8_t* expected_red = hex_string_to_array("C0160005FDFFFF00008E050972CB00004024008403FF0000BE9D");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_red, packet_data, 26);
  delete[] expected_red;

  packet.rollingCode1 = 0x0C;
  packet.rollingCode2 = 0x18;
  packet.payload = RepeaterCommandPayload{static_cast<uint16_t>(RepeaterCommandId::SET_LED_COLOR), {0x00, 0x00, 0x7F}};

  run_fill_test(packet, packet_data);

  const uint8_t* expected_blue50 = hex_string_to_array("C01600050CFFFF00008E051872CB0000402400840300007FDA5B");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_blue50, packet_data, 26);
  delete[] expected_blue50;
}

void test_fill_repeater_command_signal_strength()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x72CB};
  packet.type = PacketType::REPEATER_COMMAND;
  packet.rollingCode1 = 0x1E;
  packet.rollingCode2 = 0xFA;
  packet.payload = RepeaterCommandPayload{static_cast<uint16_t>(RepeaterCommandId::QUERY_SIGNAL_STRENGTH), {0x8B, 0x10}};

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C01500051EFFFF00008E05FA72CB000040245101028B108A7B");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 25);
  delete[] expected_data;
}

void test_fill_relayed_repeater_command()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x72CB};
  packet.type = PacketType::REPEATER_COMMAND;
  packet.physicalSource = 0x72CB;
  packet.repeated = true;
  packet.rollingCode1 = 0x17;
  packet.rollingCode2 = 0x99;
  packet.payload = RepeaterCommandPayload{static_cast<uint16_t>(RepeaterCommandId::SET_LED_COLOR), {0x00, 0x00, 0xFF}};

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C016000517FFFF72CB8D059972CB000040240084030000FF236D");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 26);
  delete[] expected_data;
}

void test_fill_set_group()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x4EF1};
  packet.type = PacketType::SET_GROUP;
  packet.payload = GroupPayload{103};
  packet.rollingCode1 = 0x35;
  packet.rollingCode2 = 0x11;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C011000535FFFF00008615114EF10000086701A283");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 21);
  delete[] expected_data;

  packet.payload = GroupPayload{70};
  packet.rollingCode1 = 0x61;
  packet.rollingCode2 = 0x38;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data2 = hex_string_to_array("C011000561FFFF00008615384EF10000084601F708");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data2, packet_data, 21);
  delete[] expected_data2;
}

void test_fill_scene_property_set()
{
  uint8_t packet_data[32];

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x4EF1};
  packet.type = PacketType::SET_PROPERTIES;
  packet.rollingCode1 = 0x36;
  packet.rollingCode2 = 0x12;
  PropertiesPayload props;
  props.properties.push_back(Property{0x50, PropertyType::SCENE, true, ScenePropertyValue{0x1B, 0x7C77}});
  packet.payload = props;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data = hex_string_to_array("C016000536FFFF00008605124EF100003F5A0553501B777C1883");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data, packet_data, 26);
  delete[] expected_data;

  packet.rollingCode1 = 0x38;
  packet.rollingCode2 = 0x14;
  props.properties[0].value = ScenePropertyValue{0x08, 0x0000};
  packet.payload = props;

  run_fill_test(packet, packet_data);

  const uint8_t* expected_data2 = hex_string_to_array("C016000538FFFF00008605144EF100003F5A055350080000CFA7");
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected_data2, packet_data, 26);
  delete[] expected_data2;
}

void test_fill_rejects_oversized_properties()
{
  uint8_t packet_data[40];
  memset(packet_data, 0xAA, sizeof(packet_data));

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x4EF1};
  packet.type = PacketType::SET_PROPERTIES;
  PropertiesPayload props;
  // 4 uint16 properties = 2 + 4*5 = 22 bytes payload -> 16 + 22 + 2 = 40 > 32
  for (uint8_t i = 0; i < 4; i++) {
    props.properties.push_back(Property{0x50, PropertyType::SET, true, static_cast<uint16_t>(0x1234)});
  }
  packet.payload = props;

  BufferFiller bufferFiller(0x2EC8);
  TEST_ASSERT_FALSE(bufferFiller.fill(packet_data, &packet));
  for (size_t i = 32; i < sizeof(packet_data); i++) {
    TEST_ASSERT_EQUAL_HEX8(0xAA, packet_data[i]);
  }
}

void test_fill_rejects_oversized_groups()
{
  uint8_t packet_data[40];
  memset(packet_data, 0xAA, sizeof(packet_data));

  BufferFiller bufferFiller(0x2EC8);

  // Too many groups to even fit header + CRC
  Packet packet;
  GroupsHeader header{};
  header.source = 0x369E;
  for (uint8_t i = 1; i <= 20; i++) {
    header.groups.push_back(i);
  }
  packet.header = header;
  packet.type = PacketType::STOP;
  TEST_ASSERT_FALSE(bufferFiller.fill(packet_data, &packet));
  for (size_t i = 32; i < sizeof(packet_data); i++) {
    TEST_ASSERT_EQUAL_HEX8(0xAA, packet_data[i]);
  }

  // Header fits (14 groups -> dataOffset = 29), but 3-byte STOP + 2-byte CRC = 34 > 32
  header.groups.resize(14);
  packet.header = header;
  TEST_ASSERT_FALSE(bufferFiller.fill(packet_data, &packet));
  for (size_t i = 32; i < sizeof(packet_data); i++) {
    TEST_ASSERT_EQUAL_HEX8(0xAA, packet_data[i]);
  }
}

void test_fill_rejects_oversized_repeater_command()
{
  uint8_t packet_data[40];
  memset(packet_data, 0xAA, sizeof(packet_data));

  Packet packet;
  packet.header = UnicastHeader{0x0000, 0x72CB};
  packet.type = PacketType::REPEATER_COMMAND;
  packet.payload = RepeaterCommandPayload{0x0084, std::vector<uint8_t>(12, 0xFF)};

  BufferFiller bufferFiller(0x2EC8);
  TEST_ASSERT_FALSE(bufferFiller.fill(packet_data, &packet));
  for (size_t i = 32; i < sizeof(packet_data); i++) {
    TEST_ASSERT_EQUAL_HEX8(0xAA, packet_data[i]);
  }
}

int runUnityTests(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_fill_groups_stop);
  RUN_TEST(test_fill_groups_close);
  RUN_TEST(test_fill_groups_open);
  RUN_TEST(test_fill_activate_scene);
  RUN_TEST(test_fill_store_scene);
  RUN_TEST(test_fill_delete_scene);
  RUN_TEST(test_fill_multiple_groups);
  RUN_TEST(test_fill_unicast_stop);
  RUN_TEST(test_fill_unicast_close);
  RUN_TEST(test_fill_unicast_open);
  RUN_TEST(test_fill_unicast_jog);
  RUN_TEST(test_fill_clear_memory);
  RUN_TEST(test_fill_delete_shade);
  RUN_TEST(test_fill_calibrate);
  RUN_TEST(test_fill_properties_fetch);
  RUN_TEST(test_fill_properties_set);
  RUN_TEST(test_fill_repeated_packet);
  RUN_TEST(test_fill_sender_type);
  RUN_TEST(test_fill_firmware_query);
  RUN_TEST(test_fill_firmware_report_blind);
  RUN_TEST(test_fill_firmware_report_motor);
  RUN_TEST(test_fill_compound_query_with_shade_type);
  RUN_TEST(test_fill_report_properties);
  RUN_TEST(test_fill_discovery_hub);
  RUN_TEST(test_fill_discovery_shade);
  RUN_TEST(test_fill_confirm_discovery);
  RUN_TEST(test_fill_identify_repeater);
  RUN_TEST(test_fill_repeater_command_led);
  RUN_TEST(test_fill_repeater_command_signal_strength);
  RUN_TEST(test_fill_relayed_repeater_command);
  RUN_TEST(test_fill_set_group);
  RUN_TEST(test_fill_scene_property_set);
  RUN_TEST(test_fill_rejects_oversized_properties);
  RUN_TEST(test_fill_rejects_oversized_groups);
  RUN_TEST(test_fill_rejects_oversized_repeater_command);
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