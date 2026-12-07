/*
 * Copyright (C) 2017-2026 Heinrich Heine University Düsseldorf,
 * Institute of Computer Science, Department Operating Systems
 * Main developers: Christian Gesse <christian.gesse@hhu.de>, Fabian Ruhland <ruhland@hhu.de>
 * Original development team: Burak Akguel, Christian Gesse, Fabian Ruhland, Filip Krakowski, Michael Schöttner
 * This project has been supported by several students.
 * A full list of integrated student theses can be found here: https://github.com/hhuOS/hhuOS/wiki/Student-theses
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any
 * later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
 * details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>
 */

#include "TerminalEmulator.h"
#include "kepler/Window.h"

constexpr const char *HELP_TEXT =
#include "generated/README.md"
;

static bool isRunning = true;

class EventListener : public Kepler::EventListener {

public:

    EventListener(TerminalEmulator &terminal) : terminal(terminal) {}

    ~EventListener() override = default;

    void onKeyEvent(const Util::Io::KeyEvent &key) override {
        terminal.sendKeyEvent(key);
    }

    void onCloseButtonPressed() override {
        isRunning = false;
    }

private:

    TerminalEmulator &terminal;
};

class KeplerFlushCallback : public FlushCallback {

public:

    explicit KeplerFlushCallback(const Kepler::Window &window) : window(window) {}

    ~KeplerFlushCallback() override = default;

    void onFlush(uint16_t, uint16_t, uint16_t, uint16_t) override {
        window.flush();
    }

private:

    const Kepler::Window &window;
};

int main() {
    const Kepler::Window window(640, 400, "Terminal");

    KeplerFlushCallback flushCallback(window);
    TerminalEmulator terminal(window.getFrameBuffer(), flushCallback);

    EventListener listener(terminal);
    window.registerEventListener(listener);

    while (isRunning) {
        Util::Async::Thread::yield();
    }

    return 0;
}