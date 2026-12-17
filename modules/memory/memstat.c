// SPDX-License-Identifier: GPL-2.0

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/mm.h>
#include <linux/sched.h>
#include <linux/sched/mm.h>
#include <linux/sched/signal.h>
#include <linux/pid.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/rcupdate.h>

#define PROC_NAME "memstat_g3"

static struct proc_dir_entry *proc_entry;
static int selected_pid = -1;

static unsigned int threshold_mb = 88;
static bool show_vmas = false;

static DEFINE_MUTEX(pid_lock);

module_param(threshold_mb, uint, 0644);
MODULE_PARM_DESC(threshold_mb,
                 "Resident memory warning threshold in MB");

module_param(show_vmas, bool, 0644);
MODULE_PARM_DESC(show_vmas,
                 "Display virtual memory areas");

static int memstat_show(struct seq_file *m, void *v)
{
    struct sysinfo ram;
    struct pid *pid_ref;
    struct task_struct *task;
    struct mm_struct *mm;
    struct vm_area_struct *vma;

    unsigned long rss;
    unsigned long rss_kb;
    unsigned long virtual_kb;

    unsigned int limit = READ_ONCE(threshold_mb);

    int pid;
    char comm[TASK_COMM_LEN];

    si_meminfo(&ram);

    seq_puts(m, "CloudOS Group 3 - Memory Management\n");
    seq_puts(m, "========================================\n");

    seq_printf(m, "Total RAM: %llu KB\n",
               (unsigned long long)ram.totalram *
               ram.mem_unit / 1024);

    seq_printf(m, "Free RAM: %llu KB\n",
               (unsigned long long)ram.freeram *
               ram.mem_unit / 1024);

    seq_printf(m, "Memory threshold: %u MB\n", limit);

    mutex_lock(&pid_lock);
    pid = selected_pid;
    mutex_unlock(&pid_lock);

    if (pid <= 0) {
        seq_puts(m, "\nNo process selected.\n");
        seq_puts(m, "Write a PID to this proc file.\n");
        return 0;
    }

    pid_ref = find_get_pid(pid);

    if (!pid_ref) {
        seq_printf(m, "\nPID %d not found.\n", pid);
        return 0;
    }

    task = get_pid_task(pid_ref, PIDTYPE_PID);
    put_pid(pid_ref);

    if (!task) {
        seq_printf(m, "\nPID %d no longer exists.\n", pid);
        return 0;
    }

    get_task_comm(comm, task);

    mm = get_task_mm(task);

    if (!mm) {
        seq_puts(m, "\nProcess has no user memory space.\n");
        put_task_struct(task);
        return 0;
    }

    mmap_read_lock(mm);

    rss = get_mm_rss(mm);
    rss_kb = rss * (PAGE_SIZE / 1024);
    virtual_kb = mm->total_vm * (PAGE_SIZE / 1024);

    seq_puts(m, "\n===== PROCESS MEMORY =====\n");

    seq_printf(m, "PID: %d\n", pid);
    seq_printf(m, "Process name: %s\n", comm);

    seq_printf(m, "Virtual memory: %lu KB\n",
               virtual_kb);

    seq_printf(m, "Resident pages: %lu\n", rss);

    seq_printf(m, "Resident memory: %lu KB\n",
               rss_kb);

    seq_printf(m, "Memory areas: %d\n",
               mm->map_count);

    seq_printf(m, "Minor page faults: %lu\n",
               READ_ONCE(task->min_flt));

    seq_printf(m, "Major page faults: %lu\n",
               READ_ONCE(task->maj_flt));

    if ((u64)rss_kb > (u64)limit * 1024) {
        seq_puts(m, "Threshold status: EXCEEDED\n");

        pr_warn_ratelimited(
            "CloudOS: PID %d (%s) exceeds %u MB memory threshold. RSS=%lu KB\n",
            pid, comm, limit, rss_kb);
    } else {
        seq_puts(m, "Threshold status: NORMAL\n");
    }

    if (READ_ONCE(show_vmas)) {
        VMA_ITERATOR(vmi, mm, 0);

        seq_puts(m, "\n===== VIRTUAL MEMORY AREAS =====\n");
        seq_puts(m, "START ADDRESS      END ADDRESS        PERMISSIONS\n");

        for_each_vma(vmi, vma) {
            seq_printf(m, "%016lx   %016lx   %c%c%c%c\n",
                       vma->vm_start,
                       vma->vm_end,
                       vma->vm_flags & VM_READ ? 'r' : '-',
                       vma->vm_flags & VM_WRITE ? 'w' : '-',
                       vma->vm_flags & VM_EXEC ? 'x' : '-',
                       vma->vm_flags & VM_SHARED ? 's' : 'p');
        }
    }

    mmap_read_unlock(mm);

    mmput(mm);
    put_task_struct(task);

    return 0;
}

static ssize_t memstat_write(struct file *file,
                             const char __user *buffer,
                             size_t count,
                             loff_t *pos)
{
    int pid;
    int ret;

    if (count == 0 || count > 32)
        return -EINVAL;

    ret = kstrtoint_from_user(buffer, count, 10, &pid);

    if (ret)
        return ret;

    if (pid <= 0)
        return -EINVAL;

    mutex_lock(&pid_lock);
    selected_pid = pid;
    mutex_unlock(&pid_lock);

    return count;
}

static int memstat_open(struct inode *inode,
                        struct file *file)
{
    return single_open(file, memstat_show, NULL);
}

static const struct proc_ops memstat_ops = {
    .proc_open = memstat_open,
    .proc_read = seq_read,
    .proc_write = memstat_write,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int __init memstat_init(void)
{
    proc_entry = proc_create(PROC_NAME, 0600,
                             NULL, &memstat_ops);

    if (!proc_entry)
        return -ENOMEM;

    pr_info("CloudOS: Memory module loaded\n");
    pr_info("CloudOS: Memory threshold = %u MB\n",
            threshold_mb);

    return 0;
}

static void __exit memstat_exit(void)
{
    proc_remove(proc_entry);
    pr_info("CloudOS: Memory module unloaded\n");
}

module_init(memstat_init);
module_exit(memstat_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("CloudOS Group 3");
MODULE_DESCRIPTION("CloudOS Process Memory Monitor");
MODULE_VERSION("1.0");
