#ifndef MOCK_SYS_IOCTL_H
#define MOCK_SYS_IOCTL_H

int mock_ioctl(int fd, unsigned long request, ...);
#define ioctl mock_ioctl

#endif
