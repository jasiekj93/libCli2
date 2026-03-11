#pragma once

/**
 * @file programs/Hexed.hpp
 * @author Adrian Szczepanski
 * @date 11-03-2026
 *
 * Full-screen hex editor, similar to "ed" but displays and edits file contents
 * in hexadecimal format (like hexdump).
 *
 * Layout (per row):
 *   XXXXXXXX  XX XX XX XX XX XX XX XX  XX XX XX XX XX XX XX XX  |................|
 *
 * Keys:
 *   0-9, a-f      — enter hex digit at the cursor position (advances cursor)
 *   Arrow keys    — move cursor
 *   Ctrl-D        — save and exit
 *   Ctrl-C        — exit without saving
 *
 * Editing modifies the existing bytes in-place.  Inserting or deleting bytes
 * is not supported — the file size stays fixed.
 *
 * @note Call setTerminal() before registering, or use registerAll().
 */

#include <etl/vector.h>

#include <libcli2/Program.hpp>
#include <libcli2/filesystem/System.hpp>
#include <libcli2/filesystem/File.hpp>
#include <libcli2/Keys.hpp>

namespace cli2
{
    class Terminal;

    namespace programs
    {
        class Hexed : public Program
        {
        public:
            /// Maximum bytes held in memory at once
            static constexpr size_t MAX_HEXED_BYTES = 4096;
            /// Number of bytes displayed per row
            static constexpr size_t BYTES_PER_ROW   = 16;
            /// Number of data rows visible on-screen (last row is the status bar)
            static constexpr size_t DISPLAY_ROWS     = 22;

            explicit Hexed(Terminal* terminal)
                : Program("hexed", "Full-screen hex editor"), terminal(terminal) {}

            int run(const Arguments& args, ProgramContext& ctx) override;
            etl::string_view getSynopsis() const override;

        protected:
            bool loadFile();
            bool saveFile();

            void initialRender();
            void renderContent();
            void renderRow(size_t screenRow, size_t rowIdx);  // rowIdx = index of 16-byte row
            void renderStatusBar();
            void moveCursorToNibble();

            void adjustScroll();

            void enterNibble(uint8_t nibble);

            void moveCursorLeft();
            void moveCursorRight();
            void moveCursorUp();
            void moveCursorDown();

            void exitEditor(bool save);

            static void onKey(void* ctx, const Key& key);
            void        handleKey(const Key& key);

            // ---- VT100 helpers -------------------------------------------
            inline void write(etl::string_view sv)  { if (output) output->write(sv); }
            inline void putChar(char c)              { if (output) output->putChar(c); }
            inline void eraseToEol()                 { write("\x1b[K"); }
            void gotoXY(size_t row, size_t col);  ///< 1-based VT100 cursor position

            /// Convert byte column [0..15] and nibble [0..1] to 1-based screen column
            static size_t hexScreenCol(size_t byteCol, size_t nibble);

        private:
            Terminal*  terminal = nullptr;
            OutputStream* output  = nullptr;
            OutputStream* error   = nullptr;
            cli2::filesystem::System* fs = nullptr;

            using ByteVec = etl::vector<uint8_t, MAX_HEXED_BYTES>;
            ByteVec data;
            Path filePath;

            size_t cursorOffset = 0;   ///< byte offset of cursor within data
            size_t cursorNibble = 0;   ///< 0 = high nibble, 1 = low nibble
            size_t scrollTop    = 0;   ///< index of first visible 16-byte row
            bool   modified     = false;
        };
    } // namespace programs
} // namespace cli2
