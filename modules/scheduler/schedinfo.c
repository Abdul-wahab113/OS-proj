// SPDX-License-Identifier: GPL-2.0

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/rcupdate.h>

#define PROC_NAME "schedinfo_g3"

static struct proc_dir_entry *proc_entry;

static int policy_filter = -1;
static int nice_min = -20;
static int nice_max = 19;

module_param(policy_filter, int, 0644);
module_param(nice_min, int, 0644);
module_param(nice_max, int, 0644);

MODULE_PARM_DESC(policy_filter, "Policy filter (-1 = all)");
MODULE_PARM_DESC(nice_min, "Minimum nice value");
MODULE_PARM_DESC(nice_max, "Maximum nice value");

static const char *policy_name(unsigned int policy)
{
    switch (policy) {
    case SCHED_NORMAL:
        return "NORMAL";
    case SCHED_FIFO:
        return "FIFO";
    case SCHED_RR:
        return "RR";
    case SCHED_BATCH:
        return "BATCH";
    case SCHED_IDLE:
        return "IDLE";
    case SCHED_DEADLINE:
        return "DEADLINE";
    default:
        return "UNKNOWN";
    }
}

static int schedinfo_show(struct seq_file *m, void *v)
{
    struct task_struct *task;
    char comm[TASK_COMM_LEN];
    int nice;
    int count = 0;
    unsigned int policy;

    int filter = READ_ONCE(policy_filter);
    int minimum = READ_ONCE(nice_min);
    int maximum = READ_ONCE(nice_max);

    seq_puts(m, "CloudOS Group 3 - Process Scheduler\n");
    seq_puts(m, "Default RR Time Slice: 200 ms\n\n");

    seq_printf(m, "%-8s %-18s %-6s %-10s %-16s %-16s\n",
               "PID", "NAME", "NICE", "POLICY",
               "VOLUNTARY_CS", "INVOLUNTARY_CS");

    rcu_read_lock();

    for_each_process(task) {
        nice = task_nice(task);
        policy = READ_ONCE(task->policy);

        if (filter != -1 && policy != filter)
            continue;

        if (nice < minimum || nice > maximum)
            continue;

        get_task_comm(comm, task);

        seq_printf(m,
                   "%-8d %-18s %-6d %-10s %-16lu %-16lu\n",
                   task_pid_nr(task),
                   comm,
                   nice,
                   policy_name(policy),
                   READ_ONCE(task->nvcsw),
                   READ_ONCE(task->nivcsw));

        count++;
    }

    rcu_read_unlock();

    seq_printf(m, "\nTotal matching processes: %d\n", count);

    return 0;
}

static int schedinfo_open(struct inode *inode,
                          struct file *file)
{
    return single_open(file, schedinfo_show, NULL);
}

static const struct proc_ops schedinfo_ops = {
    .proc_open = schedinfo_open,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int __init schedinfo_init(void)
{
    proc_entry = proc_create(PROC_NAME, 0444,
                             NULL, &schedinfo_ops);

    if (!proc_entry)
        return -ENOMEM;

    pr_info("CloudOS: Scheduler module loaded\n");
    pr_info("CloudOS: Created /proc/%s\n", PROC_NAME);

    return 0;
}

static void __exit schedinfo_exit(void)
{
    proc_remove(proc_entry);

    pr_info("CloudOS: Scheduler module unloaded\n");
}

module_init(schedinfo_init);
module_exit(schedinfo_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ammar - 243347");
MODULE_DESCRIPTION("CloudOS Group 3 Scheduler Monitor");
MODULE_VERSION("1.0");
