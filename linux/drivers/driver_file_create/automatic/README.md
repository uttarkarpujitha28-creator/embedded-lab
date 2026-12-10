# Automatic Character Device Node Creation

## 1. Objective

The objective of this project is to understand how Linux automatically creates and removes character-device nodes without manually executing the `mknod` command.

The module uses Linux kernel APIs to:

- Dynamically allocate major and minor numbers.
- Create a device class.
- Register a device with the device model.
- Automatically create a device node under `/dev`.
- Remove the device node when the module is unloaded.

## 2. Concepts Covered

- Dynamic major/minor number allocation
- `alloc_chrdev_region()`
- `class_create()`
- `device_create()`
- `device_destroy()`
- `class_destroy()`
- `unregister_chrdev_region()`
- Device model and sysfs
- Automatic device-node creation using devtmpfs

## 3. Project Structure

```text
auto_node/
├── auto_node.c
├── Makefile
└── README.md
```

## 4. Implementation Flow

### Module Initialization

When the module is inserted:

```text
insmod automatic.ko
        |
        v
alloc_chrdev_region()
        |
        v
Kernel allocates major/minor numbers
        |
        v
class_create()
        |
        v
Creates device class
        |
        v
device_create()
        |
        v
Registers device with device model
        |
        v
devtmpfs creates device node
        |
        v
/dev/auto_device
```

### Module Cleanup

When the module is removed:

```text
rmmod automatic
        |
        v
device_destroy()
        |
        v
class_destroy()
        |
        v
unregister_chrdev_region()
        |
        v
Device node and allocated numbers released
```

## 5. Important Kernel APIs

### 5.1 alloc_chrdev_region()

```c
alloc_chrdev_region(&dev, 0, 1, "auto_device");
```

Dynamically allocates a character-device number.

Parameters:

- `&dev`: Stores the allocated device number.
- `0`: Starting minor number.
- `1`: Number of device numbers to allocate.
- `"auto_device"`: Device name.

The kernel selects an available major number.

### 5.2 class_create()

```c
dev_class = class_create("auto class");
```

Creates a device class.

The class is available under:

```text
/sys/class/auto class/
```

A device class groups devices belonging to a particular category.

### 5.3 device_create()

```c
dev_device = device_create(dev_class, NULL, dev,
                           NULL, "auto_device");
```

Registers a device with the Linux device model.

When devtmpfs is mounted, the corresponding device node is automatically created:

```text
/dev/auto_device
```

No manual `mknod` command is required.

### 5.4 device_destroy()

```c
device_destroy(dev_class, dev);
```

Unregisters the device created using `device_create()`.

### 5.5 class_destroy()

```c
class_destroy(dev_class);
```

Destroys the device class created using `class_create()`.

### 5.6 unregister_chrdev_region()

```c
unregister_chrdev_region(dev, 1);
```

Releases the allocated major/minor device-number range.

## 6. Build Instructions

Cross-compile the module for ARM64:

```bash
make
```

Copy the module into the initramfs:

```bash
cp automatic.ko ~/embedded-lab/rootfs/lib/modules/6.6.0/extra/
```

Rebuild the initramfs:

```bash
cd ~/embedded-lab
./scripts/initramfs.sh
```

Boot ARM64 QEMU:

```bash
./scripts/boot_qemu.sh
```

## 7. Testing in QEMU

Inside the QEMU terminal:

```bash
cd /lib/modules/6.6.0/extra/
```

### 7.1 Insert the Module

```bash
insmod automatic.ko
```

Actual output:

```text
automatic: loading out-of-tree module taints kernel.
MAJOR = 511 MINOR = 0
successfully created automatic node
```

The kernel successfully allocated:

| Parameter | Value |
|---|---:|
| Major number | 511 |
| Minor number | 0 |
| Device name | auto_device |

### 7.2 Verify Automatic Device Node Creation

```bash
ls /dev/
```

The output contains:

```text
auto_device
```

Verify the device type and allocated numbers:

```bash
ls -l /dev/auto_device
```

Expected device information:

```text
crw------- 1 root root 511, 0 ... /dev/auto_device
```

The exact permissions may vary depending on the system configuration.

- `c`: Character device.
- `511`: Major number.
- `0`: Minor number.

### 7.3 Verify Major Number

```bash
cat /proc/devices
```

Relevant output:

```text
Character devices:
...
511 auto_device
```

Note: `/proc/devices` displays the major number and device name, not the minor number.

### 7.4 Remove the Module

```bash
rmmod automatic
```

Actual output:

```text
Device node removed successfully
```

### 7.5 Verify Device Node Removal

```bash
ls /dev/
```

After unloading the module, `auto_device` is no longer present.

This confirms that `device_destroy()` successfully removed the device registration and its devtmpfs node.

## 8. Important Learning: Cleanup Order

Initially, the module generated a kernel warning during removal:

```text
class_find_device called for class 'auto class'
before it was initialized
```

The problem was caused by an incorrect cleanup sequence.

The original implementation called:

```c
unregister_chrdev_region(dev, 1);
class_destroy(dev_class);
device_destroy(dev_class, dev);
```

The device was being destroyed after its parent class had already been destroyed.

### Correct Cleanup Sequence

```c
static void __exit my_exit(void)
{
    device_destroy(dev_class, dev);

    class_destroy(dev_class);

    unregister_chrdev_region(dev, 1);

    pr_info("Device node removed successfully\n");
}
```

**Important principle:** Destroy child objects before their parent objects.

The device belongs to the class, so the device must be destroyed before the class.

The allocated device-number range should be released after destroying the device.

## 9. Testing Environment

| Component | Configuration |
|---|---|
| Architecture | ARM64 |
| Emulator | QEMU |
| CPU | Cortex-A57 |
| Kernel version | Linux 6.6.0 |
| Root filesystem | BusyBox initramfs |
| Cross compiler | aarch64-linux-gnu-gcc |
| Host OS | Ubuntu 22.04 |

## 10. Current Implementation Limitation

This project demonstrates automatic device-node creation, but it is not yet a fully functional character driver.

The implementation does not currently include:

- `struct cdev`
- `cdev_init()`
- `cdev_add()`
- `struct file_operations`
- `open()` callback
- `read()` callback
- `write()` callback
- `release()` callback

Therefore, the device node is created successfully, but userspace applications cannot yet perform meaningful read/write operations through it.

## 11. Learning Outcomes

Through this experiment:

1. Understood dynamic major/minor allocation.
2. Learned how Linux device classes work.
3. Understood the purpose of `class_create()` and `device_create()`.
4. Successfully created `/dev/auto_device` automatically.
5. Understood how devtmpfs creates device nodes.
6. Learned the correct device and class cleanup sequence.
7. Verified successful module insertion and removal in ARM64 QEMU.

## 12. Next Step

Implement a functional character driver using:

- `struct cdev`
- `cdev_init()`
- `cdev_add()`
- `struct file_operations`
- `open()`
- `read()`
- `write()`
- `release()`

The next milestone is to communicate with the driver from a userspace C application.