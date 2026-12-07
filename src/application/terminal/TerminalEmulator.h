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

#ifndef HHUOS_TERMINALEMULATOR_H
#define HHUOS_TERMINALEMULATOR_H

#include "FlushCallback.h"
#include "util/async/ReentrantSpinlock.h"
#include "util/async/Thread.h"
#include "util/graphic/LinearFrameBuffer.h"
#include "util/graphic/font/Terminal8x16.h"
#include "util/io/file/PseudoTerminal.h"
#include "util/io/key/KeyEvent.h"

class TerminalEmulator : public Util::Io::InputStream {

public:

    TerminalEmulator(Util::Graphic::LinearFrameBuffer &frameBuffer, FlushCallback &flushCallback,
        const Util::Graphic::Font &font = Util::Graphic::Fonts::TERMINAL_8x16);

    ~TerminalEmulator() override = default;

    void sendKeyEvent(const Util::Io::KeyEvent &event);

    int16_t read() override;

    int32_t read(uint8_t *targetBuffer, size_t offset, size_t length) override;

    int16_t peek() override;

    bool isReadyToRead() override;

    void putChar(char c);

    void advanceCursor(uint16_t columns);

    void setPosition(uint16_t column, uint16_t row);

private:

    Util::Io::PseudoTerminal pseudoTerminal;
    Util::Async::Thread cursorThread = Util::Async::Thread::createThread("Cursor-Thread", new CursorThread(*this));
    Util::Async::ReentrantSpinlock lock;

    Util::Graphic::LinearFrameBuffer &frameBuffer;
    FlushCallback &flushCallback;
    const Util::Graphic::Font &font;

    uint16_t columns, rows;
    uint16_t row = 0;
    uint16_t column = 0;

    static constexpr char CURSOR_CHAR = static_cast<char>(219);

    class CursorThread : public Util::Async::Runnable {

    public:

        explicit CursorThread(TerminalEmulator &terminal) : terminal(terminal) {}

        ~CursorThread() override = default;

        void run() override;

    private:

        TerminalEmulator &terminal;
        bool isRunning = true;
    };
};

#endif
