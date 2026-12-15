#ifndef MOCK_UNISTD_H
#define MOCK_UNISTD_H

int mock_close(int fd);
#define close mock_close

#endif
