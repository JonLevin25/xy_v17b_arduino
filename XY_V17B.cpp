#include "XY_V17B.h"
// #define XY_V17B_DEBUG_READ_RESPONSE

#pragma region PUBLIC_METHODS

//
//// # UART funcs
//

void XY_V17B::begin()
{
  if (this->is_uart_active)
    return;
  this->uart.begin(9600, SERIAL_8N1, this->pin_rx, this->pin_tx);
  is_uart_active = true;
}

void XY_V17B::end()
{
  if (!is_uart_active)
    return;
  is_uart_active = false;

  this->uart.end();
}

#pragma region Simple Commands (no params)

void XY_V17B::play()
{
  if (!validate_uart_active(__func__))
    return;
  send_cmd(cmd_play);
}
void XY_V17B::stop()
{
  if (!validate_uart_active(__func__))
    return;
  send_cmd(cmd_stop);
}

void XY_V17B::next()
{
  if (!validate_uart_active(__func__))
    return;
  send_cmd(cmd_next);
}

void XY_V17B::prev()
{
  if (!validate_uart_active(__func__))
    return;
  send_cmd(cmd_prev);
}

#pragma endregion // Simple Commands (no params)

#pragma region Commands with params
void XY_V17B::set_play_mode(PlayMode mode)
{
  if (!validate_uart_active(__func__))
    return;

  send_cmd(cmd_set_loop_mode, {static_cast<uint8_t>(mode)});
}

void XY_V17B::set_eq_mode(EQMode mode)
{
  if (!validate_uart_active(__func__))
    return;

  send_cmd(cmd_set_eq_mode, {static_cast<uint8_t>(mode)});
}

void XY_V17B::select_song(uint16_t song_index)
{
  if (!validate_uart_active(__func__))
    return;
  uint8_t high = (song_index >> 8) & 0xFF;
  uint8_t low = song_index & 0xFF;
  std::vector<uint8_t> params = {high, low};

  // Serial.printf("select song (%d) PARAMS: ", song_index);
  // print_byte_array(params.data(), params.size(), Serial);
  // Serial.println();

  send_cmd(cmd_select_song, {params[0], params[1]});
}

void XY_V17B::set_volume(uint8_t volume, bool linear_loudness_fix)
{
  if (!validate_uart_active(__func__))
    return;

  if (linear_loudness_fix)
  {
    volume = volume_linear_loudness_fix(volume);
  }

  volume = map(volume, 0, 255, 0, 31); // Actual volume range is 0-31
  send_cmd(cmd_set_volume, {volume});
}

#pragma endregion // Commands with params

#pragma region Query Commands

/// @brief query the module for number of songs (blocking). Returns 0 if error.
/// @param timeout_ms
/// @return the number of songs on the module or 0 if error
uint16_t XY_V17B::get_num_songs(size_t timeout_ms)
{
  if (!validate_uart_active(__func__))
    return 0;

  Response response = send_query(query_number_of_songs, timeout_ms);
  // debug_print_response(response, __func__);

  if (!response.is_valid)
    return 0;

  uint8_t high = response.data[0];
  uint8_t low = response.data[1];
  return high << 8 | low;
}

XY_V17B::PlayMode XY_V17B::get_play_mode(size_t timeout_ms)
{
  if (!validate_uart_active(__func__))
    return PlayMode::UnknownOrError;

  Response response = send_query(query_play_mode, timeout_ms);
  // debug_print_response(response, __func__);

  if (!response.is_valid)
    return PlayMode::UnknownOrError;

  return static_cast<PlayMode>(response.data[0]);
}

uint8_t XY_V17B::get_play_status(size_t timeout_ms)
{
  if (!validate_uart_active(__func__))
    return 0xFF;
  Response response = send_query(query_play_mode, timeout_ms);
  if (!response.is_valid)
    return 0xFF;
  return response.data[0];
}

uint16_t XY_V17B::get_current_song(size_t timeout_ms)
{
  if (!validate_uart_active(__func__))
    return 0;
  Response response = send_query(query_current_song, timeout_ms);
  if (!response.is_valid)
    return 0;
  uint8_t high = response.data[0];
  uint8_t low = response.data[1];
  return high << 8 | low;
}

void XY_V17B::switch_drive(uint8_t drive)
{
  if (!validate_uart_active(__func__))
    return;
  send_cmd(cmd_switch_drive, {drive});
}

uint8_t XY_V17B::get_current_online_drive(size_t timeout_ms)
{
  if (!validate_uart_active(__func__))
    return 0xFF;
  Response response = send_query(query_online_drive, timeout_ms);
  if (!response.is_valid)
    return 0xFF;
  return response.data[0];
}

uint8_t XY_V17B::get_current_play_drive(size_t timeout_ms)
{
  if (!validate_uart_active(__func__))
    return 0xFF;
  Response response = send_query(query_play_drive, timeout_ms);
  if (!response.is_valid)
    return 0xFF;
  return response.data[0];
}

#pragma endregion // Query Commands

#pragma endregion // PUBLIC_METHODS

#pragma region PRIVATE_METHODS

bool XY_V17B::validate_uart_active(const char *func_name)
{
  func_name = func_name ? func_name : "(NULL)";
  if (is_uart_active)
    return true;

  Serial.printf("XY_V17B: UART is not active. Cannot call %s\n", func_name);
  return false;
}

