#ifndef XY_V17B_H
#define XY_V17B_H

#include <stdint.h>
#include <vector>
#include <HardwareSerial.h>
#include "util.h"

// TODO: Use busy pin (add "wait_for_end_of_playback" function?)
class XY_V17B
{
    struct Command
    {
        const char *name;
        const uint8_t command_type;
        uint8_t params_len;
        uint8_t response_data_len;

        Command(const char *name,
                uint8_t command_type,
                uint8_t params_len,
                uint8_t response_data_bits = 0)
            : name(name), command_type(command_type), params_len(params_len), response_data_len(response_data_bits)
        {
        }
    };

    struct Response
    {
        bool is_valid;
        Command command;
        std::vector<uint8_t> data; // only the relevant data of response (no 0xAA, command type, sm bit, etc)

        Response(Command command, std::vector<uint8_t> data)
            : is_valid(true), command(command), data(data)
        {
        }

        static Response INVALID(Command cmd)
        {
            Response res = Response(cmd, std::vector<uint8_t>());
            res.is_valid = false;
            return res;
        }
    };

public:
    enum PlayMode : uint8_t
    {
        UnknownOrError = 0xFF,

        CycleAllSongs = 00,      //  play the whole songs in sequence and play it after the play
        SingleCycle = 01,        // play the current song all the time.
        SingleStop = 02,         // Only play current song once and then stop.
        RandomPlay = 03,         // random play.
        DirectoryLoop = 04,      // play the songs in the current folder in order, andthen play them after the play. The directory does not contain subdirectory.
        DirectoryRandom = 05,    // random play in the current folder, and the directory does not contain subdirectory.
        DirectoryOrderPlay = 06, // play the songs in the current folder in order and stop after the play. The directory does not contain subdirectory.
        SequentialPlay = 07,     // play the whole songs in order and stop after it is played.
    };

    enum EQMode : uint8_t
    {
        Normal = 0x00,
        Pop = 0x01,
        Rock = 0x02,
        Jazz = 0x03,
        Classic = 0x04,
    };

    XY_V17B(HardwareSerial &uart, uint8_t pin_rx, uint8_t pin_tx, uint8_t pin_busy = -1) : uart(uart),
                                                                                           pin_rx(pin_rx), pin_tx(pin_tx), is_uart_active(false), pin_busy(pin_busy)
    {
    }

    ~XY_V17B()
    {
        if (this->is_uart_active)
            end();
    }

    void begin();
    void end();

    void play();
    void stop();

    void next();
    void prev();

    void set_play_mode(PlayMode mode);
    void set_eq_mode(EQMode mode);

    void wait_until_stopped(size_t timeout_ms); // requires configuring BUSY pin!
    void set_volume(uint8_t volume, bool linear_loudness_fix = true);

    void select_song(uint16_t song_index);
    uint16_t get_num_songs(size_t timeout_ms = 100);
    PlayMode get_play_mode(size_t timeout_ms = 100);
    EQMode get_eq_mode(size_t timeout_ms = 100);
    uint8_t get_play_status(size_t timeout_ms = 100);
    uint16_t get_current_song(size_t timeout_ms = 100);

    // Drive selection and queries
    void switch_drive(uint8_t drive);
    uint8_t get_current_online_drive(size_t timeout_ms = 100);
    uint8_t get_current_play_drive(size_t timeout_ms = 100);

private:
    HardwareSerial &uart;
    uint8_t pin_rx;
    uint8_t pin_tx;
    uint8_t pin_busy;
    bool is_uart_active;

    // static void discard_uart(HardwareSerial &uart)
    // {
    //     Serial.println("XY_V17B: Discarding UART bytes...");
    //     uart.readBytes((uint8_t *)nullptr, uart.available()); // discard all bytes in buffer to avoid overflow
    // }

    // Commands: Name, Type, params_len
    Command cmd_select_song = {"Select", 0x07, 2};
    Command cmd_play = {"Play", 0x02, 0};
    Command cmd_stop = {"Stop", 0x04, 0};
    Command cmd_prev = {"Previous", 0x05, 0};
    Command cmd_next = {"Next", 0x06, 0};
    Command cmd_set_loop_mode = {"Set Loop-Mode", 0x18, 1};
    Command cmd_set_eq_mode = {"Set EQ-Mode", 0x1A, 1};
    Command cmd_set_volume = {"Set Volume", 0x13, 1};
    Command cmd_switch_drive = {"Switch Drive", 0x0B, 1};

