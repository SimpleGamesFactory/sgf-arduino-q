#pragma once

#include "SGF/IDisplayBus.h"

extern "C" {
  #include <zephyr/device.h>
  #include <zephyr/drivers/spi.h>
}

class SPIArduinoQDisplayBus : public IDisplayBus {
public:
  struct Config {
    const struct device* spiDevice;
    int csPin;
    int dcPin;
    int rstPin;
    int ledPin;
  };

  explicit SPIArduinoQDisplayBus(const Config& config);

  bool begin(uint32_t spiHz) override;
  void setFrequency(uint32_t spiHz) override;
  void hardwareReset() override;

  void writeCommand(uint8_t command) override;
  void writeData(const uint8_t* bytes, size_t size) override;

  void beginDataWrite() override;
  void writeDataChunk(const uint8_t* bytes, size_t size) override;
  void endDataWrite() override;

  void setBacklight(uint8_t level) override;

private:
  Config config_;
  struct spi_config spiCfg_{};

  void transfer(const uint8_t* bytes, size_t size);
};
