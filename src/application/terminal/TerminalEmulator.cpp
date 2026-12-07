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
#include "TerminalEmulator.h"

#include "util/graphic/Colors.h"

TerminalEmulator::TerminalEmulator(Util::Graphic::LinearFrameBuffer &frameBuffer,
    FlushCallback &flushCallback, const Util::Graphic::Font &font) : frameBuffer(frameBuffer),
    flushCallback(flushCallback), font(font),
    columns(frameBuffer.getResolutionX() / font.getCharWidth()),
    rows(frameBuffer.getResolutionY() / font.getCharHeight()) {}

void TerminalEmulator::sendKeyEvent(const Util::Io::KeyEvent &event) {
    if (!event.isPressed()) {
        return;
    }

    const char c = event.getAscii();

    if (c == '\n') {
        setPosition(0, row + 1);
    } else {
        putChar(c);
    }
}

int16_t TerminalEmulator::read() {
    return -1;
}

int32_t TerminalEmulator::read(uint8_t*, size_t, size_t) {
    return 0;
}

int16_t TerminalEmulator::peek() {
    return -1;
}

bool TerminalEmulator::isReadyToRead() {
    return false;
}

void TerminalEmulator::putChar(const char c) {
    lock.acquire();

    const uint16_t posX = column * font.getCharWidth();
    const uint16_t posY = row * font.getCharHeight();

    frameBuffer.drawChar(font, posX, posY, c,
                 Util::Graphic::Colors::WHITE, Util::Graphic::Colors::BLACK);

    flushCallback.onFlush(posX, posY, font.getCharWidth(), font.getCharHeight());

    advanceCursor(1);

    lock.release();
}

void TerminalEmulator::advanceCursor(uint16_t columns) {
    const auto newColumn = column + columns;

    if (newColumn >= TerminalEmulator::columns) {
        setPosition(0, row + 1);
    } else {
        setPosition(newColumn, row);
    }
}

void TerminalEmulator::setPosition(uint16_t column, uint16_t row) {
    if (column >= columns) {
        Util::Panic::fire(Util::Panic::INVALID_ARGUMENT);
    }

    lock.acquire();

    TerminalEmulator::column = column;
    TerminalEmulator::row = row;

    while (TerminalEmulator::row >= rows) {
        frameBuffer.scrollUp(font.getCharHeight(), true);
        TerminalEmulator::row--;
    }

    lock.release();
}

void TerminalEmulator::CursorThread::run() {
    bool visible = true;

    while (isRunning) {
        terminal.lock.acquire();

        const uint16_t posX = terminal.column * terminal.font.getCharWidth();
        const uint16_t posY = terminal.row * terminal.font.getCharHeight();

        terminal.frameBuffer.drawChar(terminal.font, posX, posY,
            visible ? CURSOR_CHAR : ' ',
            Util::Graphic::Colors::WHITE,
            Util::Graphic::Colors::BLACK);

        terminal.lock.release();
        terminal.flushCallback.onFlush(posX, posY, terminal.font.getCharWidth(), terminal.font.getCharHeight());

        Util::Async::Thread::sleep(Util::Time::Timestamp::ofMilliseconds(250));
        visible = !visible;
    }
}
