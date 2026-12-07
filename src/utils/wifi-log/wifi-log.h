#pragma once

// Development-only log sink: mirrors every ArduinoLog line as a UDP broadcast on the local network so logs can be
// read without a USB cable (e.g. while testing on the machine). Compiled only when OPENERG_WIFI_LOG is defined
// (see the openerg-olimex-devkit-lipo-wifilog environment). Costs battery and adds WiFi to the firmware: never enable
// it in a normal build. Credentials come from the git-ignored src/wifi-log.secrets.h (template:
// src/wifi-log.secrets.example.h). Receive with: python3 tools/udp-log-listener.py

#if defined(OPENERG_WIFI_LOG)

    #if !__has_include("../../wifi-log.secrets.h")
        #error "OPENERG_WIFI_LOG needs src/wifi-log.secrets.h: copy src/wifi-log.secrets.example.h and fill it in"
    #endif
    #include "../../wifi-log.secrets.h"

    #include <array>
    #include <cstddef>
    #include <cstdint>

    #include "Arduino.h"
    #include "Print.h"
    #include "WiFi.h"
    #include "WiFiUdp.h"

    #include "ArduinoLog.h"

    #if !defined(OPENERG_WIFI_LOG_PORT)
        #define OPENERG_WIFI_LOG_PORT 4210
    #endif

class WifiLog final : public Print
{
    static constexpr std::size_t lineCapacity = 256;
    static constexpr std::size_t backlogCapacity = 6 * 1024; // lines logged before WiFi is up (boot, wake reason)

    WiFiUDP udp;
    std::array<char, lineCapacity> line{};
    std::size_t lineLength = 0;
    std::array<char, backlogCapacity> backlog{};
    std::size_t backlogLength = 0;
    bool backlogFlushed = false;
    bool reportedFailure = false;

    void send(const char *data, const std::size_t length)
    {
        udp.beginPacket(WiFi.broadcastIP(), OPENERG_WIFI_LOG_PORT);
        udp.write(reinterpret_cast<const std::uint8_t *>(data), length);
        udp.endPacket();
    }

    void flushBacklog()
    {
        std::size_t start = 0;
        for (std::size_t i = 0; i < backlogLength; ++i)
        {
            if (backlog[i] == '\n')
            {
                send(&backlog[start], i - start + 1);
                start = i + 1;
            }
        }
        backlogLength = 0;
        backlogFlushed = true;
    }

    void emitLine()
    {
        if (WiFi.status() == WL_CONNECTED)
        {
            if (!backlogFlushed)
            {
                flushBacklog();
            }
            send(line.data(), lineLength);
        }
        else if (!backlogFlushed && backlogLength + lineLength <= backlogCapacity)
        {
            std::copy_n(line.data(), lineLength, &backlog[backlogLength]);
            backlogLength += lineLength;
        }
        lineLength = 0;
    }

public:
    void begin()
    {
        WiFi.onEvent(
            [](arduino_event_id_t /*event*/, arduino_event_info_t info)
            {
                static unsigned char reported = 0;
                if (reported < 3)
                {
                    ++reported;
                    // 15 / 204 = 4-way handshake timeout (usually wrong password), 202 = auth fail,
                    // 201 = no AP found, 210+ = security mode not supported
                    Log.warningln("WiFi log: disconnected, reason %d", info.wifi_sta_disconnected.reason);
                }
            },
            ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
        WiFi.mode(WIFI_STA);
        WiFi.setSleep(true); // modem sleep: required for WiFi/BLE coexistence
        WiFi.begin(OPENERG_WIFI_SSID, OPENERG_WIFI_PASSWORD);
    }

    // Call from loop(): sends the boot backlog as soon as WiFi comes up even if nothing new is logged.
    void update()
    {
        if (!backlogFlushed && WiFi.status() == WL_CONNECTED)
        {
            send("--- wifi log connected ---\n", 27);
            flushBacklog();
            Log.infoln("WiFi log: connected to %s, IP %s, RSSI %d dBm, broadcasting to udp/%d", OPENERG_WIFI_SSID,
                       WiFi.localIP().toString().c_str(), WiFi.RSSI(), OPENERG_WIFI_LOG_PORT);
        }
        if (!backlogFlushed && !reportedFailure && millis() > 15'000)
        {
            reportedFailure = true;
            Log.warningln("WiFi log: not connected after 15 s, status %d (1 = SSID not found, 4 = failed, 6 = disconnected)",
                          WiFi.status());
        }
    }

    size_t write(const std::uint8_t character) override
    {
        if (character == '\r')
        {
            return 1;
        }
        line[lineLength++] = static_cast<char>(character);
        if (character == '\n' || lineLength == lineCapacity - 1)
        {
            if (character != '\n')
            {
                line[lineLength++] = '\n';
            }
            emitLine();
        }
        return 1;
    }
};

#endif