void XY_V17B::debug_print_response(Response response, const char *func_name)
{
  if (!func_name)
    func_name = "";

  Serial.printf("%s: cmd: %s, is_valid: %i, DATA: ", func_name, response.command.name, response.is_valid);
  println_byte_array(response.data.data(), response.data.size(), Serial);
}

XY_V17B::Response XY_V17B::send_query(Command command, size_t timeout_ms, std::initializer_list<uint8_t> args)
{
  send_cmd(command, args);
  return read_response(command, timeout_ms);
}

void XY_V17B::send_cmd(XY_V17B::Command cmd, std::initializer_list<uint8_t> args)
{
  std::vector<uint8_t> cmd_vec = build_cmd(cmd, args);
  uart.write(cmd_vec.data(), cmd_vec.size());
  uart.flush();
}

std::vector<uint8_t> XY_V17B::build_cmd(XY_V17B::Command command, std::initializer_list<uint8_t> params)
{
  uint8_t params_len = static_cast<uint8_t>(params.size());
  std::vector<uint8_t> cmd_buf = {0xAA, command.command_type, params_len};
  uint8_t command_size = 4 + params_len; // includes sm bit

  for (auto param : params)
  {
    cmd_buf.push_back(param);
  }

  uint8_t sm_bit = get_checksum(cmd_buf.data(), command_size - 1); // exclude SM bit from len
  cmd_buf.push_back(sm_bit);

  return cmd_buf;
}

bool delay_with_timeout(uint32_t delay_time, size_t &timeout)
{
  delay(delay_time);
  timeout -= delay_time;
  return timeout <= 0;
}

XY_V17B::Response XY_V17B::read_response(XY_V17B::Command command, size_t timeout)
{
#ifdef XY_V17B_DEBUG_READ_RESPONSE
  Serial.print("Reading response: [");
#endif
  std::vector<uint8_t> response_vec;
  while (uart.available() < 3)
  {
    if (delay_with_timeout(10, timeout))
    {
      Serial.print("Timed out!\n");
      return Response::INVALID(command);
    }
  }

  for (uint8_t i = 0; i < 3; i++)
  {
    uint8_t uart_byte = uart.read();
#ifdef XY_V17B_DEBUG_READ_RESPONSE
    Serial.printf("%02x ", uart_byte);
#endif
    response_vec.push_back(uart_byte);
  }

  if (response_vec[0] != 0xAA)
  {
    Serial.printf("Invalid response from XY_V17B: first byte is not 0xAA! (was %x02)\n", response_vec[0]);
    return Response::INVALID(command);
  }

  uint8_t data_len = response_vec[2];
  while (uart.available() < data_len + 1)
  {
    if (delay_with_timeout(10, timeout))
    {
      Serial.print("Timed out!\n");
      return Response::INVALID(command);
    }
  }

  // validate data length
  uint8_t expected_data_len = command.response_data_len;
  uint8_t actual_data_len = response_vec[2];

  if (expected_data_len != actual_data_len)
  {
    Serial.printf("Invalid response from XY_V17B: data length mismatch! (expected: %x02, actual: %x02)\n", expected_data_len, actual_data_len);
    return Response::INVALID(command);
  }

  // read data and SM bit
  for (uint8_t i = 0; i < data_len + 1; i++)
  {
    uint8_t uart_byte = uart.read();
#ifdef XY_V17B_DEBUG_READ_RESPONSE
    Serial.printf("%02x ", uart_byte);
#endif
    response_vec.push_back(uart_byte);
  }

  // validate SM bit
  uint8_t expected_sm_bit = get_checksum(response_vec.data(), response_vec.size() - 1);
  uint8_t actual_sm_bit = response_vec[response_vec.size() - 1];

  if (expected_sm_bit != actual_sm_bit)
  {
    Serial.printf("Invalid response from XY_V17B: SM bit mismatch! (expected: %x02, actual: %x02)\n", expected_sm_bit, actual_sm_bit);
    return Response::INVALID(command);
  }

  // validate command type
  uint8_t expected_cmd_type = command.command_type;
  uint8_t actual_cmd_type = response_vec[1];

  if (expected_cmd_type != actual_cmd_type)
  {
    Serial.printf("Invalid response from XY_V17B: command type mismatch! (expected: %x02, actual: %x02)\n", expected_cmd_type, actual_cmd_type);
    return Response::INVALID(command);
  }

  // reuse response vector for return data
  response_vec.erase(response_vec.begin(), response_vec.begin() + 3); // remove first three bytes (0xAA, command_type, data_len)
#ifdef XY_V17B_DEBUG_READ_RESPONSE
  Serial.println(']');
#endif
  return Response(command, response_vec);
}

uint8_t XY_V17B::get_checksum(uint8_t *arr, uint8_t len)
{
  // Serial.print("get_checksum: ");
  // print_byte_array(arr, len, Serial);

  uint16_t sum = 0;
  for (uint8_t i = 0; i < len; i++)
  {
    sum += arr[i];
  }
  sum &= 0xFF;

  // Serial.printf("= %d\n", sum);

  return static_cast<uint8_t>(sum);
}

#pragma endregion