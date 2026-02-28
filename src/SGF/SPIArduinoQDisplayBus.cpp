#include "SPIArduinoQDisplayBus.h"

#include <Arduino.h>

namespace {

constexpr uint32_t DISPLAY_LEVEL_MAX = 255u;

}  // namespace

SPIArduinoQDisplayBus::SPIArduinoQDisplayBus(const Config& config) : config_(config) {}

bool SPIArduinoQDisplayBus::begin(uint32_t spiHz) {
  pinMode(config_.csPin, OUTPUT);
  pinMode(config_.dcPin, OUTPUT);
  if (config_.rstPin >= 0) {
    pinMode(config_.rstPin, OUTPUT);
  }
  if (config_.ledPin >= 0) {
    pinMode(config_.ledPin, OUTPUT);
  }

  digitalWrite(config_.csPin, HIGH);
  digitalWrite(config_.dcPin, HIGH);
  if (config_.rstPin >= 0) {
    digitalWrite(config_.rstPin, HIGH);
  }

  if (!config_.spiDevice || !device_is_ready(config_.spiDevice)) {
    return false;
  }

  spiCfg_.operation = SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_TRANSFER_MSB;
  spiCfg_.slave = 0;
  spiCfg_.cs = spi_cs_control{};
  setFrequency(spiHz);
  return true;
}

void SPIArduinoQDisplayBus::setFrequency(uint32_t spiHz) {
  spiCfg_.frequency = spiHz;
}

void SPIArduinoQDisplayBus::hardwareReset() {
  if (config_.rstPin < 0) {
    return;
  }
  digitalWrite(config_.rstPin, HIGH);
  delay(5);
  digitalWrite(config_.rstPin, LOW);
  delay(20);
  digitalWrite(config_.rstPin, HIGH);
  delay(120);
}

void SPIArduinoQDisplayBus::writeCommand(uint8_t command) {
  digitalWrite(config_.dcPin, LOW);
  digitalWrite(config_.csPin, LOW);
  transfer(&command, 1);
  digitalWrite(config_.csPin, HIGH);
}

void SPIArduinoQDisplayBus::writeData(const uint8_t* bytes, size_t size) {
  digitalWrite(config_.dcPin, HIGH);
  digitalWrite(config_.csPin, LOW);
  transfer(bytes, size);
  digitalWrite(config_.csPin, HIGH);
}

void SPIArduinoQDisplayBus::beginDataWrite() {
  digitalWrite(config_.dcPin, HIGH);
  digitalWrite(config_.csPin, LOW);
}

void SPIArduinoQDisplayBus::writeDataChunk(const uint8_t* bytes, size_t size) {
  transfer(bytes, size);
}

void SPIArduinoQDisplayBus::endDataWrite() {
  digitalWrite(config_.csPin, HIGH);
}

void SPIArduinoQDisplayBus::setBacklight(uint8_t level) {
  if (config_.ledPin < 0) {
    return;
  }

  if (level == 0u) {
    digitalWrite(config_.ledPin, LOW);
    return;
  }
  if (level >= DISPLAY_LEVEL_MAX) {
    digitalWrite(config_.ledPin, HIGH);
    return;
  }
  analogWrite(config_.ledPin, (int)level);
}

void SPIArduinoQDisplayBus::transfer(const uint8_t* bytes, size_t size) {
  if (!bytes || size == 0 || !config_.spiDevice) {
    return;
  }

  spi_buf buffer{.buf = (void*)bytes, .len = (uint32_t)size};
  spi_buf_set set{.buffers = &buffer, .count = 1};
  (void)spi_write(config_.spiDevice, &spiCfg_, &set);
}
