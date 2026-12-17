#ifndef GROUP_IOCTL_H
#define GROUP_IOCTL_H

#include <linux/ioctl.h>
#include <linux/types.h>

#define GROUP_BUFFER_SIZE 4096
#define GROUP_IOC_MAGIC 'G'

#define GROUP_CLEAR_BUFFER \
    _IO(GROUP_IOC_MAGIC, 1)

#define GROUP_GET_COUNT \
    _IOR(GROUP_IOC_MAGIC, 2, __u32)

#endif
