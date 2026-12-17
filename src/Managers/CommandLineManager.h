#pragma once

#include <cstddef>
#include <string>

#include "Interfaces/IInput.h"
#include "Interfaces/ITerminalView.h"
#include "Managers/CommandHistoryManager.h"

class CommandLineManager {
public:
    CommandLineManager(
        ITerminalView& terminalView,
        IInput& terminalInput,
        IInput& deviceInput,
        CommandHistoryManager& historyManager
    );

    void waitPress();
    std::string readCommand(const std::string& mode);
    // Checked while no key is waiting: when it returns true, readCommand
    // gives up the line being typed and returns "" (the touch screen's HiZ).
    void setInterrupt(bool (*check)()) { interrupt = check; }

private:
    bool (*interrupt)() = nullptr;
    static constexpr size_t MAX_COMMAND_LENGTH = 512;

    ITerminalView& terminalView;
    IInput& terminalInput;
    IInput& deviceInput;
    CommandHistoryManager& historyManager;

    bool handleEscapeSequence(
        char c,
        std::string& inputLine,
        size_t& cursorIndex,
        const std::string& mode
    );
    bool handleCardputerEscapeSequence(
        char c,
        size_t& cursorIndex,
        std::string& inputLine,
        const std::string& mode
    );
    bool handleEnter(char c, const std::string& inputLine);
    bool handleTabCompletion(
        char c,
        std::string& inputLine,
        size_t& cursorIndex,
        const std::string& mode
    );
    bool handleBackspace(
        char c,
        std::string& inputLine,
        size_t& cursorIndex,
        const std::string& mode
    );
    bool handlePrintableChar(
        char c,
        std::string& inputLine,
        size_t& cursorIndex,
        const std::string& mode
    );
};
