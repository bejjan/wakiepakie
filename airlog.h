// Recording the air (developer): what the BME688 says every 15 minutes, day and night, whatever is on
// the screen, to learn what its gas value does in a real room. Off until it's started over serial:
//   Q air log start   record from now on, also after a restart; rows already there are kept
//   Q air log         how far it has come, and every row as CSV
//   Q air log stop
//   Q air log clear   forget every row
//   Q air test 20     that many readings in a row, 2.2 s each: has the sensor settled? 0 stops it
// The rows are in the flash partition meant for files, which nothing else here uses. A firmware
// update leaves it alone.
#pragma once

void airLogTick();                     // from loop()
bool airLogReading();                  // the sensor is being read: no nap now
void airLogCommand(const char *words); // what comes after "Q air "
