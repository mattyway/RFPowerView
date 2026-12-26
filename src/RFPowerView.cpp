#include "RFPowerView.h"

RFPowerView::RFPowerView(uint8_t cePin, uint8_t csPin, uint8_t irqPin, uint16_t rfID) :
    radio(cePin, csPin),
    packetReceiver(&radio, rfID),
    bufferFiller(rfID),
    irqPin(irqPin),
    rfID{static_cast<uint8_t>(rfID & 0xFF), static_cast<uint8_t>(rfID >> 8)},
    irqPending(false),
    packetReceivedCallback(nullptr),
    validBufferReceivedCallback(nullptr),
    invalidBufferReceivedCallback(nullptr),
    txByteCount(0),
    txBurstsRemaining(0),
    nextTxBurstTime(0) {}

bool RFPowerView::begin() {
    if (!radio.begin()) {
        return false;
    }

    packetReceiver.setBufferCallback([this](const uint8_t* buffer) { this->processBuffer(buffer); });
    packetReceiver.setInvalidBufferCallback([this](const uint8_t* buffer) { this->processInvalidBuffer(buffer); });

    pinMode(irqPin, INPUT);

    attachInterruptArg(digitalPinToInterrupt(irqPin), &RFPowerView::isrHandler, this, FALLING);

    radio.setChannel(DEFAULT_RF_CHANNEL);
    radio.setDataRate(DEFAULT_RF_DATARATE);
    radio.setAutoAck(false);
    radio.disableCRC();
    radio.setRetries(0, 0);
    radio.setPayloadSize(32);
    radio.setAddressWidth(2);
    radio.setStatusFlags(RF24_RX_DR);

    startListening();

    return true;
}

void RFPowerView::loop() {
    if (irqPending) {
        irqPending = false;
        packetReceiver.read();
    }
    packetReceiver.loop();

    if (txBurstsRemaining > 0 && static_cast<int32_t>(millis() - nextTxBurstTime) >= 0) {
        sendTxBurst();
    }
}

void RFPowerView::startListening() {
    radio.openReadingPipe(0, rfID);

    radio.startListening();
    
    interrupts();
}

void RFPowerView::startTransmitting() {
    radio.stopListening(rfID);

    radio.setPALevel(RF24_PA_LOW, true);
    radio.powerUp();
}

void IRAM_ATTR RFPowerView::isrHandler(void* arg) {
    static_cast<RFPowerView*>(arg)->irqPending = true;
}

void RFPowerView::processBuffer(const uint8_t *buffer) {
    if (validBufferReceivedCallback != nullptr) {
        validBufferReceivedCallback(buffer);
    }

    Packet packet;
    bool result = packetParser.parsePacket(buffer, packet);
    if (result) {
        if (packetReceivedCallback != nullptr) {
            packetReceivedCallback(&packet);
        }
    }
}

void RFPowerView::processInvalidBuffer(const uint8_t *buffer) {
    if (invalidBufferReceivedCallback != nullptr) {
        invalidBufferReceivedCallback(buffer);
    }
}

void RFPowerView::setPacketReceivedCallback(std::function<void(const Packet*)> callback) {
    packetReceivedCallback = callback;
}

void RFPowerView::setValidBufferReceivedCallback(std::function<void(const uint8_t*)> callback) {
    validBufferReceivedCallback = callback;
}

void RFPowerView::setInvalidBufferReceivedCallback(std::function<void(const uint8_t*)> callback) {
    invalidBufferReceivedCallback = callback;
}

void RFPowerView::sendTxBurst() {
    startTransmitting();

    for (int i = 1; i < TX_BURST_PACKETS; i++) {
        radio.writeFast(sendBuffer, txByteCount);
    }
    radio.txStandBy();
    radio.flush_tx();

    startListening();

    txBurstsRemaining--;
    if (txBurstsRemaining > 0) {
        nextTxBurstTime = millis() + TX_BURST_INTERVAL_MS;
    }
}

bool RFPowerView::isTransmitting() const {
    return txBurstsRemaining > 0;
}

bool RFPowerView::sendPacket(const Packet* packet) {
    if (txBurstsRemaining > 0) {
        return false;
    }

    if (bufferFiller.fill(sendBuffer, packet)) {
        txByteCount = sendBuffer[1] + 4;
        txBurstsRemaining = TX_BURST_COUNT;
        sendTxBurst();
        return true;
    }
    return false;
}