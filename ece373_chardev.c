// ece373_chardev.c - ECE 373 Assignment 3: Character Device Driver with ioctl
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include <linux/version.h>
#include <linux/ioctl.h>

#define DEVICE_NAME "ece373_chardev"
#define CLASS_NAME  "ece373"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("ECE373");
MODULE_DESCRIPTION("ECE 373 Assignment 3 - Character Device Driver with ioctl");
MODULE_VERSION("1.0");

/* ioctl magic number and commands */
#define ECE373_MAGIC   'k'
#define ECE373_IOCREAD  _IOR(ECE373_MAGIC, 1, int)
#define ECE373_IOCWRITE _IOW(ECE373_MAGIC, 2, int)

/* Module parameter to set initial syscall_val */
static int syscall_val_param = 42;
module_param(syscall_val_param, int, S_IRUGO);
MODULE_PARM_DESC(syscall_val_param, "Initial value for syscall_val (default: 42)");

/* Device structure */
struct mydev_dev {
    struct cdev cdev;
    int syscall_val;
};

static struct mydev_dev mydev;
static dev_t dev_num;
static struct class  *mydev_class;
static struct device *mydev_device;

/* ------------------------------------------------------------------ */
/* File operations                                                      */
/* ------------------------------------------------------------------ */

static int mydev_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "ece373_chardev: device opened\n");
    return 0;
}

static int mydev_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "ece373_chardev: device closed\n");
    return 0;
}

/*
 * mydev_read – copy syscall_val to user space.
 */
static ssize_t mydev_read(struct file *file, char __user *buf,
                           size_t count, loff_t *pos)
{
    if (count < sizeof(int))
        return -EINVAL;

    if (copy_to_user(buf, &mydev.syscall_val, sizeof(int)))
        return -EFAULT;

    printk(KERN_INFO "ece373_chardev: read  syscall_val = %d\n",
           mydev.syscall_val);
    return sizeof(int);
}

/*
 * mydev_write – copy new syscall_val from user space.
 */
static ssize_t mydev_write(struct file *file, const char __user *buf,
                            size_t count, loff_t *pos)
{
    if (count < sizeof(int))
        return -EINVAL;

    if (copy_from_user(&mydev.syscall_val, buf, sizeof(int)))
        return -EFAULT;

    printk(KERN_INFO "ece373_chardev: write syscall_val = %d\n",
           mydev.syscall_val);
    return sizeof(int);
}

/*
 * mydev_ioctl – handle ECE373_IOCREAD and ECE373_IOCWRITE.
 */
static long mydev_ioctl(struct file *file, unsigned int cmd,
                        unsigned long arg)
{
    int val;

    switch (cmd) {
    case ECE373_IOCREAD:
        if (copy_to_user((int __user *)arg, &mydev.syscall_val, sizeof(int)))
            return -EFAULT;
        printk(KERN_INFO "ece373_chardev: ioctl read  syscall_val = %d\n",
               mydev.syscall_val);
        break;

    case ECE373_IOCWRITE:
        if (copy_from_user(&val, (int __user *)arg, sizeof(int)))
            return -EFAULT;
        mydev.syscall_val = val;
        printk(KERN_INFO "ece373_chardev: ioctl write syscall_val = %d\n",
               mydev.syscall_val);
        break;

    default:
        return -ENOTTY;
    }

    return 0;
}

static const struct file_operations mydev_fops = {
    .owner          = THIS_MODULE,
    .open           = mydev_open,
    .release        = mydev_release,
    .read           = mydev_read,
    .write          = mydev_write,
    .unlocked_ioctl = mydev_ioctl,
};

/* ------------------------------------------------------------------ */
/* Module init / exit                                                   */
/* ------------------------------------------------------------------ */

static int __init mydev_init(void)
{
    int ret;

    /* Set syscall_val from module parameter */
    mydev.syscall_val = syscall_val_param;

    /* 1. Dynamically allocate a major number */
    ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        printk(KERN_ERR "ece373_chardev: alloc_chrdev_region failed (%d)\n", ret);
        return ret;
    }
    printk(KERN_INFO "ece373_chardev: allocated major=%d minor=%d\n",
           MAJOR(dev_num), MINOR(dev_num));

    /* 2. Initialize and register the cdev */
    cdev_init(&mydev.cdev, &mydev_fops);
    mydev.cdev.owner = THIS_MODULE;
    ret = cdev_add(&mydev.cdev, dev_num, 1);
    if (ret < 0) {
        printk(KERN_ERR "ece373_chardev: cdev_add failed (%d)\n", ret);
        goto err_unreg;
    }

    /* 3. Create sysfs class (API changed in kernel 6.4) */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
    mydev_class = class_create(CLASS_NAME);
#else
    mydev_class = class_create(THIS_MODULE, CLASS_NAME);
#endif
    if (IS_ERR(mydev_class)) {
        ret = PTR_ERR(mydev_class);
        printk(KERN_ERR "ece373_chardev: class_create failed (%d)\n", ret);
        goto err_cdev;
    }

    /* 4. Create /dev/ece373_chardev automatically */
    mydev_device = device_create(mydev_class, NULL, dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(mydev_device)) {
        ret = PTR_ERR(mydev_device);
        printk(KERN_ERR "ece373_chardev: device_create failed (%d)\n", ret);
        goto err_class;
    }

    printk(KERN_INFO "ece373_chardev: module loaded – syscall_val=%d\n",
           mydev.syscall_val);
    return 0;

err_class:
    class_destroy(mydev_class);
err_cdev:
    cdev_del(&mydev.cdev);
err_unreg:
    unregister_chrdev_region(dev_num, 1);
    return ret;
}

static void __exit mydev_exit(void)
{
    device_destroy(mydev_class, dev_num);
    class_destroy(mydev_class);
    cdev_del(&mydev.cdev);
    unregister_chrdev_region(dev_num, 1);
    printk(KERN_INFO "ece373_chardev: module unloaded\n");
}

module_init(mydev_init);
module_exit(mydev_exit);
