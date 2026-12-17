// SPDX-License-Identifier: GPL-2.0

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/err.h>
#include <linux/string.h>

#include "group_ioctl.h"

#define DEVICE_NAME "group3"
#define CLASS_NAME "cloudos_group3"
#define PROC_NAME "group3_stats"

static dev_t device_number;
static struct cdev group_cdev;
static struct class *group_class;
static struct device *group_device;
static struct proc_dir_entry *stats_entry;

static char device_buffer[GROUP_BUFFER_SIZE];
static size_t data_size;

static unsigned long long total_opens;
static unsigned long long total_releases;
static unsigned long long total_bytes_read;
static unsigned long long total_bytes_written;

static DEFINE_MUTEX(buffer_lock);
static DECLARE_WAIT_QUEUE_HEAD(read_queue);

/* Device open operation */

static int group_open(struct inode *inode,
                      struct file *file)
{
    mutex_lock(&buffer_lock);
    total_opens++;
    mutex_unlock(&buffer_lock);

    return nonseekable_open(inode, file);
}

/* Device release operation */

static int group_release(struct inode *inode,
                         struct file *file)
{
    mutex_lock(&buffer_lock);
    total_releases++;
    mutex_unlock(&buffer_lock);

    return 0;
}

/* Device write operation */

static ssize_t group_write(struct file *file,
                           const char __user *buffer,
                           size_t count,
                           loff_t *offset)
{
    size_t available;
    size_t length;

    if (count == 0)
        return 0;

    if (mutex_lock_interruptible(&buffer_lock))
        return -ERESTARTSYS;

    available = GROUP_BUFFER_SIZE - data_size;

    if (available == 0) {
        mutex_unlock(&buffer_lock);
        return -ENOSPC;
    }

    length = min(count, available);

    if (copy_from_user(device_buffer + data_size,
                       buffer, length)) {
        mutex_unlock(&buffer_lock);
        return -EFAULT;
    }

    data_size += length;
    total_bytes_written += length;

    mutex_unlock(&buffer_lock);

    wake_up_interruptible(&read_queue);

    return length;
}

/* Device read operation */

static ssize_t group_read(struct file *file,
                          char __user *buffer,
                          size_t count,
                          loff_t *offset)
{
    size_t length;
    int ret;

    if (count == 0)
        return 0;

    for (;;) {
        if (mutex_lock_interruptible(&buffer_lock))
            return -ERESTARTSYS;

        if (data_size > 0)
            break;

        mutex_unlock(&buffer_lock);

        if (file->f_flags & O_NONBLOCK)
            return -EAGAIN;

        ret = wait_event_interruptible(
            read_queue,
            READ_ONCE(data_size) > 0);

        if (ret)
            return ret;
    }

    length = min(count, data_size);

    if (copy_to_user(buffer, device_buffer, length)) {
        mutex_unlock(&buffer_lock);
        return -EFAULT;
    }

    memmove(device_buffer,
            device_buffer + length,
            data_size - length);

    data_size -= length;
    total_bytes_read += length;

    mutex_unlock(&buffer_lock);

    return length;
}

/* IOCTL command handling */

static long group_ioctl(struct file *file,
                        unsigned int cmd,
                        unsigned long arg)
{
    __u32 bytes;

    switch (cmd) {

    case GROUP_CLEAR_BUFFER:

        mutex_lock(&buffer_lock);

        memset(device_buffer, 0,
               GROUP_BUFFER_SIZE);

        data_size = 0;

        mutex_unlock(&buffer_lock);

        pr_info("CloudOS: Device buffer cleared\n");

        return 0;

    case GROUP_GET_COUNT:

        mutex_lock(&buffer_lock);
        bytes = data_size;
        mutex_unlock(&buffer_lock);

        if (copy_to_user((void __user *)arg,
                         &bytes, sizeof(bytes)))
            return -EFAULT;

        return 0;

    default:
        return -ENOTTY;
    }
}

/* Device statistics - bonus functionality */

static int stats_show(struct seq_file *m, void *v)
{
    mutex_lock(&buffer_lock);

    seq_puts(m, "CloudOS Group 3 - Device Statistics\n");

    seq_printf(m, "Buffer capacity: %d bytes\n",
               GROUP_BUFFER_SIZE);

    seq_printf(m, "Buffered bytes: %zu\n",
               data_size);

    seq_printf(m, "Total opens: %llu\n",
               total_opens);

    seq_printf(m, "Total releases: %llu\n",
               total_releases);

    seq_printf(m, "Total bytes written: %llu\n",
               total_bytes_written);

    seq_printf(m, "Total bytes read: %llu\n",
               total_bytes_read);

    mutex_unlock(&buffer_lock);

    return 0;
}

static int stats_open(struct inode *inode,
                      struct file *file)
{
    return single_open(file, stats_show, NULL);
}

static const struct proc_ops stats_ops = {
    .proc_open = stats_open,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static const struct file_operations group_fops = {
    .owner = THIS_MODULE,
    .open = group_open,
    .release = group_release,
    .read = group_read,
    .write = group_write,
    .unlocked_ioctl = group_ioctl,
    .llseek = no_llseek,
};

/* Initialize character device */

static int __init group_init(void)
{
    int ret;

    ret = alloc_chrdev_region(&device_number,
                              0, 1, DEVICE_NAME);

    if (ret)
        return ret;

    cdev_init(&group_cdev, &group_fops);
    group_cdev.owner = THIS_MODULE;

    ret = cdev_add(&group_cdev, device_number, 1);

    if (ret)
        goto unregister_device;

    group_class = class_create(CLASS_NAME);

    if (IS_ERR(group_class)) {
        ret = PTR_ERR(group_class);
        goto delete_cdev;
    }

    group_device = device_create(
        group_class, NULL,
        device_number, NULL,
        DEVICE_NAME);

    if (IS_ERR(group_device)) {
        ret = PTR_ERR(group_device);
        goto destroy_class;
    }

    stats_entry = proc_create(PROC_NAME, 0444,
                              NULL, &stats_ops);

    if (!stats_entry) {
        ret = -ENOMEM;
        goto destroy_device;
    }

    pr_info("CloudOS: Group 3 device driver loaded\n");

    pr_info("CloudOS: Created /dev/%s\n",
            DEVICE_NAME);

    pr_info("CloudOS: Device buffer = %d bytes\n",
            GROUP_BUFFER_SIZE);

    return 0;

destroy_device:
    device_destroy(group_class, device_number);

destroy_class:
    class_destroy(group_class);

delete_cdev:
    cdev_del(&group_cdev);

unregister_device:
    unregister_chrdev_region(device_number, 1);

    return ret;
}

/* Remove character device */

static void __exit group_exit(void)
{
    proc_remove(stats_entry);

    device_destroy(group_class, device_number);

    class_destroy(group_class);

    cdev_del(&group_cdev);

    unregister_chrdev_region(device_number, 1);

    pr_info("CloudOS: Group 3 device driver unloaded\n");
}

module_init(group_init);
module_exit(group_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("CloudOS Group 3");
MODULE_DESCRIPTION("CloudOS Character Device Driver");
MODULE_VERSION("1.0");
