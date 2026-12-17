// SPDX-License-Identifier: GPL-2.0

#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/sched.h>
#include <linux/sched/task.h>
#include <linux/pid_namespace.h>
#include <linux/uaccess.h>
#include <linux/errno.h>
#include <linux/types.h>

#define CLOUDOS_GROUP 3

struct cloudos_process_info {
    __s32 pid;
    __s32 ppid;
    __s32 priority;
    __s32 nice;
    __s32 policy;
    char name[16];
};

struct cloudos_group_info {
    __u32 group_number;
    __u32 rr_timeslice_ms;
    __u32 memory_threshold_mb;
    __u32 device_buffer_bytes;
};

SYSCALL_DEFINE1(cloudos_procinfo,
                struct cloudos_process_info __user *, info)
{
    struct cloudos_process_info data = {0};

    if (!info)
        return -EINVAL;

    data.pid = task_pid_vnr(current);
    data.ppid = task_ppid_nr_ns(current,
                               task_active_pid_ns(current));
    data.priority = current->prio;
    data.nice = task_nice(current);
    data.policy = current->policy;

    get_task_comm(data.name, current);

    if (copy_to_user(info, &data, sizeof(data)))
        return -EFAULT;

    return 0;
}

SYSCALL_DEFINE1(cloudos_groupinfo,
                struct cloudos_group_info __user *, info)
{
    struct cloudos_group_info data = {0};

    if (!info)
        return -EINVAL;

    data.group_number = CLOUDOS_GROUP;
    data.rr_timeslice_ms = ((CLOUDOS_GROUP % 4) + 1) * 50;
    data.memory_threshold_mb = 64 + 8 * (CLOUDOS_GROUP % 5);
    data.device_buffer_bytes = ((CLOUDOS_GROUP % 4) + 1) * 1024;

    if (copy_to_user(info, &data, sizeof(data)))
        return -EFAULT;

    return 0;
}
