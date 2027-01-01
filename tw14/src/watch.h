#pragma once

// Logs every write to the 4 bytes at a guest address to logs\watch.txt. See watch.cpp.
void WatchGuestWrite(unsigned char* base, unsigned address);
void PollWatchFile(unsigned char* base);
