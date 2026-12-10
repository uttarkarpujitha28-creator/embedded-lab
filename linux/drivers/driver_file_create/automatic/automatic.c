#include<linux/kernel.h>
#include<linux/module.h>
#include<linux/init.h>
#include<linux/kdev_t.h>
#include<linux/fs.h>
#include<linux/device.h>
#include<linux/cdev.h>

static dev_t dev=0;

static struct class *dev_class;
static struct device *dev_device;

static int __init my_init(void)
{
    int ret;

    ret=alloc_chrdev_region(&dev,0,1,"auto_device");

    if(ret<0)
    {
        pr_err("failed to create auto device\n");

    }
 
    pr_info("MAJOR = %d MINOR =%d\n",MAJOR(dev),MINOR(dev));

    /* create device class*/

    dev_class = class_create("auto class");

    if(IS_ERR(dev_class))
    {
        ret=PTR_ERR(dev_class);
        unregister_chrdev_region(dev,1);
        return ret;
    }

    /* create device*/

    dev_device = device_create(dev_class,NULL,dev,NULL,"auto_device");

    if(IS_ERR(dev_device))
    {
        ret = PTR_ERR(dev_device);
        class_destroy(dev_class);
        unregister_chrdev_region(dev,1);
        return ret;
    }

    pr_info("succesfully created automatic node\n");

    return 0;
}

static void __exit my_exit(void)
{
    device_destroy(dev_class,dev);
    class_destroy(dev_class);
    unregister_chrdev_region(dev,1);

    pr_info("Device node removed successfully\n");
}

module_init(my_init);
module_exit(my_exit);

MODULE_AUTHOR("PUJITHA");
MODULE_LICENSE("GPL");
MODULE_VERSION("V0.1");