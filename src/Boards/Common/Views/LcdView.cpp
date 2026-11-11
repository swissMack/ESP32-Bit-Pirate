#include "LcdView.h"

#include <Arduino.h>
#include <stdio.h>

#include "States/GlobalState.h"

namespace {
constexpr uint32_t PAGE_MS = 3000;
constexpr uint32_t SPLASH_MS = 2000;

// Holds the mutex for the lifetime of the scope.
class Lock {
public:
    explicit Lock(SemaphoreHandle_t m) : m(m) { xSemaphoreTake(m, portMAX_DELAY); }
    ~Lock() { xSemaphoreGive(m); }
private:
    SemaphoreHandle_t m;
};
}

LcdView::LcdView(uint8_t sda, uint8_t scl) : sda(sda), scl(scl) {}

void LcdView::initialize() {
    // Called twice at boot (board init, then the dispatcher): once is enough,
    // so the splash is shown a single time and the second call costs nothing.
    if (initialized) return;
    initialized = true;

    if (!lcd.begin(sda, scl)) return;

    mutex = xSemaphoreCreateMutex();
    timer = xTimerCreate("lcdpage", pdMS_TO_TICKS(PAGE_MS), pdTRUE, this, onPageTimer);
    if (mutex == nullptr || timer == nullptr) return;
    ready = true;

    Lock lock(mutex);

#ifdef LCD_SELFTEST
    {
        uint32_t errors = lcd.selfTest(LCD_SELFTEST);
        printf("LCD selftest addr 0x%02X rounds %u errors %u\n",
               lcd.address(), (unsigned)LCD_SELFTEST, (unsigned)errors);
        char line2[17];
        snprintf(line2, sizeof(line2), "errors %u", (unsigned)errors);
        LcdScreen result = LcdScreenTransformer::adapter("LCD selftest");
        result[1] = LcdScreenTransformer::adapter(line2)[0];
        showScreen(result);
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
#endif

    showScreen(LcdScreenTransformer::splash(GlobalState::getInstance().getVersion()));
    vTaskDelay(pdMS_TO_TICKS(SPLASH_MS));
}

void LcdView::showScreen(const LcdScreen& screen) {
    lcd.write(screen);
}

void LcdView::stopPaging() {
    xTimerStop(timer, 0);
    pages.clear();
    pageIndex = 0;
}

void LcdView::welcome(TerminalTypeEnum& terminalType, std::string& terminalInfos) {
    if (!ready) return;
    Lock lock(mutex);
    stopPaging();
    showScreen(LcdScreenTransformer::connection(terminalType, terminalInfos));
}

void LcdView::show(PinoutConfig& config) {
    if (!ready) return;
    std::vector<LcdScreen> next = LcdScreenTransformer::pinPages(config);

    Lock lock(mutex);
    stopPaging();
    if (next.empty()) {
        GlobalState& state = GlobalState::getInstance();
        showScreen(LcdScreenTransformer::connection(state.getTerminalMode(), state.getTerminalIp()));
        return;
    }
    pages = std::move(next);
    showScreen(pages[0]);
    if (pages.size() > 1) {
        xTimerStart(timer, 0);
    }
}

void LcdView::adapterMode(const std::string& adapterName, const std::string&,
                          const std::vector<std::string>&) {
    if (!ready) return;
    Lock lock(mutex);
    stopPaging();
    showScreen(LcdScreenTransformer::adapter(adapterName));
}

void LcdView::clear() {}

void LcdView::onPageTimer(TimerHandle_t t) {
    static_cast<LcdView*>(pvTimerGetTimerID(t))->advancePage();
}

void LcdView::advancePage() {
    // Short wait: if a mode change holds the lock, it is about to stop us anyway.
    if (xSemaphoreTake(mutex, pdMS_TO_TICKS(100)) != pdTRUE) return;
    if (pages.size() > 1) {
        pageIndex = (pageIndex + 1) % pages.size();
        showScreen(pages[pageIndex]);
    }
    xSemaphoreGive(mutex);
}
