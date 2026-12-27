#include "PacketReceiver.h"

PacketReceiver::PacketReceiver(RF24 *radio, uint16_t rfID) : radio(radio), packetCRC(rfID) {
    for (int i = 0; i < TOTAL_BUFFER_COUNT; i++) {
        if (!freeBuffers.isFull()) {
            freeBuffers.push(buffers[i]);
        }
    }
}

PacketReceiver::~PacketReceiver() {

}

void PacketReceiver::loop() {
    while (!pendingBuffers.isEmpty()) {
        uint8_t *p = pendingBuffers.pop();

        if (!this->isSaneBuffer(p)) {
            freeBuffers.unshift(p);
            continue;
        }

        bool isValidBuffer = this->isValidBuffer(p);
        bool isNewBuffer = this->isNewBuffer(p);

        // TODO: We don't keep old invalid packets around, so invalid packets will always be new for now
        if (!isValidBuffer && isNewBuffer) {
          if (invalidBufferCallback != nullptr) {
            invalidBufferCallback(p);
          }
        }

        if (isValidBuffer && isNewBuffer) {
          if (bufferCallback != nullptr) {
            this->bufferCallback(p);
          }

            // If there is no space to store this new packet, return the oldest packet
            if (receivedBuffers.isFull()) {
                freeBuffers.unshift(receivedBuffers.pop());
            }

            // Keep this packet so we can check if packets received later are duplicates
            receivedBuffers.unshift(p);
        } else {
            // Not a valid packet or is a duplicate packet, so return it immediately
            freeBuffers.unshift(p);
        }
    }
}

//IRQ routine used to fill buffer of max size packets -> needs to be short and fast
void PacketReceiver::read() {
  radio->clearStatusFlags(); // resets the IRQ pin to HIGH

  while (radio->available()) {
    if (!pendingBuffers.isFull() && !freeBuffers.isEmpty()) {
      uint8_t* p = freeBuffers.pop();
      radio->read(p, BUFFER_SIZE);
      pendingBuffers.unshift(p);
    } else {
      // Not enough buffers to store the packet
      radio->flush_rx();
      radio->clearStatusFlags();
      break;
    }
  }
}

void PacketReceiver::setBufferCallback(std::function<void(const uint8_t*)> callback) {
  this->bufferCallback = callback;
}

void PacketReceiver::setInvalidBufferCallback(std::function<void(const uint8_t*)> callback)
{
  this->invalidBufferCallback = callback;
}

bool PacketReceiver::isSaneBuffer(uint8_t *buffer) {
  // Sanity check that the buffer isn't just filled with noise
  // First byte contains the packet header (0xC0)
  // Second byte contains the packet length: at least 10 header bytes and at most 28 bytes (32 - 2 header - 2 CRC)
  if (buffer[0] == 0xC0 && buffer[1] >= 10 && buffer[1] <= 28) {
      return true;
  }
  return false;
}

bool PacketReceiver::isValidBuffer(uint8_t *buffer) {
  if (isSaneBuffer(buffer)) {
      if (packetCRC.check(buffer)) {
          return true;
      }
  }
  return false;
}

bool PacketReceiver::isNewBuffer(uint8_t *buffer) {
  for (int i = 0; i < receivedBuffers.size(); i++) {
    if (isEquivalentBuffer(buffer, receivedBuffers[i])) {
      return false;
    }
  }
  return true;
}

bool PacketReceiver::isEquivalentBuffer(uint8_t *a, uint8_t *b) {
  // Check length byte and guard against out-of-bounds reads
  if (a[1] != b[1] || a[1] > 28) {
    return false;
  }
  // TODO: Could we just check the source and destination address and the rolling code?
  uint8_t length = a[1] + 4;
  for (int i = 0; i < length; i++) {
    if (a[i] != b[i]) {
      return false;
    }
  }
  return true;
}
