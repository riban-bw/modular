/* riban modular

  Copyright 2023-2026 riban ltd <info@riban.co.uk>

  This file is part of riban modular.
  riban modular is free software: you can redistribute it and/or modify it under the terms of the GNU Lesser General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.
  riban modular is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Lesser General Public License for more details.
  You should have received a copy of the GNU Lesser General Public License along with riban modular. If not, see <https://www.gnu.org/licenses/>.

  Null sink for Serial1.
  The STM32CAN library hard-codes its DEBUG() macro to Serial1.println() but the
  Arduino core does not instantiate Serial1 for this board, and all USART pins
  are used by the panel (switches, ADCs, etc.) so a real UART cannot be enabled.
  This provides a Serial1 object that silently discards all output.

  This file deliberately does not include Arduino.h / HardwareSerial.h (which
  declare Serial1 as HardwareSerial). The library only calls the non-virtual
  Print::println() family, which dispatches to write() via the vtable, so a
  Print-derived object is sufficient.
*/

#include <Print.h>

class NullSerial : public Print {
  public:
    size_t write(uint8_t) override { return 1; }
    size_t write(const uint8_t *, size_t size) override { return size; }
};

NullSerial Serial1;
