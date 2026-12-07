# Reliability Analysis of Printed Circuit Boards

MSc dissertation project, University of Liverpool, September 2025.

A multi-sensor system that monitors power, temperature and humidity on an Arduino Nano and a Raspberry Pi 5 under sustained load, in three setups: open air, enclosed, and enclosed with a fan.

**Hardware:** Arduino Nano, Raspberry Pi 5, INA219 (power), MLX90614 (IR temperature), SHT31-D (humidity), all over I2C

**Software:** Arduino C++ firmware and Python

**Raspberry Pi 5 result:** without a fan it shut down after 11 minutes in open air and 4 minutes in the box. With a fan it ran for the full hour.

**Note:** files are as originally submitted. The Arduino firmware increases its workload with temperature and at low current, so cycle time alone does not measure chip speed.
