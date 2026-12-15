#ifndef MOCK_FCNTL_H
#define MOCK_FCNTL_H

#define O_RDWR 2
int mock_open(const char *path, int flags, ...);
#define open mock_open

#endif