    // Queries: Name, Type, params_len, response_len
    Command query_number_of_songs = {"Q:NumberOfSongs", 0x0C, 0, 2}; // returns AA, 0C 02, S.N.H S.N.L SM
    Command query_play_mode = {"Query:PlayStatus", 0x01, 0, 1};      // returns AA 01 01 play status, SM
    Command query_current_song = {"Q:CurrentSong", 0x0D, 0, 2};      // returns AA 0D 02 S.N.H S.N.L SM
    Command query_online_drive = {"Q:OnlineDrive", 0x09, 0, 1};      // returns AA 09 01 drive, SM
    Command query_play_drive = {"Q:PlayDrive", 0x0A, 0, 1};          // returns AA 0A 01 drive, SM

    // helper funcs
    bool validate_uart_active(const char *func_name);
    void debug_print_response(Response res, const char *func_name);
    Response send_query(Command command, size_t timeout_ms, std::initializer_list<uint8_t> args = {});
    void send_cmd(Command cmd, std::initializer_list<uint8_t> args = {});
    XY_V17B::Response read_response(Command command, size_t timeout = 1000);
    uint8_t get_checksum(uint8_t *arr, uint8_t len);
    std::vector<uint8_t> build_cmd(Command command, std::initializer_list<uint8_t> params);
};

// Goals
// Able to send "play <track>" command
// Able to send "stop" command
// Able to set volume
// Able to set loop mode to "NONE"

// BONUS
// Able to query number of songs
// Able to set EQ
// After play or stop - able to verify command OK
/*
* Simple
[Play]      AA 02 00 AC None
[Pause]     AA 03 00 AD None
[Stop]      AA 04 00 AE None
[Previous]  AA 05 00 AF None
[Next]      AA 06 00 B0 None

[Volume +] AA 14 00 BE None
[Volume -] AA 15 00 BF None

[Previous file] AA 0E 00 B8 None
[Next file]     AA 0F 00 B9 None

[Stop playing] AA 10 00 BA None


* Settings (no return value)
[Set Volume]              AA 13 01 VOL SM  (VOL:0x00-0xFF)
[Set Loop mode]           AA 18 01 Loop-mode SM (Loop-mode:0x00-0x07)
[Set Cycle times]         AA 19 02 H L SM (H:0x00-0xFF, L:0x00-0xFF)
[Set EQ]                  AA 1A 01 EQ SM (EQ:0x00-0x04)
[Specified Song]          AA 07 02 S.N.H S.N.LSM (S.N.H:0x00-0xFF, S.N.L:0x00-0xFF)
[Specified Path]          AA 08 Length Drive Path SM (Length:0x00-0xFF, Drive:0x00-0xFF,Path:0x00-0xFF)
[Switch Specified Drive]  AA 0B 01 Drive SM (Drive:0x00-0xFF)
[Specified song to be interplay] AA 16 03 Drive S.N.H S.N.L SM (Drive:0x00-0xFF, S.N.H:0x00-0xFF, S.N.L:0x00-0xFF)
[Specified path to be interplay] AA 17 Length Drive Path SM (Length:0x00-0xFF, Drive:0x00-0xFF, Path:0x00-0xFF)
[Select but no play]      AA 1F 02 S.N.H S.N.L SM (S.N.H:0x00-0xFF S.N.L:0x00-0xFF)


* Query Command:
[Query play status]           AA 01 00 AB   <Returns> AA 01 01 play status, SM
[Query current online drive]  AA 09 00 B3   <Returns> AA 09 01 drive, SM
[Query current play drive]    AA 0A 00 B4   <Returns> AA 0A 01 drive, SM
[Query Number of songs]       AA 0C 00 B6   <Returns> AA 0C 02 S.N.H S.N.L SM
[Query current song]          AA 0D 00 B7   <Returns> AA 0D 02 S.N.H S.N.L SM
[Query folder directory song] AA 11 00 BB   <Returns> AA 11 02 S.N.H S.N.L SM
[Query folder Number of songs] AA 12 00 BC  <Returns> AA 12 02 S.N.H S.N.L SM
*/
#endif