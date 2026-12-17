#include "RemoteView.h"

#include <Arduino.h>

#include "States/GlobalState.h"
#include "States/RemoteHizRequest.h"
#include "Transformers/RemoteLinkTransformer.h"

namespace {
constexpr uint32_t BAUD = 115200;
constexpr uint32_t PERIOD_MS = 5000;
constexpr uint32_t POLL_MS = 20;
constexpr uint32_t TASK_STACK = 3072;

class Lock {
public:
    explicit Lock(SemaphoreHandle_t m) : m(m) { xSemaphoreTake(m, portMAX_DELAY); }
    ~Lock() { xSemaphoreGive(m); }
private:
    SemaphoreHandle_t m;
};
}

RemoteView::RemoteView(uint8_t tx, uint8_t rx) : tx(tx), rx(rx) {}

void RemoteView::initialize() {
    // Called twice at boot (board init, then the dispatcher): once is enough.
    if (initialized) return;
    initialized = true;

    Serial0.begin(BAUD, SERIAL_8N1, rx, tx);
    mutex = xSemaphoreCreateMutex();
    if (mutex == nullptr) return;
    modeLine = "BP1|MODE|HIZ";
    connLine = "BP1|CONN|NONE";
    xTaskCreate(linkTask, "remotelink", TASK_STACK, this, tskIDLE_PRIORITY + 1, &task);
}

void RemoteView::sendLine(const std::string& line) {
    Serial0.write(reinterpret_cast<const uint8_t*>(line.data()), line.size());
    Serial0.write('\n');
}

void RemoteView::post(const std::string& line) {
    if (mutex == nullptr) return;
    Lock lock(mutex);
    sendLine(line);
}

void RemoteView::sendAll() {
    Lock lock(mutex);
    sendLine(RemoteLinkTransformer::heartbeat());
    sendLine(connLine);
    sendLine(modeLine);
}

void RemoteView::linkTask(void* self) {
    static_cast<RemoteView*>(self)->linkLoop();
}

void RemoteView::linkLoop() {
    std::string line;
    bool overflow = false;
    TickType_t lastSent = xTaskGetTickCount();
    sendAll();
    for (;;) {
        while (Serial0.available()) {
            const char c = static_cast<char>(Serial0.read());
            if (c == '\n') {
                if (!overflow) {
                    switch (RemoteLinkTransformer::parse(line)) {
                        case RemoteRequest::Hiz:
                            RemoteHizRequest::post();
                            break;
                        case RemoteRequest::Hello:
                            sendAll();
                            lastSent = xTaskGetTickCount();
                            break;
                        default:
                            break;
                    }
                }
                line.clear();
                overflow = false;
            } else if (line.size() < RemoteLinkTransformer::MAX_LINE) {
                line += c;
            } else {
                overflow = true;  // a line too long is dropped whole
            }
        }
        if (xTaskGetTickCount() - lastSent >= pdMS_TO_TICKS(PERIOD_MS)) {
            sendAll();
            lastSent = xTaskGetTickCount();
        }
        vTaskDelay(pdMS_TO_TICKS(POLL_MS));
    }
}

void RemoteView::welcome(TerminalTypeEnum& terminalType, std::string& terminalInfos) {
    if (mutex == nullptr) return;
    const std::string next = RemoteLinkTransformer::conn(terminalType, terminalInfos);
    {
        Lock lock(mutex);
        connLine = next;
    }
    post(next);
}

void RemoteView::show(PinoutConfig& config) {
    if (mutex == nullptr) return;
    const std::string next = RemoteLinkTransformer::mode(config);
    {
        Lock lock(mutex);
        modeLine = next;
    }
    post(next);
}

void RemoteView::adapterMode(const std::string& adapterName, const std::string& description,
                             const std::vector<std::string>& details) {
    post(RemoteLinkTransformer::adapter(adapterName, description, details));
}

void RemoteView::clear() {}
