#include "OledView.h"

#include <Arduino.h>

#include "States/GlobalState.h"

namespace {
constexpr uint32_t PAGE_MS = 3000;
constexpr uint32_t SPLASH_MS = 2000;
constexpr uint32_t RETRY_MS = 1000;
constexpr uint32_t TASK_STACK = 3072;

// Holds the mutex for the lifetime of the scope.
class Lock {
public:
    explicit Lock(SemaphoreHandle_t m) : m(m) { xSemaphoreTake(m, portMAX_DELAY); }
    ~Lock() { xSemaphoreGive(m); }
private:
    SemaphoreHandle_t m;
};
}

OledView::OledView(uint8_t sda, uint8_t scl) : sda(sda), scl(scl) {}

void OledView::initialize() {
    // Called twice at boot (board init, then the dispatcher): once is enough,
    // so the splash is shown a single time and the second call costs nothing.
    if (initialized) return;
    initialized = true;

    bus.begin(sda, scl);
    bus.recover();
    if (!bus.busHasPullups()) return;   // a line held low: nothing usable attached
    if (!oled.begin()) return;

    mutex = xSemaphoreCreateMutex();
    timer = xTimerCreate("oledpage", pdMS_TO_TICKS(PAGE_MS), pdTRUE, this, onPageTimer);
    if (mutex == nullptr || timer == nullptr) return;
    wanted = OledScreenTransformer::splash(GlobalState::getInstance().getVersion());
    if (xTaskCreate(drawTask, "oleddraw", TASK_STACK, this, tskIDLE_PRIORITY + 1, &task) != pdPASS) return;
    ready = true;

    xTaskNotifyGive(task);
    vTaskDelay(pdMS_TO_TICKS(SPLASH_MS));
}

void OledView::showScreen(const OledScreen& screen) {
    wanted = screen;
    xTaskNotifyGive(task);
}

void OledView::drawTask(void* self) {
    static_cast<OledView*>(self)->drawLoop();
}

void OledView::drawLoop() {
    bool failed = false;
    for (;;) {
        // Wait for a new screen; while the last write failed, also wake up
        // every second to try again.
        ulTaskNotifyTake(pdTRUE, failed ? pdMS_TO_TICKS(RETRY_MS) : portMAX_DELAY);
        OledScreen next;
        {
            Lock lock(mutex);
            next = wanted;
        }
        failed = !oled.writeRows(next);
    }
}

void OledView::stopPaging() {
    xTimerStop(timer, 0);
    pages.clear();
    pageIndex = 0;
}

void OledView::welcome(TerminalTypeEnum& terminalType, std::string& terminalInfos) {
    if (!ready) return;
    Lock lock(mutex);
    stopPaging();
    showScreen(OledScreenTransformer::connection(terminalType, terminalInfos));
}

void OledView::show(PinoutConfig& config) {
    if (!ready) return;
    std::vector<OledScreen> next = OledScreenTransformer::pinPages(config);

    Lock lock(mutex);
    stopPaging();
    if (next.empty()) {
        GlobalState& state = GlobalState::getInstance();
        showScreen(OledScreenTransformer::connection(state.getTerminalMode(), state.getTerminalIp()));
        return;
    }
    pages = std::move(next);
    showScreen(pages[0]);
    if (pages.size() > 1) {
        xTimerStart(timer, 0);
    }
}

void OledView::adapterMode(const std::string& adapterName, const std::string&,
                           const std::vector<std::string>&) {
    if (!ready) return;
    Lock lock(mutex);
    stopPaging();
    showScreen(OledScreenTransformer::adapter(adapterName));
}

void OledView::clear() {}

void OledView::onPageTimer(TimerHandle_t t) {
    static_cast<OledView*>(pvTimerGetTimerID(t))->advancePage();
}

void OledView::advancePage() {
    // Short wait: if a mode change holds the lock, it is about to stop us anyway.
    if (xSemaphoreTake(mutex, pdMS_TO_TICKS(100)) != pdTRUE) return;
    if (pages.size() > 1) {
        pageIndex = (pageIndex + 1) % pages.size();
        showScreen(pages[pageIndex]);
    }
    xSemaphoreGive(mutex);
}
