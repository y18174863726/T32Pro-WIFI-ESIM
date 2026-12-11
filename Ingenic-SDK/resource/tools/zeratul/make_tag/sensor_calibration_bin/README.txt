.
├── crc.c
├── Makefile

CRC tool is used to verify if the sensor effect file has been updated successfully.
For example:
./crc ./sc3235_PRJ007.bin
Compare the CRC value printed in dmesg with the one above:
Load Sensor Setting DATE: calibration mode 0 MD5: calibration crc 1129033580
This ensures that the loaded sensor settings match the expected values, as indicated by the matching CRC (Cyclic Redundancy Check) which acts as a checksum for data integrity.
